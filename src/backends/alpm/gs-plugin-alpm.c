/* gs-plugin-alpm.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <alpm.h>

#include "config.h"
#include "gs-daemon-interface.h"
#include "gs-plugin-alpm.h"

struct _GsPluginAlpm
{
	GObject parent_instance;

	alpm_handle_t *handle;
	gchar *source;
	gchar *root;
	gchar *dbpath;
};

enum {
	PROP_0,
	PROP_SOURCE,
	N_PROPS
};

static GParamSpec *props[N_PROPS];

static void gs_plugin_alpm_iface_init (GsPluginInterface *iface);

G_DEFINE_TYPE_WITH_CODE (GsPluginAlpm, gs_plugin_alpm, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (GS_TYPE_PLUGIN,
                                                gs_plugin_alpm_iface_init))

static void
gs_plugin_alpm_get_property (GObject    *object,
                             guint       prop_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (object);

	switch (prop_id) {
	case PROP_SOURCE:
		g_value_set_string (value, self->source);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_plugin_alpm_set_property (GObject      *object,
                             guint         prop_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (object);

	switch (prop_id) {
	case PROP_SOURCE:
		self->source = g_value_dup_string (value);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_plugin_alpm_finalize (GObject *object)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (object);

	if (self->handle != NULL)
		alpm_release (self->handle);
	g_free (self->source);
	g_free (self->root);
	g_free (self->dbpath);

	G_OBJECT_CLASS (gs_plugin_alpm_parent_class)->finalize (object);
}

static void
gs_plugin_alpm_class_init (GsPluginAlpmClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->get_property = gs_plugin_alpm_get_property;
	object_class->set_property = gs_plugin_alpm_set_property;
	object_class->finalize = gs_plugin_alpm_finalize;

	props[PROP_SOURCE] =
		g_param_spec_string ("source", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
gs_plugin_alpm_init (GsPluginAlpm *self)
{
	self->handle = NULL;
	self->source = NULL;
	self->root = NULL;
	self->dbpath = NULL;
}

/* ---- helpers ------------------------------------------------------------- */

static gchar *
ensure_trailing_slash (const gchar *path)
{
	if (path == NULL)
		return NULL;
	if (g_str_has_suffix (path, "/"))
		return g_strdup (path);
	return g_strconcat (path, "/", NULL);
}

static void
alpm_register_configured_syncdbs (GsPluginAlpm *self)
{
	g_autofree gchar *sync_dir = g_build_filename (self->dbpath, "sync", NULL);
	g_autoptr (GDir) dir = g_dir_open (sync_dir, 0, NULL);
	const gchar *name;

	if (dir == NULL)
		return;

	while ((name = g_dir_read_name (dir)) != NULL) {
		g_autofree gchar *repo = NULL;

		if (!g_str_has_suffix (name, ".db"))
			continue;
		repo = g_strndup (name, strlen (name) - 3);
		alpm_register_syncdb (self->handle, repo, ALPM_SIG_USE_DEFAULT);
	}
}

GsPluginAlpm *
gs_plugin_alpm_new (void)
{
	return gs_plugin_alpm_new_for_root ("/", "/var/lib/pacman/", "system");
}

GsPluginAlpm *
gs_plugin_alpm_new_for_root (const gchar *root,
                             const gchar *dbpath,
                             const gchar *source)
{
	GsPluginAlpm *self;
	alpm_errno_t alpm_err = 0;
	g_autofree gchar *root_slash = ensure_trailing_slash (root != NULL ? root : "/");
	g_autofree gchar *dbpath_slash = NULL;
	g_autofree gchar *default_dbpath = NULL;

	if (dbpath == NULL) {
		default_dbpath = g_build_filename (root_slash, "var", "lib", "pacman", NULL);
		dbpath_slash = ensure_trailing_slash (default_dbpath);
	} else {
		dbpath_slash = ensure_trailing_slash (dbpath);
	}

	self = g_object_new (GS_TYPE_PLUGIN_ALPM,
	                     "source", source != NULL ? source : "system",
	                     NULL);
	self->root = g_strdup (root_slash);
	self->dbpath = g_strdup (dbpath_slash);

	self->handle = alpm_initialize (root_slash, dbpath_slash, &alpm_err);
	if (self->handle == NULL) {
		g_warning ("alpm: cannot initialize handle: %s", alpm_strerror (alpm_err));
		return self;
	}

	alpm_register_configured_syncdbs (self);

	return self;
}

const gchar *
gs_plugin_alpm_get_source (GsPluginAlpm *self)
{
	g_return_val_if_fail (GS_IS_PLUGIN_ALPM (self), NULL);
	return self->source;
}

static gchar *
alpm_join_list (alpm_list_t *list)
{
	GString *str = g_string_new (NULL);
	alpm_list_t *it;

	for (it = list; it != NULL; it = alpm_list_next (it)) {
		if (str->len > 0)
			g_string_append (str, ", ");
		g_string_append (str, (const gchar *) it->data);
	}

	return g_string_free (str, FALSE);
}

