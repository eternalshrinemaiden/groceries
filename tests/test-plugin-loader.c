/* test-plugin-loader.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <gio/gio.h>
#include <glib.h>

#include "gs-app-list.h"
#include "gs-plugin-loader.h"
#include "gs-plugin.h"

/* ---- A minimal in-memory test plugin ------------------------------------ */

typedef struct {
	GObject parent_instance;
	GsAppList *apps;
	guint install_count;
	gchar *source;
} TestPlugin;

typedef struct {
	GObjectClass parent_class;
} TestPluginClass;

enum {
	TP_PROP_0,
	TP_PROP_SOURCE,
	TP_N_PROPS
};

static GParamSpec *tp_props[TP_N_PROPS];

static void test_plugin_iface_init (GsPluginInterface *iface);

G_DEFINE_TYPE_WITH_CODE (TestPlugin, test_plugin, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (GS_TYPE_PLUGIN, test_plugin_iface_init))
G_DEFINE_AUTOPTR_CLEANUP_FUNC (TestPlugin, g_object_unref)

static GsAppList *
test_plugin_list_installed (GsPlugin *plugin, GCancellable *cancellable, GError **error)
{
	TestPlugin *self = (TestPlugin *) plugin;

	(void) cancellable;
	(void) error;
	return g_object_ref (self->apps);
}

static GsAppList *
test_plugin_search (GsPlugin *plugin, const gchar *term, GCancellable *cancellable, GError **error)
{
	TestPlugin *self = (TestPlugin *) plugin;
	GsAppList *result = gs_app_list_new ();
	guint i;

	(void) cancellable;
	(void) error;

	for (i = 0; i < gs_app_list_length (self->apps); i++) {
		GsApp *app = gs_app_list_get (self->apps, i);
		const gchar *name = gs_app_get_name (app);

		if (name != NULL && g_strstr_len (name, -1, term) != NULL)
			gs_app_list_add (result, app);
	}

	return result;
}

static GsAppList *
test_plugin_list_updates (GsPlugin *plugin, GCancellable *cancellable, GError **error)
{
	TestPlugin *self = (TestPlugin *) plugin;

	(void) cancellable;
	(void) error;
	return g_object_ref (self->apps);
}

static gboolean
test_plugin_install (GsPlugin *plugin, GsApp *app, GCancellable *cancellable, GError **error)
{
	TestPlugin *self = (TestPlugin *) plugin;

	(void) cancellable;

	if (g_strcmp0 (self->source, "flatpak") == 0) {
		g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_FAILED,
		                     "not available in any Flatpak remote");
		return FALSE;
	}

	self->install_count++;
	gs_app_set_state (app, GS_APP_STATE_INSTALLED);
	return TRUE;
}

static void
test_plugin_iface_init (GsPluginInterface *iface)
{
	iface->list_installed = test_plugin_list_installed;
	iface->list_updates = test_plugin_list_updates;
	iface->search = test_plugin_search;
	iface->install = test_plugin_install;
}

static void
test_plugin_finalize (GObject *object)
{
	TestPlugin *self = (TestPlugin *) object;

	g_clear_object (&self->apps);
	g_free (self->source);

	G_OBJECT_CLASS (test_plugin_parent_class)->finalize (object);
}

