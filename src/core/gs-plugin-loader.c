/* gs-plugin-loader.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-plugin-loader.h"

struct _GsPluginLoader
{
	GObject parent_instance;

	GPtrArray *plugins;   /* GsPlugin* */
};

G_DEFINE_TYPE (GsPluginLoader, gs_plugin_loader, G_TYPE_OBJECT)

/* libalpm and libflatpak are not safe to use concurrently, so all backend
 * work is serialised through this mutex. */
static GMutex gs_backend_mutex;

static void
gs_plugin_loader_finalize (GObject *object)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (object);

	g_clear_pointer (&self->plugins, g_ptr_array_unref);

	G_OBJECT_CLASS (gs_plugin_loader_parent_class)->finalize (object);
}

static void
gs_plugin_loader_class_init (GsPluginLoaderClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = gs_plugin_loader_finalize;
}

static void
gs_plugin_loader_init (GsPluginLoader *self)
{
	self->plugins = g_ptr_array_new_with_free_func (g_object_unref);
}

GsPluginLoader *
gs_plugin_loader_new (void)
{
	return g_object_new (GS_TYPE_PLUGIN_LOADER, NULL);
}

void
gs_plugin_loader_add_plugin (GsPluginLoader *self, GsPlugin *plugin)
{
	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));
	g_return_if_fail (GS_IS_PLUGIN (plugin));

	g_ptr_array_add (self->plugins, g_object_ref (plugin));
}

guint
gs_plugin_loader_get_n_plugins (GsPluginLoader *self)
{
	g_return_val_if_fail (GS_IS_PLUGIN_LOADER (self), 0);
	return self->plugins->len;
}

/* ---- setup --------------------------------------------------------------- */

static void
gs_plugin_loader_setup_thread (GTask        *task,
                               gpointer      source_object,
                               gpointer      task_data,
                               GCancellable *cancellable)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (source_object);
	g_autoptr (GMutexLocker) backend_locker = g_mutex_locker_new (&gs_backend_mutex);
	g_autoptr (GError) first_error = NULL;
	guint i;

	(void) task_data;

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autoptr (GError) error = NULL;

		if (!gs_plugin_setup (plugin, cancellable, &error) &&
		    !g_error_matches (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED) &&
		    first_error == NULL)
			first_error = g_steal_pointer (&error);
	}

	if (first_error != NULL) {
		g_task_return_error (task, g_steal_pointer (&first_error));
		return;
	}

	g_task_return_boolean (task, TRUE);
}

void
gs_plugin_loader_setup_async (GsPluginLoader      *self,
                              GCancellable        *cancellable,
                              GAsyncReadyCallback  callback,
                              gpointer             user_data)
{
	g_autoptr (GTask) task = NULL;

	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));

	task = g_task_new (self, cancellable, callback, user_data);
	g_task_set_source_tag (task, gs_plugin_loader_setup_async);
	g_task_run_in_thread (task, gs_plugin_loader_setup_thread);
}

gboolean
gs_plugin_loader_setup_finish (GsPluginLoader *self,
                               GAsyncResult   *result,
                               GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
	return g_task_propagate_boolean (G_TASK (result), error);
}

/* ---- list installed ------------------------------------------------------ */

static void
gs_plugin_loader_list_installed_thread (GTask        *task,
                                        gpointer      source_object,
                                        gpointer      task_data,
                                        GCancellable *cancellable)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (source_object);
	g_autoptr (GMutexLocker) backend_locker = g_mutex_locker_new (&gs_backend_mutex);
	g_autoptr (GsAppList) result = gs_app_list_new ();
	g_autoptr (GError) first_error = NULL;
	guint i;

	(void) task_data;

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autoptr (GError) error = NULL;
		g_autoptr (GsAppList) list = NULL;

		list = gs_plugin_list_installed (plugin, cancellable, &error);
		if (list != NULL) {
			gs_app_list_add_list (result, list);
		} else if (!g_error_matches (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED) &&
		           first_error == NULL) {
			first_error = g_steal_pointer (&error);
		}
	}

	if (gs_app_list_length (result) == 0 && first_error != NULL) {
		g_task_return_error (task, g_steal_pointer (&first_error));
		return;
	}

	g_task_return_pointer (task, g_steal_pointer (&result), g_object_unref);
}

void
gs_plugin_loader_list_installed_async (GsPluginLoader      *self,
                                       GCancellable        *cancellable,
                                       GAsyncReadyCallback  callback,
                                       gpointer             user_data)
{
	g_autoptr (GTask) task = NULL;

	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));

	task = g_task_new (self, cancellable, callback, user_data);
	g_task_set_source_tag (task, gs_plugin_loader_list_installed_async);
	g_task_run_in_thread (task, gs_plugin_loader_list_installed_thread);
}

