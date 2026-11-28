/* test-alpm.c
 *
 * Hermetic tests for the libalpm backend using a temporary, empty root.
 * No real pacman database is required. An opt-in test can query the real
 * system database.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib.h>
#include <glib/gstdio.h>

#include "gs-app-list.h"
#include "gs-plugin-alpm.h"
#include "gs-plugin.h"

static void
test_alpm_empty_root (void)
{
	g_autofree gchar *tmpdir = g_dir_make_tmp ("groceries-alpm-XXXXXX", NULL);
	g_autofree gchar *dbpath = NULL;
	g_autofree gchar *sync_dir = NULL;
	g_autofree gchar *local_dir = NULL;
	g_autoptr (GsPluginAlpm) plugin = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;

	g_assert_nonnull (tmpdir);
	dbpath = g_build_filename (tmpdir, "db", NULL);
	sync_dir = g_build_filename (dbpath, "sync", NULL);
	local_dir = g_build_filename (dbpath, "local", NULL);
	g_mkdir_with_parents (sync_dir, 0755);
	g_mkdir_with_parents (local_dir, 0755);

	plugin = gs_plugin_alpm_new_for_root (tmpdir, dbpath, "system-test");
	g_assert_true (GS_IS_PLUGIN_ALPM (plugin));
	g_assert_cmpstr (gs_plugin_alpm_get_source (plugin), ==, "system-test");

	g_assert_true (gs_plugin_setup (GS_PLUGIN (plugin), NULL, &error));
	g_assert_no_error (error);

	list = gs_plugin_list_installed (GS_PLUGIN (plugin), NULL, &error);
	g_assert_no_error (error);
	g_assert_nonnull (list);
	g_assert_cmpuint (gs_app_list_length (list), ==, 0);
}

static void
test_alpm_search_empty (void)
{
	g_autofree gchar *tmpdir = g_dir_make_tmp ("groceries-alpm-XXXXXX", NULL);
	g_autofree gchar *dbpath = NULL;
	g_autoptr (GsPluginAlpm) plugin = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;

	g_assert_nonnull (tmpdir);
	dbpath = g_build_filename (tmpdir, "db", NULL);
	g_mkdir_with_parents (g_build_filename (dbpath, "sync", NULL), 0755);
	g_mkdir_with_parents (g_build_filename (dbpath, "local", NULL), 0755);

	plugin = gs_plugin_alpm_new_for_root (tmpdir, dbpath, "system");

	list = gs_plugin_search (GS_PLUGIN (plugin), "anything", NULL, &error);
	g_assert_no_error (error);
	g_assert_nonnull (list);
	g_assert_cmpuint (gs_app_list_length (list), ==, 0);
}

/* Opt-in: query the real system database. */
static void
test_alpm_real_database (void)
{
	g_autoptr (GsPluginAlpm) plugin = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;
	guint n;

	if (g_getenv ("GROCERIES_TEST_REAL_ALPM") == NULL) {
		g_test_skip ("set GROCERIES_TEST_REAL_ALPM=1 to run");
		return;
	}

	plugin = gs_plugin_alpm_new ();
	if (!gs_plugin_setup (GS_PLUGIN (plugin), NULL, &error)) {
		g_test_skip (error->message);
		return;
	}

	list = gs_plugin_list_installed (GS_PLUGIN (plugin), NULL, &error);
	g_assert_no_error (error);
	g_assert_nonnull (list);

	n = gs_app_list_length (list);
	g_test_message ("real installed packages: %u", n);

	if (n > 0) {
		GsApp *app = gs_app_list_get (list, 0);
		g_test_message ("sample: id=%s name=%s version=%s size=%" G_GUINT64_FORMAT,
		                gs_app_get_id (app),
		                gs_app_get_name (app),
		                gs_app_get_version (app),
		                gs_app_get_size_installed (app));
	}

	g_assert_cmpuint (n, >, 0);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/alpm/empty-root", test_alpm_empty_root);
	g_test_add_func ("/alpm/search-empty", test_alpm_search_empty);
	g_test_add_func ("/alpm/real", test_alpm_real_database);

	return g_test_run ();
}
