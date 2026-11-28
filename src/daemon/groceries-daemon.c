/* groceries-daemon.c
 *
 * Privileged helper for Groceries. Owns a D-Bus name on the system bus and
 * performs libalpm transactions on behalf of the unprivileged GUI.
 * Mutating methods are guarded by polkit.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <gio/gio.h>
#include <glib.h>
#include <glib/gi18n.h>

#include <alpm.h>

#include "config.h"

#ifdef HAVE_POLKIT
#include <polkit/polkit.h>
#endif

#include "gs-daemon-interface.h"

typedef enum {
	ACTION_INSTALL,
	ACTION_REMOVE,
	ACTION_UPDATE,
} DaemonAction;

typedef struct {
	GDBusConnection *connection;
} DaemonContext;

/* ---- helpers ------------------------------------------------------------- */

static void
daemon_emit_progress (DaemonContext *ctx,
                      const gchar   *operation,
                      const gchar   *status,
                      guint          percent)
{
	if (ctx->connection == NULL)
		return;

	g_dbus_connection_emit_signal (ctx->connection,
	                               NULL,
	                               GS_DAEMON_PATH,
	                               GS_DAEMON_INTERFACE,
	                               "Progress",
	                               g_variant_new ("(ssu)", operation, status, percent),
	                               NULL);
}

static void
daemon_event_cb (void *ctx, alpm_event_t *event)
{
	DaemonContext *self = ctx;
	const gchar *status = NULL;

	switch (event->type) {
	case ALPM_EVENT_CHECKDEPS_START:
		status = "checking dependencies";
		break;
	case ALPM_EVENT_RESOLVEDEPS_START:
		status = "resolving dependencies";
		break;
	case ALPM_EVENT_PKG_RETRIEVE_START:
		status = "downloading packages";
		break;
	case ALPM_EVENT_HOOK_RUN_START:
		status = "running hooks";
		break;
	case ALPM_EVENT_TRANSACTION_DONE:
		status = "done";
		break;
	default:
		break;
	}

	if (status != NULL)
		daemon_emit_progress (self, "transaction", status, 0);
}

static void
daemon_question_cb (void *ctx, alpm_question_t *question)
{
	(void) ctx;

	switch (question->type) {
	case ALPM_QUESTION_INSTALL_IGNOREPKG:
		question->install_ignorepkg.install = 1;
		break;
	case ALPM_QUESTION_REPLACE_PKG:
		question->replace.replace = 1;
		break;
	case ALPM_QUESTION_CONFLICT_PKG:
		question->conflict.remove = 1;
		break;
	case ALPM_QUESTION_CORRUPTED_PKG:
		question->corrupted.remove = 1;
		break;
	case ALPM_QUESTION_REMOVE_PKGS:
		question->remove_pkgs.skip = 0;
		break;
	case ALPM_QUESTION_SELECT_PROVIDER:
		question->select_provider.use_index = 0;
		break;
	case ALPM_QUESTION_IMPORT_KEY:
		question->import_key.import = 1;
		break;
	default:
		break;
	}
}

static void
daemon_register_syncdbs (alpm_handle_t *handle)
{
	g_autoptr (GDir) dir = g_dir_open ("/var/lib/pacman/sync", 0, NULL);
	const gchar *name;

	if (dir == NULL)
		return;

	while ((name = g_dir_read_name (dir)) != NULL) {
		g_autofree gchar *repo = NULL;

		if (!g_str_has_suffix (name, ".db"))
			continue;
		repo = g_strndup (name, strlen (name) - 3);
		alpm_register_syncdb (handle, repo, ALPM_SIG_USE_DEFAULT);
	}
}

static alpm_pkg_t *
daemon_find_sync_pkg (alpm_handle_t *handle, const gchar *pkgname)
{
	alpm_list_t *dbs = alpm_get_syncdbs (handle);
	alpm_list_t *it;

	for (it = dbs; it != NULL; it = alpm_list_next (it)) {
		alpm_pkg_t *pkg = alpm_db_get_pkg (it->data, pkgname);

		if (pkg != NULL)
			return pkg;
	}

	return NULL;
}