GsAppList *
gs_plugin_loader_list_installed_finish (GsPluginLoader *self,
                                        GAsyncResult   *result,
                                        GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), NULL);
	return g_task_propagate_pointer (G_TASK (result), error);
}

/* ---- list updates -------------------------------------------------------- */

static void
gs_plugin_loader_list_updates_thread (GTask        *task,
                                      gpointer      source_object,
                                      gpointer      task_data,
                                      GCancellable *cancellable)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (source_object);
	g_autoptr (GMutexLocker) backend_locker = g_mutex_locker_new (&gs_backend_mutex);
	g_autoptr (GsAppList) result = gs_app_list_new ();
	g_autoptr (GError) first_error = NULL;
	guint i;

	(void) task_data;

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autoptr (GError) error = NULL;
		g_autoptr (GsAppList) list = NULL;

		list = gs_plugin_list_updates (plugin, cancellable, &error);
		if (list != NULL) {
			gs_app_list_add_list (result, list);
		} else if (!g_error_matches (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED) &&
		           first_error == NULL) {
			first_error = g_steal_pointer (&error);
		}
	}

	if (gs_app_list_length (result) == 0 && first_error != NULL) {
		g_task_return_error (task, g_steal_pointer (&first_error));
		return;
	}

	g_task_return_pointer (task, g_steal_pointer (&result), g_object_unref);
}

void
gs_plugin_loader_list_updates_async (GsPluginLoader      *self,
                                     GCancellable        *cancellable,
                                     GAsyncReadyCallback  callback,
                                     gpointer             user_data)
{
	g_autoptr (GTask) task = NULL;

	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));

	task = g_task_new (self, cancellable, callback, user_data);
	g_task_set_source_tag (task, gs_plugin_loader_list_updates_async);
	g_task_run_in_thread (task, gs_plugin_loader_list_updates_thread);
}

GsAppList *
gs_plugin_loader_list_updates_finish (GsPluginLoader *self,
                                      GAsyncResult   *result,
                                      GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), NULL);
	return g_task_propagate_pointer (G_TASK (result), error);
}

/* ---- search -------------------------------------------------------------- */

static void
gs_plugin_loader_search_thread (GTask        *task,
                                gpointer      source_object,
                                gpointer      task_data,
                                GCancellable *cancellable)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (source_object);
	g_autoptr (GMutexLocker) backend_locker = g_mutex_locker_new (&gs_backend_mutex);
	const gchar *term = task_data;
	g_autoptr (GsAppList) result = gs_app_list_new ();
	g_autoptr (GError) first_error = NULL;
	guint i;

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autoptr (GError) error = NULL;
		g_autoptr (GsAppList) list = NULL;

		list = gs_plugin_search (plugin, term, cancellable, &error);
		if (list != NULL) {
			gs_app_list_add_list (result, list);
		} else if (!g_error_matches (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED) &&
		           first_error == NULL) {
			first_error = g_steal_pointer (&error);
		}
	}

	if (gs_app_list_length (result) == 0 && first_error != NULL) {
		g_task_return_error (task, g_steal_pointer (&first_error));
		return;
	}

	g_task_return_pointer (task, g_steal_pointer (&result), g_object_unref);
}

void
gs_plugin_loader_search_async (GsPluginLoader      *self,
                               const gchar         *term,
                               GCancellable        *cancellable,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
	g_autoptr (GTask) task = NULL;

	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));
	g_return_if_fail (term != NULL);

	task = g_task_new (self, cancellable, callback, user_data);
	g_task_set_source_tag (task, gs_plugin_loader_search_async);
	g_task_set_task_data (task, g_strdup (term), g_free);
	g_task_run_in_thread (task, gs_plugin_loader_search_thread);
}

GsAppList *
gs_plugin_loader_search_finish (GsPluginLoader *self,
                                GAsyncResult   *result,
                                GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), NULL);
	return g_task_propagate_pointer (G_TASK (result), error);
}

/* ---- transactions -------------------------------------------------------- */

typedef gboolean (*GsPluginAppFunc) (GsPlugin *plugin, GsApp *app,
                                     GCancellable *cancellable, GError **error);

typedef struct {
	GsPluginAppFunc func;
	GsApp *app;
} AppActionData;

static void
app_action_data_free (gpointer data)
{
	AppActionData *ad = data;

	g_clear_object (&ad->app);
	g_free (ad);
}

