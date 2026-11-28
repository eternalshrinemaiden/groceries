/* test-daemon-interface.c
 *
 * Smoke test: the shared D-Bus introspection XML is well-formed and
 * exposes the expected methods.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <gio/gio.h>
#include <glib.h>

#include "gs-daemon-interface.h"

static void
test_interface_xml_parses (void)
{
	g_autoptr (GError) error = NULL;
	g_autoptr (GDBusNodeInfo) info = NULL;
	GDBusInterfaceInfo *iface;

	info = g_dbus_node_info_new_for_xml (GS_DAEMON_INTROSPECTION_XML, &error);
	g_assert_no_error (error);
	g_assert_nonnull (info);

	iface = g_dbus_node_info_lookup_interface (info, GS_DAEMON_INTERFACE);
	g_assert_nonnull (iface);
	g_assert_nonnull (g_dbus_interface_info_lookup_method (iface, "Ping"));
	g_assert_nonnull (g_dbus_interface_info_lookup_method (iface, "GetVersion"));
	g_assert_nonnull (g_dbus_interface_info_lookup_method (iface, "Install"));
	g_assert_nonnull (g_dbus_interface_info_lookup_method (iface, "Remove"));
	g_assert_nonnull (g_dbus_interface_info_lookup_method (iface, "Update"));
	g_assert_nonnull (g_dbus_interface_info_lookup_signal (iface, "Progress"));
}

static void
test_constants (void)
{
	g_assert_cmpstr (GS_DAEMON_NAME, ==, "org.svyata.Groceries.Daemon");
	g_assert_cmpstr (GS_DAEMON_PATH, ==, "/org/svyata/Groceries/Daemon");
	g_assert_cmpstr (GS_DAEMON_INTERFACE, ==, "org.svyata.Groceries.Daemon");
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/daemon/interface-xml-parses", test_interface_xml_parses);
	g_test_add_func ("/daemon/constants", test_constants);

	return g_test_run ();
}