static gboolean
daemon_run_transaction (DaemonContext *ctx,
                        const gchar   *pkgname,
                        DaemonAction   action,
                        GError       **error)
{
	alpm_errno_t alpm_err = 0;
	alpm_handle_t *handle;
	alpm_list_t *data = NULL;
	gboolean ok = FALSE;

	handle = alpm_initialize ("/", "/var/lib/pacman/", &alpm_err);
	if (handle == NULL) {
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
		             "alpm_initialize failed: %s", alpm_strerror (alpm_err));
		return FALSE;
	}

	daemon_register_syncdbs (handle);
	alpm_option_set_eventcb (handle, daemon_event_cb, ctx);
	alpm_option_set_questioncb (handle, daemon_question_cb, ctx);

	daemon_emit_progress (ctx, "transaction", "starting", 0);

	if (alpm_trans_init (handle, 0) != 0) {
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
		             "cannot init transaction: %s", alpm_strerror (alpm_errno (handle)));
		goto out;
	}

	if (action == ACTION_REMOVE) {
		alpm_pkg_t *pkg = alpm_db_get_pkg (alpm_get_localdb (handle), pkgname);

		if (pkg == NULL) {
			g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
			             "%s is not installed", pkgname);
			goto out_release;
		}
		if (alpm_remove_pkg (handle, pkg) != 0) {
			g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
			             "cannot add %s to transaction", pkgname);
			goto out_release;
		}
	} else {
		alpm_pkg_t *pkg = daemon_find_sync_pkg (handle, pkgname);

		if (pkg == NULL) {
			g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
			             "%s was not found in the repositories", pkgname);
			goto out_release;
		}
		if (alpm_add_pkg (handle, pkg) != 0) {
			g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
			             "cannot add %s to transaction", pkgname);
			goto out_release;
		}
	}

	if (alpm_trans_prepare (handle, &data) != 0) {
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
		             "cannot prepare transaction: %s", alpm_strerror (alpm_errno (handle)));
		if (data != NULL) {
		alpm_list_free (data);
		data = NULL;
	}
		goto out_release;
	}
	if (data != NULL) {
		alpm_list_free (data);
		data = NULL;
	}

	if (alpm_trans_commit (handle, &data) != 0) {
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
		             "transaction failed: %s", alpm_strerror (alpm_errno (handle)));
		if (data != NULL) {
		alpm_list_free (data);
		data = NULL;
	}
		goto out_release;
	}
	if (data != NULL) {
		alpm_list_free (data);
		data = NULL;
	}

	daemon_emit_progress (ctx, "transaction", "done", 100);
	ok = TRUE;

out_release:
	alpm_trans_release (handle);
out:
	alpm_release (handle);
	return ok;
}

/* ---- polkit -------------------------------------------------------------- */

static gboolean
daemon_check_authorization (const gchar *sender, const gchar *action_id, GError **error)
{
#ifdef HAVE_POLKIT
	g_autoptr (PolkitAuthority) authority = NULL;
	g_autoptr (PolkitSubject) subject = NULL;
	g_autoptr (PolkitAuthorizationResult) result = NULL;
	gboolean authorized = FALSE;

	authority = polkit_authority_get_sync (NULL, error);
	if (authority == NULL)
		return FALSE;

	subject = polkit_system_bus_name_new (sender);
	result = polkit_authority_check_authorization_sync (
		authority, subject, action_id, NULL,
		POLKIT_CHECK_AUTHORIZATION_FLAGS_ALLOW_USER_INTERACTION, NULL, error);
	if (result == NULL)
		return FALSE;

	authorized = polkit_authorization_result_get_is_authorized (result);
	if (!authorized)
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_ACCESS_DENIED,
		             "Not authorized for %s", action_id);

	return authorized;
#else
	(void) sender;
	(void) action_id;
	g_set_error_literal (error, G_DBUS_ERROR, G_DBUS_ERROR_NOT_SUPPORTED,
	                     "built without polkit support");
	return FALSE;
#endif
}

/* ---- D-Bus dispatch ------------------------------------------------------ */

