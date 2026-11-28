/* gs-plugin-flatpak.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-plugin-flatpak.h"

struct _GsPluginFlatpak
{
	GObject parent_instance;

	FlatpakInstallation *installation;
	gchar *source;
	GsAppScope scope;
};

enum {
	PROP_0,
	PROP_INSTALLATION,
	PROP_SOURCE,
	PROP_SCOPE,
	N_PROPS
};

static GParamSpec *props[N_PROPS];

static void gs_plugin_flatpak_iface_init (GsPluginInterface *iface);

G_DEFINE_TYPE_WITH_CODE (GsPluginFlatpak, gs_plugin_flatpak, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (GS_TYPE_PLUGIN,
                                                gs_plugin_flatpak_iface_init))

static void
gs_plugin_flatpak_get_property (GObject    *object,
                                guint       prop_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (object);

	switch (prop_id) {
	case PROP_INSTALLATION:
		g_value_set_object (value, self->installation);
		break;
	case PROP_SOURCE:
		g_value_set_string (value, self->source);
		break;
	case PROP_SCOPE:
		g_value_set_enum (value, self->scope);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_plugin_flatpak_set_property (GObject      *object,
                                guint         prop_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (object);

	switch (prop_id) {
	case PROP_INSTALLATION:
		self->installation = g_value_dup_object (value);
		break;
	case PROP_SOURCE:
		self->source = g_value_dup_string (value);
		break;
	case PROP_SCOPE:
		self->scope = g_value_get_enum (value);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_plugin_flatpak_finalize (GObject *object)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (object);

	g_clear_object (&self->installation);
	g_free (self->source);

	G_OBJECT_CLASS (gs_plugin_flatpak_parent_class)->finalize (object);
}

static void
gs_plugin_flatpak_class_init (GsPluginFlatpakClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->get_property = gs_plugin_flatpak_get_property;
	object_class->set_property = gs_plugin_flatpak_set_property;
	object_class->finalize = gs_plugin_flatpak_finalize;

	props[PROP_INSTALLATION] =
		g_param_spec_object ("installation", NULL, NULL, FLATPAK_TYPE_INSTALLATION,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
	props[PROP_SOURCE] =
		g_param_spec_string ("source", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
	props[PROP_SCOPE] =
		g_param_spec_enum ("scope", NULL, NULL, GS_TYPE_APP_SCOPE,
		                   GS_APP_SCOPE_UNKNOWN,
		                   G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
gs_plugin_flatpak_init (GsPluginFlatpak *self)
{
	self->installation = NULL;
	self->source = NULL;
	self->scope = GS_APP_SCOPE_UNKNOWN;
}

GsPluginFlatpak *
gs_plugin_flatpak_new (GsAppScope scope)
{
	FlatpakInstallation *installation = NULL;
	g_autoptr (GError) error = NULL;

	if (scope == GS_APP_SCOPE_SYSTEM)
		installation = flatpak_installation_new_system (NULL, &error);
	else
		installation = flatpak_installation_new_user (NULL, &error);

	if (installation == NULL) {
		g_warning ("flatpak: cannot open installation: %s", error->message);
		g_clear_error (&error);
	}

	return g_object_new (GS_TYPE_PLUGIN_FLATPAK,
	                     "installation", installation,
	                     "source", scope == GS_APP_SCOPE_SYSTEM ? "flatpak-system" : "flatpak",
	                     "scope", scope,
	                     NULL);
}

GsPluginFlatpak *
gs_plugin_flatpak_new_for_path (GFile       *path,
                                gboolean     user,
                                const gchar *source,
                                GsAppScope   scope)
{
	FlatpakInstallation *installation = NULL;
	g_autoptr (GError) error = NULL;

	installation = flatpak_installation_new_for_path (path, user, NULL, &error);
	if (installation == NULL) {
		g_warning ("flatpak: cannot open installation at %s: %s",
		           g_file_peek_path (path), error->message);
		g_clear_error (&error);
	}

	return g_object_new (GS_TYPE_PLUGIN_FLATPAK,
	                     "installation", installation,
	                     "source", source != NULL ? source : "flatpak",
	                     "scope", scope,
	                     NULL);
}

const gchar *
gs_plugin_flatpak_get_source (GsPluginFlatpak *self)
{
	g_return_val_if_fail (GS_IS_PLUGIN_FLATPAK (self), NULL);
	return self->source;
}

/* ---- helpers ------------------------------------------------------------- */