static GsPlugin *
gs_plugin_loader_plugin_for_source (GsPluginLoader *self, const gchar *source)
{
	guint i;

	if (source == NULL)
		return NULL;

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autofree gchar *plugin_source = NULL;

		if (g_object_class_find_property (G_OBJECT_GET_CLASS (plugin), "source") == NULL)
			continue;
		g_object_get (plugin, "source", &plugin_source, NULL);
		if (g_strcmp0 (plugin_source, source) == 0)
			return plugin;
	}

	return NULL;
}

static void
gs_plugin_loader_app_action_thread (GTask        *task,
                                    gpointer      source_object,
                                    gpointer      task_data,
                                    GCancellable *cancellable)
{
	GsPluginLoader *self = GS_PLUGIN_LOADER (source_object);
	g_autoptr (GMutexLocker) backend_locker = g_mutex_locker_new (&gs_backend_mutex);
	AppActionData *ad = task_data;
	g_autoptr (GError) first_error = NULL;
	gboolean any_success = FALSE;
	GsPlugin *target;
	guint i;

	/* Dispatch to the plugin that owns this app's source (system -> ALPM,
	 * flatpak/flatpak-system -> the matching Flatpak installation). */
	target = gs_plugin_loader_plugin_for_source (self, gs_app_get_source (ad->app));
	if (target != NULL) {
		g_autoptr (GError) error = NULL;

		if (ad->func (target, ad->app, cancellable, &error)) {
			g_task_return_boolean (task, TRUE);
			return;
		}
		if (error != NULL) {
			g_task_return_error (task, g_steal_pointer (&error));
			return;
		}
		g_task_return_new_error (task, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
		                         "operation not supported");
		return;
	}

	for (i = 0; i < self->plugins->len; i++) {
		GsPlugin *plugin = g_ptr_array_index (self->plugins, i);
		g_autoptr (GError) error = NULL;

		if (ad->func (plugin, ad->app, cancellable, &error)) {
			any_success = TRUE;
			break;
		}
		if (!g_error_matches (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED) &&
		    first_error == NULL)
			first_error = g_steal_pointer (&error);
	}

	if (any_success) {
		g_task_return_boolean (task, TRUE);
		return;
	}
	if (first_error != NULL) {
		g_task_return_error (task, g_steal_pointer (&first_error));
		return;
	}

	g_task_return_new_error (task, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                         "no plugin supports this operation");
}

static void
app_action_async (GsPluginLoader      *self,
                  GsApp               *app,
                  GsPluginAppFunc      func,
                  GCancellable        *cancellable,
                  GAsyncReadyCallback  callback,
                  gpointer             user_data)
{
	g_autoptr (GTask) task = NULL;
	AppActionData *ad = g_new0 (AppActionData, 1);

	task = g_task_new (self, cancellable, callback, user_data);
	g_task_set_source_tag (task, app_action_async);
	ad->func = func;
	ad->app = g_object_ref (app);
	g_task_set_task_data (task, ad, app_action_data_free);
	g_task_run_in_thread (task, gs_plugin_loader_app_action_thread);
}

void
gs_plugin_loader_install_async (GsPluginLoader      *self,
                                GsApp               *app,
                                GCancellable        *cancellable,
                                GAsyncReadyCallback  callback,
                                gpointer             user_data)
{
	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));
	g_return_if_fail (GS_IS_APP (app));
	app_action_async (self, app, gs_plugin_install, cancellable, callback, user_data);
}

gboolean
gs_plugin_loader_install_finish (GsPluginLoader *self,
                                 GAsyncResult   *result,
                                 GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
	return g_task_propagate_boolean (G_TASK (result), error);
}

void
gs_plugin_loader_remove_async (GsPluginLoader      *self,
                               GsApp               *app,
                               GCancellable        *cancellable,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));
	g_return_if_fail (GS_IS_APP (app));
	app_action_async (self, app, gs_plugin_remove, cancellable, callback, user_data);
}

gboolean
gs_plugin_loader_remove_finish (GsPluginLoader *self,
                                GAsyncResult   *result,
                                GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
	return g_task_propagate_boolean (G_TASK (result), error);
}

void
gs_plugin_loader_update_async (GsPluginLoader      *self,
                               GsApp               *app,
                               GCancellable        *cancellable,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
	g_return_if_fail (GS_IS_PLUGIN_LOADER (self));
	g_return_if_fail (GS_IS_APP (app));
	app_action_async (self, app, gs_plugin_update, cancellable, callback, user_data);
}

gboolean
gs_plugin_loader_update_finish (GsPluginLoader *self,
                                GAsyncResult   *result,
                                GError        **error)
{
	g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
	return g_task_propagate_boolean (G_TASK (result), error);
}
