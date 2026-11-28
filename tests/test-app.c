/* test-app.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib.h>

#include "gs-app.h"

static void
test_app_properties (void)
{
	g_autoptr (GsApp) app = gs_app_new ("org.example.App");

	g_assert_cmpstr (gs_app_get_id (app), ==, "org.example.App");
	g_assert_cmpstr (gs_app_get_name (app), ==, NULL);
	g_assert_cmpint (gs_app_get_state (app), ==, GS_APP_STATE_UNKNOWN);

	gs_app_set_name (app, "Example");
	gs_app_set_summary (app, "An example application");
	gs_app_set_state (app, GS_APP_STATE_INSTALLED);
	gs_app_set_kind (app, GS_APP_KIND_DESKTOP);
	gs_app_set_size_installed (app, 4096);

	g_assert_cmpstr (gs_app_get_name (app), ==, "Example");
	g_assert_cmpstr (gs_app_get_summary (app), ==, "An example application");
	g_assert_cmpint (gs_app_get_state (app), ==, GS_APP_STATE_INSTALLED);
	g_assert_cmpint (gs_app_get_kind (app), ==, GS_APP_KIND_DESKTOP);
	g_assert_cmpuint (gs_app_get_size_installed (app), ==, 4096);
}

static void
test_app_unique_id (void)
{
	g_autoptr (GsApp) app = gs_app_new ("org.example.App");
	g_autofree gchar *uuid = NULL;

	uuid = gs_app_get_unique_id (app);
	g_assert_cmpstr (uuid, ==, "org.example.App");

	gs_app_set_source (app, "system");
	g_free (uuid);
	uuid = gs_app_get_unique_id (app);
	g_assert_cmpstr (uuid, ==, "system:org.example.App");
}

static void
test_app_compare_by_name (void)
{
	g_autoptr (GsApp) a = gs_app_new ("a");
	g_autoptr (GsApp) b = gs_app_new ("b");
	GsApp *ptrs[2];

	gs_app_set_name (a, "Apple");
	gs_app_set_name (b, "Banana");

	ptrs[0] = a;
	ptrs[1] = b;

	g_assert_cmpint (gs_app_compare_by_name (&ptrs[0], &ptrs[1]), <, 0);
	g_assert_cmpint (gs_app_compare_by_name (&ptrs[1], &ptrs[0]), >, 0);
}

static void
test_app_keywords (void)
{
	g_autoptr (GsApp) app = gs_app_new ("org.example.App");
	const gchar * const keywords[] = { "example", "test", NULL };
	const gchar * const *result;

	gs_app_set_keywords (app, keywords);
	result = gs_app_get_keywords (app);

	g_assert_nonnull (result);
	g_assert_cmpstr (result[0], ==, "example");
	g_assert_cmpstr (result[1], ==, "test");
	g_assert_null (result[2]);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/app/properties", test_app_properties);
	g_test_add_func ("/app/unique-id", test_app_unique_id);
	g_test_add_func ("/app/compare-by-name", test_app_compare_by_name);
	g_test_add_func ("/app/keywords", test_app_keywords);

	return g_test_run ();
}