static void
test_plugin_get_property (GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
	TestPlugin *self = (TestPlugin *) object;

	switch (prop_id) {
	case TP_PROP_SOURCE:
		g_value_set_string (value, self->source);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
test_plugin_set_property (GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
	TestPlugin *self = (TestPlugin *) object;

	switch (prop_id) {
	case TP_PROP_SOURCE:
		g_free (self->source);
		self->source = g_value_dup_string (value);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
test_plugin_class_init (TestPluginClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = test_plugin_finalize;
	object_class->get_property = test_plugin_get_property;
	object_class->set_property = test_plugin_set_property;

	tp_props[TP_PROP_SOURCE] =
		g_param_spec_string ("source", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, TP_N_PROPS, tp_props);
}

static void
test_plugin_init (TestPlugin *self)
{
	self->apps = gs_app_list_new ();
}

static TestPlugin *
test_plugin_new (const gchar *source)
{
	return g_object_new (test_plugin_get_type (), "source", source, NULL);
}

static void
test_plugin_add (TestPlugin *self, const gchar *id, const gchar *name, const gchar *source)
{
	g_autoptr (GsApp) app = gs_app_new (id);

	gs_app_set_name (app, name);
	gs_app_set_source (app, source);
	gs_app_list_add (self->apps, app);
}

/* ---- Async helpers ------------------------------------------------------- */

typedef struct {
	GMainLoop *loop;
	GsAppList *list;
	GError *error;
} ListState;

static void
on_list_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	ListState *state = data;

	state->list = gs_plugin_loader_list_installed_finish (GS_PLUGIN_LOADER (source),
	                                                      result, &state->error);
	g_main_loop_quit (state->loop);
}

static GsAppList *
run_list_installed (GsPluginLoader *loader)
{
	ListState state = { 0 };

	state.loop = g_main_loop_new (NULL, FALSE);
	gs_plugin_loader_list_installed_async (loader, NULL, on_list_ready, &state);
	g_main_loop_run (state.loop);
	g_main_loop_unref (state.loop);

	g_assert_no_error (state.error);
	g_assert_nonnull (state.list);
	return state.list;
}

typedef struct {
	GMainLoop *loop;
	GsAppList *list;
	GError *error;
} UpdatesState;

static void
on_updates_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	UpdatesState *state = data;

	state->list = gs_plugin_loader_list_updates_finish (GS_PLUGIN_LOADER (source),
	                                                    result, &state->error);
	g_main_loop_quit (state->loop);
}

static GsAppList *
run_list_updates (GsPluginLoader *loader)
{
	UpdatesState state = { 0 };

	state.loop = g_main_loop_new (NULL, FALSE);
	gs_plugin_loader_list_updates_async (loader, NULL, on_updates_ready, &state);
	g_main_loop_run (state.loop);
	g_main_loop_unref (state.loop);

	g_assert_no_error (state.error);
	g_assert_nonnull (state.list);
	return state.list;
}

typedef struct {
	GMainLoop *loop;
	GsAppList *list;
	GError *error;
} SearchState;

static void
on_search_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	SearchState *state = data;

	state->list = gs_plugin_loader_search_finish (GS_PLUGIN_LOADER (source),
	                                              result, &state->error);
	g_main_loop_quit (state->loop);
}

static GsAppList *
run_search (GsPluginLoader *loader, const gchar *term)
{
	SearchState state = { 0 };

	state.loop = g_main_loop_new (NULL, FALSE);
	gs_plugin_loader_search_async (loader, term, NULL, on_search_ready, &state);
	g_main_loop_run (state.loop);
	g_main_loop_unref (state.loop);

	g_assert_no_error (state.error);
	g_assert_nonnull (state.list);
	return state.list;
}

typedef struct {
	GMainLoop *loop;
	gboolean ok;
	GError *error;
} InstallState;

static void
on_install_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	InstallState *state = data;

	state->ok = gs_plugin_loader_install_finish (GS_PLUGIN_LOADER (source),
	                                             result, &state->error);
	g_main_loop_quit (state->loop);
}

/* ---- Tests --------------------------------------------------------------- */

static void
test_loader_aggregation (void)
{
	g_autoptr (GsPluginLoader) loader = gs_plugin_loader_new ();
	g_autoptr (TestPlugin) p1 = test_plugin_new ("system");
	g_autoptr (TestPlugin) p2 = test_plugin_new ("system");
	g_autoptr (GsAppList) list = NULL;

	test_plugin_add (p1, "one", "One", "system");
	test_plugin_add (p1, "shared", "Shared", "system");
	test_plugin_add (p2, "two", "Two", "flatpak");
	test_plugin_add (p2, "shared", "Shared", "system");

	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p1));
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p2));

	g_assert_cmpuint (gs_plugin_loader_get_n_plugins (loader), ==, 2);

	list = run_list_installed (loader);
	g_assert_cmpuint (gs_app_list_length (list), ==, 3);
}