static gchar **
alpm_list_to_strv (alpm_list_t *list)
{
	guint n = alpm_list_count (list);
	gchar **strv;
	guint i = 0;
	alpm_list_t *it;

	if (n == 0)
		return NULL;

	strv = g_new0 (gchar *, n + 1);
	for (it = list; it != NULL; it = alpm_list_next (it))
		strv[i++] = g_strdup ((const gchar *) it->data);

	return strv;
}

static GsApp *
alpm_pkg_to_app (GsPluginAlpm *self, alpm_pkg_t *pkg, GsAppState state)
{
	const gchar *pkgname = alpm_pkg_get_name (pkg);
	const gchar *desc = alpm_pkg_get_desc (pkg);
	alpm_list_t *licenses = alpm_pkg_get_licenses (pkg);
	alpm_list_t *groups = alpm_pkg_get_groups (pkg);
	g_autoptr (GsApp) app = gs_app_new (pkgname);
	g_autofree gchar *license = NULL;
	g_auto (GStrv) keywords = NULL;

	gs_app_set_source (app, self->source);
	gs_app_set_scope (app, GS_APP_SCOPE_SYSTEM);
	gs_app_set_kind (app, GS_APP_KIND_UNKNOWN);
	gs_app_set_state (app, state);

	gs_app_set_name (app, pkgname);
	gs_app_set_version (app, alpm_pkg_get_version (pkg));
	if (desc != NULL)
		gs_app_set_summary (app, desc);

	license = alpm_join_list (licenses);
	if (license != NULL && license[0] != '\0')
		gs_app_set_license (app, license);

	keywords = alpm_list_to_strv (groups);
	if (keywords != NULL)
		gs_app_set_keywords (app, (const gchar * const *) keywords);

	gs_app_set_size_installed (app, (guint64) alpm_pkg_get_isize (pkg));
	gs_app_set_size_download (app, (guint64) alpm_pkg_get_size (pkg));

	return g_steal_pointer (&app);
}

static gboolean
alpm_pkg_matches (alpm_pkg_t *pkg, const gchar *needle)
{
	const gchar *fields[] = {
		alpm_pkg_get_name (pkg),
		alpm_pkg_get_desc (pkg),
	};
	guint i;

	for (i = 0; i < G_N_ELEMENTS (fields); i++) {
		g_autofree gchar *folded = NULL;

		if (fields[i] == NULL)
			continue;
		folded = g_utf8_casefold (fields[i], -1);
		if (g_strstr_len (folded, -1, needle) != NULL)
			return TRUE;
	}

	return FALSE;
}

/* ---- GsPlugin vfuncs ----------------------------------------------------- */

static gboolean
alpm_plugin_setup (GsPlugin     *plugin,
                   GCancellable *cancellable,
                   GError      **error)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (plugin);

	(void) cancellable;
	(void) error;

	return self->handle != NULL;
}

static GsAppList *
alpm_plugin_list_installed (GsPlugin     *plugin,
                            GCancellable *cancellable,
                            GError      **error)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (plugin);
	GsAppList *result = gs_app_list_new ();
	alpm_db_t *localdb;
	alpm_list_t *cache;
	alpm_list_t *it;

	(void) cancellable;
	(void) error;

	if (self->handle == NULL)
		return result;

	localdb = alpm_get_localdb (self->handle);
	cache = alpm_db_get_pkgcache (localdb);
	if (cache == NULL)
		return result;

	for (it = cache; it != NULL; it = alpm_list_next (it)) {
		g_autoptr (GsApp) app = alpm_pkg_to_app (self, it->data,
		                                         GS_APP_STATE_INSTALLED);
		gs_app_list_add (result, app);
	}

	return result;
}

static GsAppList *
alpm_plugin_search (GsPlugin     *plugin,
                    const gchar  *term,
                    GCancellable *cancellable,
                    GError      **error)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (plugin);
	GsAppList *result = gs_app_list_new ();
	g_autofree gchar *needle = NULL;
	alpm_list_t *it;

	(void) cancellable;
	(void) error;

	if (self->handle == NULL)
		return result;

	needle = g_utf8_casefold (term, -1);

	/* Installed first so that state INSTALLED wins the de-duplication. */
	{
		alpm_list_t *cache = alpm_db_get_pkgcache (alpm_get_localdb (self->handle));

		for (it = cache; it != NULL; it = alpm_list_next (it)) {
			g_autoptr (GsApp) app = NULL;

			if (!alpm_pkg_matches (it->data, needle))
				continue;
			app = alpm_pkg_to_app (self, it->data, GS_APP_STATE_INSTALLED);
			gs_app_list_add (result, app);
		}
	}

	/* Available packages from the sync repositories. */
	{
		alpm_list_t *dbs = alpm_get_syncdbs (self->handle);
		alpm_list_t *dbit;

		for (dbit = dbs; dbit != NULL; dbit = alpm_list_next (dbit)) {
			alpm_db_t *db = dbit->data;
			alpm_list_t *cache = alpm_db_get_pkgcache (db);

			for (it = cache; it != NULL; it = alpm_list_next (it)) {
				g_autoptr (GsApp) app = NULL;

				if (!alpm_pkg_matches (it->data, needle))
					continue;
				app = alpm_pkg_to_app (self, it->data, GS_APP_STATE_AVAILABLE);
				gs_app_list_add (result, app);
			}
		}
	}

	return result;
}