static void
flatpak_ref_fill_app (FlatpakInstalledRef *ref, GsApp *app)
{
	const gchar *appdata_name = flatpak_installed_ref_get_appdata_name (ref);
	const gchar *appdata_summary = flatpak_installed_ref_get_appdata_summary (ref);
	const gchar *appdata_version = flatpak_installed_ref_get_appdata_version (ref);
	const gchar *appdata_license = flatpak_installed_ref_get_appdata_license (ref);
	const gchar *branch = flatpak_ref_get_branch (FLATPAK_REF (ref));

	if (appdata_name != NULL)
		gs_app_set_name (app, appdata_name);
	if (appdata_summary != NULL)
		gs_app_set_summary (app, appdata_summary);
	if (appdata_license != NULL)
		gs_app_set_license (app, appdata_license);
	if (appdata_version != NULL)
		gs_app_set_version (app, appdata_version);
	else if (branch != NULL)
		gs_app_set_version (app, branch);

	gs_app_set_size_installed (app, flatpak_installed_ref_get_installed_size (ref));
}

static GsAppList *
flatpak_build_installed_list (GsPluginFlatpak *self,
                              GCancellable    *cancellable,
                              GError         **error)
{
	GsAppList *result = gs_app_list_new ();
	g_autoptr (GPtrArray) refs = NULL;
	guint i;

	if (self->installation == NULL)
		return result;

	refs = flatpak_installation_list_installed_refs (self->installation, cancellable, error);
	if (refs == NULL) {
		g_object_unref (result);
		return NULL;
	}

	for (i = 0; i < refs->len; i++) {
		FlatpakInstalledRef *ref = g_ptr_array_index (refs, i);
		g_autoptr (GsApp) app = NULL;

		if (flatpak_ref_get_kind (FLATPAK_REF (ref)) != FLATPAK_REF_KIND_APP)
			continue;

		app = gs_app_new (flatpak_ref_get_name (FLATPAK_REF (ref)));
		gs_app_set_source (app, self->source);
		gs_app_set_scope (app, self->scope);
		gs_app_set_kind (app, GS_APP_KIND_DESKTOP);
		gs_app_set_state (app, GS_APP_STATE_INSTALLED);

		flatpak_ref_fill_app (ref, app);
		gs_app_list_add (result, app);
	}

	return result;
}

/* ---- GsPlugin vfuncs ----------------------------------------------------- */

static gboolean
flatpak_plugin_setup (GsPlugin     *plugin,
                      GCancellable *cancellable,
                      GError      **error)
{
	(void) plugin;
	(void) cancellable;
	(void) error;
	return TRUE;
}

static GsAppList *
flatpak_plugin_list_installed (GsPlugin     *plugin,
                               GCancellable *cancellable,
                               GError      **error)
{
	return flatpak_build_installed_list (GS_PLUGIN_FLATPAK (plugin), cancellable, error);
}

