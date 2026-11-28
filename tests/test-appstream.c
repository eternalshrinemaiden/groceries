/* test-appstream.c
 *
 * Hermetic tests for AppStream loading and matching against a small
 * catalog fixture.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib.h>

#include "gs-app-list.h"
#include "gs-appstream.h"

static GsAppstream *
load_fixture (void)
{
	const gchar *dir = g_getenv ("GROCERIES_TEST_APPCATALOG_DIR");
	g_autoptr (GError) error = NULL;
	GsAppstream *self;

	g_assert_nonnull (dir);
	g_assert_true (g_file_test (dir, G_FILE_TEST_IS_DIR));

	self = gs_appstream_new ();
	gs_appstream_set_std_data_locations (self, FALSE);
	gs_appstream_add_data_location (self, dir, AS_FORMAT_STYLE_CATALOG);

	g_assert_true (gs_appstream_load (self, NULL, &error));
	g_assert_no_error (error);

	return self;
}

static void
test_appstream_search (void)
{
	g_autoptr (GsAppstream) self = load_fixture ();
	g_autoptr (GsAppList) list = gs_appstream_search (self, "Hello");

	g_assert_cmpuint (gs_app_list_length (list), >=, 1);
	g_assert_nonnull (gs_app_list_find_by_id (list, "org.example.Hello"));
}

static void
test_appstream_get_components (void)
{
	g_autoptr (GsAppstream) self = load_fixture ();
	g_autoptr (GsAppList) list = gs_appstream_get_components (self, 0);

	g_assert_cmpuint (gs_app_list_length (list), ==, 1);
	g_assert_nonnull (gs_app_list_find_by_id (list, "org.example.Hello"));
}

static void
test_appstream_refine_flatpak (void)
{
	g_autoptr (GsAppstream) self = load_fixture ();
	g_autoptr (GsApp) app = gs_app_new ("org.example.Hello");

	gs_app_set_source (app, "flatpak");

	g_assert_true (gs_appstream_refine_app (self, app));
	g_assert_cmpstr (gs_app_get_name (app), ==, "Hello");
	g_assert_cmpstr (gs_app_get_summary (app), ==, "Say hello to the world");
	g_assert_nonnull (gs_app_get_description (app));
	g_assert_cmpstr (gs_app_get_license (app), ==, "GPL-3.0-or-later");
	g_assert_cmpint (gs_app_get_kind (app), ==, GS_APP_KIND_DESKTOP);
}

static void
test_appstream_refine_alpm (void)
{
	g_autoptr (GsAppstream) self = load_fixture ();
	g_autoptr (GsApp) app = gs_app_new ("hello");

	gs_app_set_source (app, "system");

	g_assert_true (gs_appstream_refine_app (self, app));
	g_assert_cmpstr (gs_app_get_name (app), ==, "Hello");
	g_assert_cmpint (gs_app_get_kind (app), ==, GS_APP_KIND_DESKTOP);
}

static void
test_appstream_refine_no_match (void)
{
	g_autoptr (GsAppstream) self = load_fixture ();
	g_autoptr (GsApp) app = gs_app_new ("no-such-package");

	gs_app_set_source (app, "system");

	g_assert_false (gs_appstream_refine_app (self, app));
}

/* Opt-in: load the real system AppStream catalog. */
static void
test_appstream_real (void)
{
	g_autoptr (GsAppstream) self = NULL;
	g_autoptr (GsAppList) list = NULL;
	g_autoptr (GError) error = NULL;
	guint n;

	if (g_getenv ("GROCERIES_TEST_REAL_APPSTREAM") == NULL) {
		g_test_skip ("set GROCERIES_TEST_REAL_APPSTREAM=1 to run");
		return;
	}

	self = gs_appstream_new ();
	if (!gs_appstream_load (self, NULL, &error)) {
		g_test_skip (error->message);
		return;
	}

	list = gs_appstream_search (self, "Inkscape");
	n = gs_app_list_length (list);
	g_test_message ("appstream search 'Inkscape': %u", n);

	if (n > 0) {
		GsApp *app = gs_app_list_get (list, 0);
		g_test_message ("sample: id=%s name=%s",
		                gs_app_get_id (app), gs_app_get_name (app));
	}

	g_assert_cmpuint (n, >, 0);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/appstream/search", test_appstream_search);
	g_test_add_func ("/appstream/components", test_appstream_get_components);
	g_test_add_func ("/appstream/refine-flatpak", test_appstream_refine_flatpak);
	g_test_add_func ("/appstream/refine-alpm", test_appstream_refine_alpm);
	g_test_add_func ("/appstream/refine-no-match", test_appstream_refine_no_match);
	g_test_add_func ("/appstream/real", test_appstream_real);

	return g_test_run ();
}
