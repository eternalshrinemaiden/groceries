/* test-app-list.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib.h>

#include "gs-app-list.h"

static GsApp *
make_app (const gchar *id, const gchar *name, const gchar *source)
{
	GsApp *app = gs_app_new (id);
	gs_app_set_name (app, name);
	gs_app_set_source (app, source);
	return app;
}

static void
test_app_list_dedupe (void)
{
	g_autoptr (GsAppList) list = gs_app_list_new ();
	g_autoptr (GsApp) app = make_app ("org.example.App", "Example", "system");

	gs_app_list_add (list, app);
	gs_app_list_add (list, app);

	g_assert_cmpuint (gs_app_list_length (list), ==, 1);
}

static void
test_app_list_sources_are_distinct (void)
{
	g_autoptr (GsAppList) list = gs_app_list_new ();
	g_autoptr (GsApp) a = make_app ("org.example.App", "Example", "system");
	g_autoptr (GsApp) b = make_app ("org.example.App", "Example", "flatpak");

	gs_app_list_add (list, a);
	gs_app_list_add (list, b);

	g_assert_cmpuint (gs_app_list_length (list), ==, 2);
}

static void
test_app_list_add_list (void)
{
	g_autoptr (GsAppList) a = gs_app_list_new ();
	g_autoptr (GsAppList) b = gs_app_list_new ();
	g_autoptr (GsApp) app1 = make_app ("one", "One", "system");
	g_autoptr (GsApp) app2 = make_app ("two", "Two", "flatpak");

	gs_app_list_add (a, app1);
	gs_app_list_add (b, app1);
	gs_app_list_add (b, app2);

	gs_app_list_add_list (a, b);

	g_assert_cmpuint (gs_app_list_length (a), ==, 2);
}

static void
test_app_list_find_by_id (void)
{
	g_autoptr (GsAppList) list = gs_app_list_new ();
	g_autoptr (GsApp) app = make_app ("org.example.App", "Example", "system");

	gs_app_list_add (list, app);

	g_assert_true (gs_app_list_find_by_id (list, "org.example.App") == app);
	g_assert_true (gs_app_list_find_by_id (list, "system:org.example.App") == app);
	g_assert_null (gs_app_list_find_by_id (list, "missing"));
}

static void
test_app_list_sort_by_name (void)
{
	g_autoptr (GsAppList) list = gs_app_list_new ();
	g_autoptr (GsApp) b = make_app ("b", "Banana", "system");
	g_autoptr (GsApp) a = make_app ("a", "Apple", "system");
	g_autoptr (GsApp) c = make_app ("c", "Cherry", "system");

	gs_app_list_add (list, b);
	gs_app_list_add (list, a);
	gs_app_list_add (list, c);

	gs_app_list_sort_by_name (list);

	g_assert_cmpstr (gs_app_get_name (gs_app_list_get (list, 0)), ==, "Apple");
	g_assert_cmpstr (gs_app_get_name (gs_app_list_get (list, 1)), ==, "Banana");
	g_assert_cmpstr (gs_app_get_name (gs_app_list_get (list, 2)), ==, "Cherry");
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/app-list/dedupe", test_app_list_dedupe);
	g_test_add_func ("/app-list/sources-are-distinct", test_app_list_sources_are_distinct);
	g_test_add_func ("/app-list/add-list", test_app_list_add_list);
	g_test_add_func ("/app-list/find-by-id", test_app_list_find_by_id);
	g_test_add_func ("/app-list/sort-by-name", test_app_list_sort_by_name);

	return g_test_run ();
}