static GsAppList *
alpm_plugin_list_updates (GsPlugin     *plugin,
                          GCancellable *cancellable,
                          GError      **error)
{
	GsPluginAlpm *self = GS_PLUGIN_ALPM (plugin);
	GsAppList *result = gs_app_list_new ();
	alpm_list_t *syncdbs;
	alpm_list_t *it;

	(void) cancellable;
	(void) error;

	if (self->handle == NULL)
		return result;

	syncdbs = alpm_get_syncdbs (self->handle);

	for (it = alpm_db_get_pkgcache (alpm_get_localdb (self->handle));
	     it != NULL; it = alpm_list_next (it)) {
		alpm_pkg_t *pkg = it->data;
		alpm_pkg_t *newer = alpm_sync_get_new_version (pkg, syncdbs);
		g_autoptr (GsApp) app = NULL;

		if (newer == NULL)
			continue;

		app = alpm_pkg_to_app (self, pkg, GS_APP_STATE_UPDATABLE);
		gs_app_set_update_version (app, alpm_pkg_get_version (newer));
		gs_app_list_add (result, app);
	}

	return result;
}

static gboolean
alpm_plugin_get_details (GsPlugin     *plugin,
                         GsApp        *app,
                         GCancellable *cancellable,
                         GError      **error)
{
	/* Description/license/size are populated in list/search. Extended
	 * details come from the AppStream cache in a later phase. */
	(void) plugin;
	(void) app;
	(void) cancellable;
	(void) error;
	return TRUE;
}

/* ---- privileged transactions (via groceries-daemon) ---------------------- */

static gboolean
alpm_call_daemon (const gchar  *method,
                  const gchar  *pkgname,
                  GCancellable *cancellable,
                  GError      **error)
{
	g_autoptr (GDBusConnection) connection = NULL;
	g_autoptr (GVariant) reply = NULL;

	connection = g_bus_get_sync (G_BUS_TYPE_SYSTEM, cancellable, error);
	if (connection == NULL)
		return FALSE;

	reply = g_dbus_connection_call_sync (connection,
	                                     GS_DAEMON_NAME,
	                                     GS_DAEMON_PATH,
	                                     GS_DAEMON_INTERFACE,
	                                     method,
	                                     g_variant_new ("(s)", pkgname),
	                                     G_VARIANT_TYPE ("()"),
	                                     G_DBUS_CALL_FLAGS_NONE,
	                                     -1, cancellable, error);
	return reply != NULL;
}

static gboolean
alpm_plugin_install (GsPlugin     *plugin,
                     GsApp        *app,
                     GCancellable *cancellable,
                     GError      **error)
{
	(void) plugin;

	if (!alpm_call_daemon ("Install", gs_app_get_id (app), cancellable, error))
		return FALSE;

	gs_app_set_state (app, GS_APP_STATE_INSTALLED);
	return TRUE;
}

static gboolean
alpm_plugin_remove (GsPlugin     *plugin,
                    GsApp        *app,
                    GCancellable *cancellable,
                    GError      **error)
{
	(void) plugin;

	if (!alpm_call_daemon ("Remove", gs_app_get_id (app), cancellable, error))
		return FALSE;

	gs_app_set_state (app, GS_APP_STATE_AVAILABLE);
	return TRUE;
}

static gboolean
alpm_plugin_update (GsPlugin     *plugin,
                    GsApp        *app,
                    GCancellable *cancellable,
                    GError      **error)
{
	(void) plugin;

	if (!alpm_call_daemon ("Update", gs_app_get_id (app), cancellable, error))
		return FALSE;

	gs_app_set_state (app, GS_APP_STATE_INSTALLED);
	return TRUE;
}

static void
gs_plugin_alpm_iface_init (GsPluginInterface *iface)
{
	iface->setup = alpm_plugin_setup;
	iface->list_installed = alpm_plugin_list_installed;
	iface->list_updates = alpm_plugin_list_updates;
	iface->search = alpm_plugin_search;
	iface->get_details = alpm_plugin_get_details;
	iface->install = alpm_plugin_install;
	iface->remove = alpm_plugin_remove;
	iface->update = alpm_plugin_update;
}