static void
test_loader_updates (void)
{
	g_autoptr (GsPluginLoader) loader = gs_plugin_loader_new ();
	g_autoptr (TestPlugin) p1 = test_plugin_new ("system");
	g_autoptr (GsAppList) list = NULL;

	test_plugin_add (p1, "one", "One", "system");
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p1));

	list = run_list_updates (loader);
	g_assert_cmpuint (gs_app_list_length (list), ==, 1);
}

static void
test_loader_search (void)
{
	g_autoptr (GsPluginLoader) loader = gs_plugin_loader_new ();
	g_autoptr (TestPlugin) p1 = test_plugin_new ("system");
	g_autoptr (GsAppList) result = NULL;

	test_plugin_add (p1, "calculator", "Calculator", "system");
	test_plugin_add (p1, "editor", "Text Editor", "system");
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p1));

	result = run_search (loader, "Calc");
	g_assert_cmpuint (gs_app_list_length (result), ==, 1);
	g_assert_cmpstr (gs_app_get_id (gs_app_list_get (result, 0)), ==, "calculator");
}

static gboolean
run_install (GsPluginLoader *loader, GsApp *app, GError **error)
{
	InstallState state = { 0 };

	state.loop = g_main_loop_new (NULL, FALSE);
	gs_plugin_loader_install_async (loader, app, NULL, on_install_ready, &state);
	g_main_loop_run (state.loop);
	g_main_loop_unref (state.loop);

	if (state.error != NULL)
		g_propagate_error (error, g_steal_pointer (&state.error));

	return state.ok;
}

static void
test_loader_install (void)
{
	g_autoptr (GsPluginLoader) loader = gs_plugin_loader_new ();
	g_autoptr (TestPlugin) p1 = test_plugin_new ("system");
	g_autoptr (GsApp) app = gs_app_new ("org.example.App");
	g_autoptr (GError) error = NULL;
	gboolean ok;

	gs_app_set_source (app, "system");
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p1));

	ok = run_install (loader, app, &error);

	g_assert_no_error (error);
	g_assert_true (ok);
	g_assert_cmpint (gs_app_get_state (app), ==, GS_APP_STATE_INSTALLED);
	g_assert_cmpuint (p1->install_count, ==, 1);
}

static void
test_loader_dispatch (void)
{
	g_autoptr (GsPluginLoader) loader = gs_plugin_loader_new ();
	g_autoptr (TestPlugin) p_flat = test_plugin_new ("flatpak");
	g_autoptr (TestPlugin) p_sys = test_plugin_new ("system");
	g_autoptr (GsApp) app = gs_app_new ("hello");
	g_autoptr (GError) error = NULL;
	gboolean ok;

	gs_app_set_source (app, "system");

	/* The flatpak plugin is added first; without source dispatch its
	 * "not available in any Flatpak remote" error would be reported. */
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p_flat));
	gs_plugin_loader_add_plugin (loader, GS_PLUGIN (p_sys));

	ok = run_install (loader, app, &error);

	g_assert_no_error (error);
	g_assert_true (ok);
	g_assert_cmpint (gs_app_get_state (app), ==, GS_APP_STATE_INSTALLED);
	g_assert_cmpuint (p_sys->install_count, ==, 1);
	g_assert_cmpuint (p_flat->install_count, ==, 0);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/plugin-loader/aggregation", test_loader_aggregation);
	g_test_add_func ("/plugin-loader/updates", test_loader_updates);
	g_test_add_func ("/plugin-loader/search", test_loader_search);
	g_test_add_func ("/plugin-loader/install", test_loader_install);
	g_test_add_func ("/plugin-loader/dispatch", test_loader_dispatch);

	return g_test_run ();
}