static void
daemon_method_call (GDBusConnection       *connection,
                    const gchar           *sender,
                    const gchar           *object_path,
                    const gchar           *interface_name,
                    const gchar           *method_name,
                    GVariant              *parameters,
                    GDBusMethodInvocation *invocation,
                    gpointer               user_data)
{
	DaemonContext *ctx = user_data;
	const gchar *pkgname = NULL;
	const gchar *action_id = NULL;
	DaemonAction action = ACTION_INSTALL;
	GVariant *reply = NULL;

	(void) connection;
	(void) object_path;
	(void) interface_name;

	if (g_strcmp0 (method_name, "Ping") == 0) {
		g_dbus_method_invocation_return_value (invocation,
		                                       g_variant_new ("(s)", "pong"));
		return;
	}

	if (g_strcmp0 (method_name, "GetVersion") == 0) {
		g_dbus_method_invocation_return_value (invocation,
		                                       g_variant_new ("(s)", PACKAGE_VERSION));
		return;
	}

	if (g_strcmp0 (method_name, "Install") == 0) {
		action = ACTION_INSTALL;
		action_id = "org.svyata.Groceries.install";
		reply = g_variant_new ("()");
	} else if (g_strcmp0 (method_name, "Remove") == 0) {
		action = ACTION_REMOVE;
		action_id = "org.svyata.Groceries.remove";
		reply = g_variant_new ("()");
	} else if (g_strcmp0 (method_name, "Update") == 0) {
		action = ACTION_UPDATE;
		action_id = "org.svyata.Groceries.update";
		reply = g_variant_new ("()");
	}

	if (action_id == NULL) {
		g_dbus_method_invocation_return_error (invocation, G_DBUS_ERROR,
		                                       G_DBUS_ERROR_UNKNOWN_METHOD,
		                                       "Unknown method %s", method_name);
		return;
	}

	g_variant_get (parameters, "(&s)", &pkgname);

	{
		g_autoptr (GError) error = NULL;

		if (!daemon_check_authorization (sender, action_id, &error)) {
			g_dbus_method_invocation_return_gerror (invocation, error);
			return;
		}

		if (!daemon_run_transaction (ctx, pkgname, action, &error)) {
			g_dbus_method_invocation_return_gerror (invocation, error);
			return;
		}
	}

	g_dbus_method_invocation_return_value (invocation, reply);
}

static const GDBusInterfaceVTable daemon_vtable = {
	.method_call = daemon_method_call,
};

int
main (int argc, char *argv[])
{
	g_autoptr (GMainLoop) loop = NULL;
	g_autoptr (GDBusConnection) connection = NULL;
	g_autoptr (GDBusNodeInfo) node_info = NULL;
	g_autoptr (GError) error = NULL;
	DaemonContext ctx;
	GBusType bus_type = G_BUS_TYPE_SYSTEM;
	guint registration_id;
	gboolean force_session = FALSE;
	int i;

	for (i = 1; i < argc; i++) {
		if (g_strcmp0 (argv[i], "--session") == 0)
			force_session = TRUE;
	}
	if (force_session)
		bus_type = G_BUS_TYPE_SESSION;

	bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
	bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
	textdomain (GETTEXT_PACKAGE);

	connection = g_bus_get_sync (bus_type, NULL, &error);
	if (connection == NULL) {
		g_warning ("system bus unavailable (%s), falling back to session bus",
		           error->message);
		g_clear_error (&error);
		bus_type = G_BUS_TYPE_SESSION;
		connection = g_bus_get_sync (bus_type, NULL, &error);
	}
	if (connection == NULL) {
		g_printerr ("groceries-daemon: cannot connect to D-Bus: %s\n",
		            error->message);
		return 1;
	}

	node_info = g_dbus_node_info_new_for_xml (GS_DAEMON_INTROSPECTION_XML, &error);
	if (node_info == NULL) {
		g_printerr ("groceries-daemon: invalid interface XML: %s\n", error->message);
		return 1;
	}

	ctx.connection = connection;

	registration_id = g_dbus_connection_register_object (connection,
	                                                     GS_DAEMON_PATH,
	                                                     node_info->interfaces[0],
	                                                     &daemon_vtable,
	                                                     &ctx, NULL, &error);
	if (registration_id == 0) {
		g_printerr ("groceries-daemon: cannot register object: %s\n", error->message);
		return 1;
	}

	g_bus_own_name_on_connection (connection, GS_DAEMON_NAME,
	                              G_BUS_NAME_OWNER_FLAGS_NONE,
	                              NULL, NULL, NULL, NULL);

	g_info ("groceries-daemon %s ready on %s", PACKAGE_VERSION, GS_DAEMON_NAME);

	loop = g_main_loop_new (NULL, FALSE);
	g_main_loop_run (loop);

	g_dbus_connection_unregister_object (connection, registration_id);

	return 0;
}