static gboolean
flatpak_app_matches (GsApp *app, const gchar *needle)
{
	const gchar *fields[] = {
		gs_app_get_id (app),
		gs_app_get_name (app),
		gs_app_get_summary (app),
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

static GsAppList *
flatpak_plugin_search (GsPlugin     *plugin,
                       const gchar  *term,
                       GCancellable *cancellable,
                       GError      **error)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (plugin);
	GsAppList *result = gs_app_list_new ();
	g_autoptr (GsAppList) all = NULL;
	g_autofree gchar *needle = NULL;
	guint i;

	all = flatpak_build_installed_list (self, cancellable, error);
	if (all == NULL) {
		g_object_unref (result);
		return NULL;
	}

	needle = g_utf8_casefold (term, -1);

	for (i = 0; i < gs_app_list_length (all); i++) {
		GsApp *app = gs_app_list_get (all, i);

		if (flatpak_app_matches (app, needle))
			gs_app_list_add (result, app);
	}

	return result;
}

static GsAppList *
flatpak_plugin_list_updates (GsPlugin     *plugin,
                             GCancellable *cancellable,
                             GError      **error)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (plugin);
	GsAppList *result = gs_app_list_new ();
	g_autoptr (GPtrArray) refs = NULL;
	guint i;

	if (self->installation == NULL)
		return result;

	refs = flatpak_installation_list_installed_refs_for_update (self->installation,
	                                                            cancellable, error);
	if (refs == NULL) {
		g_object_unref (result);
		return NULL;
	}

	for (i = 0; i < refs->len; i++) {
		FlatpakInstalledRef *ref = g_ptr_array_index (refs, i);
		g_autoptr (GsApp) app = NULL;

		if (flatpak_ref_get_kind (FLATPAK_REF (ref)) != FLATPAK_REF_KIND_APP)
			continue;

		app = gs_app_new (flatpak_ref_get_name (FLATPAK_REF (ref)));
		gs_app_set_source (app, self->source);
		gs_app_set_scope (app, self->scope);
		gs_app_set_kind (app, GS_APP_KIND_DESKTOP);
		gs_app_set_state (app, GS_APP_STATE_UPDATABLE);

		flatpak_ref_fill_app (ref, app);
		gs_app_list_add (result, app);
	}

	return result;
}

static gboolean
flatpak_find_remote_for_app (GsPluginFlatpak *self,
                             const gchar     *app_id,
                             gchar          **remote_out,
                             gchar          **ref_out,
                             GCancellable    *cancellable,
                             GError         **error)
{
	g_autoptr (GPtrArray) remotes = NULL;
	const gchar *arch = flatpak_get_default_arch ();
	const gchar *branch = "stable";
	guint i;

	remotes = flatpak_installation_list_remotes (self->installation, cancellable, NULL);
	if (remotes == NULL) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "cannot list Flatpak remotes");
		return FALSE;
	}

	for (i = 0; i < remotes->len; i++) {
		FlatpakRemote *remote = g_ptr_array_index (remotes, i);
		const gchar *remote_name = flatpak_remote_get_name (remote);
		g_autoptr (FlatpakRemoteRef) ref = NULL;

		ref = flatpak_installation_fetch_remote_ref_sync (self->installation,
		                                                 remote_name,
		                                                 FLATPAK_REF_KIND_APP,
		                                                 app_id, arch, branch,
		                                                 cancellable, NULL);
		if (ref != NULL) {
			*remote_out = g_strdup (remote_name);
			*ref_out = flatpak_ref_format_ref (FLATPAK_REF (ref));
			return TRUE;
		}
	}

	g_set_error (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
	             "%s is not available in any Flatpak remote", app_id);
	return FALSE;
}

static gboolean
flatpak_plugin_install (GsPlugin     *plugin,
                        GsApp        *app,
                        GCancellable *cancellable,
                        GError      **error)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (plugin);
	g_autoptr (FlatpakTransaction) txn = NULL;
	g_autofree gchar *remote = NULL;
	g_autofree gchar *ref_str = NULL;
	gboolean ok;

	if (self->installation == NULL) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "no Flatpak installation available");
		return FALSE;
	}

	if (!flatpak_find_remote_for_app (self, gs_app_get_id (app), &remote, &ref_str,
	                                  cancellable, error))
		return FALSE;

	txn = flatpak_transaction_new_for_installation (self->installation, cancellable, error);
	if (txn == NULL)
		return FALSE;

	if (!flatpak_transaction_add_install (txn, remote, ref_str, NULL, error))
		return FALSE;

	ok = flatpak_transaction_run (txn, cancellable, error);
	if (ok)
		gs_app_set_state (app, GS_APP_STATE_INSTALLED);

	return ok;
}

