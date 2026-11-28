/* test-flatpak.c
 *
 * Hermetic tests for the Flatpak backend using a temporary, empty
 * installation path. No network or real Flatpak store is required.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib.h>
#include <glib/gstdio.h>

#include "gs-app-list.h"
#include "gs-plugin-flatpak.h"
#include "gs-plugin.h"

static void
test_flatpak_setup_and_source (void)
{
	g_autoptr (GFile) dir = NULL;
	g_autoptr (GsPluginFlatpak) plugin = NULL;
	g_autoptr (GError) error = NULL;

	dir = g_file_new_for_path ("/tmp");
	plugin = gs_plugin_flatpak_new_for_path (dir, TRUE, "flatpak-test", GS_APP_SCOPE_USER);
	g_assert_true (GS_IS_PLUGIN_FLATPAK (plugin));
	g_assert_cmpstr (gs_plugin_flatpak_get_source (plugin), ==, "flatpak-test");
	g_assert_true (gs_plugin_setup (GS_PLUGIN (plugin), NULL, &error));
	g_assert_no_error (error);
}

static void
test_flatpak_list_empty (void)
{
	g_autofree gchar *tmpdir = g_dir_make_tmp ("groceries-flatpak-XXXXXX", NULL);
	g_autoptr (GFile) dir = NULL;
	g_autoptr (GsPluginFlatpak) plugin = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;

	g_assert_nonnull (tmpdir);
	dir = g_file_new_for_path (tmpdir);
	plugin = gs_plugin_flatpak_new_for_path (dir, TRUE, "flatpak", GS_APP_SCOPE_USER);

	list = gs_plugin_list_installed (GS_PLUGIN (plugin), NULL, &error);
	if (list != NULL) {
		g_assert_no_error (error);
		g_assert_cmpuint (gs_app_list_length (list), ==, 0);
	} else {
		/* An empty directory is not a valid installation on some
		 * versions; propagating the error is acceptable. */
		g_assert_nonnull (error);
	}

	g_rmdir (tmpdir);
}

static void
test_flatpak_get_details (void)
{
	g_autoptr (GFile) dir = g_file_new_for_path ("/tmp");
	g_autoptr (GsPluginFlatpak) plugin = NULL;
	g_autoptr (GsApp) app = gs_app_new ("org.example.App");
	g_autoptr (GError) error = NULL;

	plugin = gs_plugin_flatpak_new_for_path (dir, TRUE, "flatpak", GS_APP_SCOPE_USER);

	g_assert_true (gs_plugin_get_details (GS_PLUGIN (plugin), app, NULL, &error));
	g_assert_no_error (error);
}

static void
test_flatpak_transactions_unavailable (void)
{
	g_autofree gchar *tmpdir = g_dir_make_tmp ("groceries-flatpak-XXXXXX", NULL);
	g_autoptr (GFile) dir = NULL;
	g_autoptr (GsPluginFlatpak) plugin = NULL;
	g_autoptr (GsApp) app = gs_app_new ("org.example.Missing");
	g_autoptr (GError) error = NULL;

	g_assert_nonnull (tmpdir);
	dir = g_file_new_for_path (tmpdir);
	plugin = gs_plugin_flatpak_new_for_path (dir, TRUE, "flatpak", GS_APP_SCOPE_USER);

	g_assert_false (gs_plugin_install (GS_PLUGIN (plugin), app, NULL, &error));
	g_assert_nonnull (error);
	g_clear_error (&error);

	g_assert_false (gs_plugin_remove (GS_PLUGIN (plugin), app, NULL, &error));
	g_assert_nonnull (error);
	g_clear_error (&error);

	g_assert_false (gs_plugin_update (GS_PLUGIN (plugin), app, NULL, &error));
	g_assert_nonnull (error);

	g_rmdir (tmpdir);
}

/* Opt-in: query the real user installation. Skipped by default. */
static void
test_flatpak_real_installation (void)
{
	g_autoptr (GsPluginFlatpak) plugin = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;
	guint n;

	if (g_getenv ("GROCERIES_TEST_REAL_FLATPAK") == NULL) {
		g_test_skip ("set GROCERIES_TEST_REAL_FLATPAK=1 to run");
		return;
	}

	n = 0;

	plugin = gs_plugin_flatpak_new (GS_APP_SCOPE_USER);
	list = gs_plugin_list_installed (GS_PLUGIN (plugin), NULL, &error);
	if (list == NULL) {
		g_test_skip (error->message);
		return;
	}
	n += gs_app_list_length (list);
	g_test_message ("real flatpak apps (user): %u", gs_app_list_length (list));
	g_clear_object (&list);
	g_clear_object (&plugin);

	plugin = gs_plugin_flatpak_new (GS_APP_SCOPE_SYSTEM);
	list = gs_plugin_list_installed (GS_PLUGIN (plugin), NULL, &error);
	if (list == NULL) {
		g_test_skip (error->message);
		return;
	}
	n += gs_app_list_length (list);
	g_test_message ("real flatpak apps (system): %u", gs_app_list_length (list));

	if (gs_app_list_length (list) > 0) {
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

	g_test_add_func ("/flatpak/setup-and-source", test_flatpak_setup_and_source);
	g_test_add_func ("/flatpak/list-empty", test_flatpak_list_empty);
	g_test_add_func ("/flatpak/get-details", test_flatpak_get_details);
	g_test_add_func ("/flatpak/transactions-unavailable",
	                 test_flatpak_transactions_unavailable);
	g_test_add_func ("/flatpak/real", test_flatpak_real_installation);

	return g_test_run ();
}