static gboolean
flatpak_plugin_remove (GsPlugin     *plugin,
                       GsApp        *app,
                       GCancellable *cancellable,
                       GError      **error)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (plugin);
	g_autoptr (FlatpakInstalledRef) installed = NULL;
	g_autoptr (FlatpakTransaction) txn = NULL;
	g_autofree gchar *ref_str = NULL;
	gboolean ok;

	if (self->installation == NULL) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "no Flatpak installation available");
		return FALSE;
	}

	installed = flatpak_installation_get_current_installed_app (self->installation,
	                                                            gs_app_get_id (app),
	                                                            cancellable, error);
	if (installed == NULL)
		return FALSE;

	ref_str = flatpak_ref_format_ref (FLATPAK_REF (installed));

	txn = flatpak_transaction_new_for_installation (self->installation, cancellable, error);
	if (txn == NULL)
		return FALSE;

	if (!flatpak_transaction_add_uninstall (txn, ref_str, error))
		return FALSE;

	ok = flatpak_transaction_run (txn, cancellable, error);
	if (ok)
		gs_app_set_state (app, GS_APP_STATE_AVAILABLE);

	return ok;
}

static gboolean
flatpak_plugin_update (GsPlugin     *plugin,
                       GsApp        *app,
                       GCancellable *cancellable,
                       GError      **error)
{
	GsPluginFlatpak *self = GS_PLUGIN_FLATPAK (plugin);
	g_autoptr (FlatpakInstalledRef) installed = NULL;
	g_autoptr (FlatpakTransaction) txn = NULL;
	g_autofree gchar *ref_str = NULL;
	gboolean ok;

	if (self->installation == NULL) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "no Flatpak installation available");
		return FALSE;
	}

	installed = flatpak_installation_get_current_installed_app (self->installation,
	                                                            gs_app_get_id (app),
	                                                            cancellable, error);
	if (installed == NULL)
		return FALSE;

	ref_str = flatpak_ref_format_ref (FLATPAK_REF (installed));

	txn = flatpak_transaction_new_for_installation (self->installation, cancellable, error);
	if (txn == NULL)
		return FALSE;

	if (!flatpak_transaction_add_update (txn, ref_str, NULL, NULL, error))
		return FALSE;

	ok = flatpak_transaction_run (txn, cancellable, error);
	if (ok)
		gs_app_set_state (app, GS_APP_STATE_INSTALLED);

	return ok;
}

static gboolean
flatpak_plugin_get_details (GsPlugin     *plugin,
                            GsApp        *app,
                            GCancellable *cancellable,
                            GError      **error)
{
	/* Details beyond name/summary/version/license/size are filled from
	 * the AppStream cache in a later phase. */
	(void) plugin;
	(void) app;
	(void) cancellable;
	(void) error;
	return TRUE;
}

static void
gs_plugin_flatpak_iface_init (GsPluginInterface *iface)
{
	iface->setup = flatpak_plugin_setup;
	iface->list_installed = flatpak_plugin_list_installed;
	iface->list_updates = flatpak_plugin_list_updates;
	iface->search = flatpak_plugin_search;
	iface->get_details = flatpak_plugin_get_details;
	iface->install = flatpak_plugin_install;
	iface->remove = flatpak_plugin_remove;
	iface->update = flatpak_plugin_update;
}

gboolean
gs_plugin_flatpak_launch (GsPluginFlatpak *self,
                          GsApp           *app,
                          GCancellable    *cancellable,
                          GError         **error)
{
	g_return_val_if_fail (GS_IS_PLUGIN_FLATPAK (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	if (self->installation == NULL) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "no Flatpak installation available");
		return FALSE;
	}

	return flatpak_installation_launch (self->installation,
	                                    gs_app_get_id (app),
	                                    NULL, NULL, NULL,
	                                    cancellable, error);
}
