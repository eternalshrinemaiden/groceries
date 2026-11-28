/* test-daemon-run.c
 *
 * Integration test: spawn groceries-daemon on a private session bus and
 * verify it owns its name and answers Ping.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <gio/gio.h>
#include <glib.h>
#include <signal.h>

#include "gs-daemon-interface.h"

static void
test_daemon_ping (void)
{
	g_autoptr (GTestDBus) bus = NULL;
	g_autoptr (GError) error = NULL;
	g_autoptr (GDBusConnection) connection = NULL;
	g_autoptr (GSubprocess) proc = NULL;
	g_autoptr (GVariant) reply = NULL;
	const gchar *daemon_bin = g_getenv ("GROCERIES_DAEMON");
	const gchar *pong = NULL;
	guint i;

	g_assert_nonnull (daemon_bin);

	bus = g_test_dbus_new (G_TEST_DBUS_NONE);
	g_test_dbus_up (bus);

	proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error,
	                         daemon_bin, "--session", NULL);
	g_assert_no_error (error);

	connection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, &error);
	g_assert_no_error (error);

	for (i = 0; i < 50 && reply == NULL; i++) {
		reply = g_dbus_connection_call_sync (connection,
		                                     GS_DAEMON_NAME,
		                                     GS_DAEMON_PATH,
		                                     GS_DAEMON_INTERFACE,
		                                     "Ping",
		                                     NULL,
		                                     G_VARIANT_TYPE ("(s)"),
		                                     G_DBUS_CALL_FLAGS_NONE,
		                                     1000, NULL, &error);
		if (reply == NULL) {
			g_clear_error (&error);
			g_usleep (100 * 1000);
		}
	}

	if (reply == NULL) {
		g_test_message ("ping failed: %s",
		                error != NULL ? error->message : "unknown error");
	}
	g_assert_nonnull (reply);
	g_variant_get (reply, "(&s)", &pong);
	g_assert_cmpstr (pong, ==, "pong");

	g_subprocess_send_signal (proc, SIGTERM);
	g_subprocess_wait (proc, NULL, NULL);

	g_dbus_connection_close_sync (connection, NULL, NULL);
	g_clear_object (&connection);

	g_test_dbus_down (bus);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/daemon-run/ping", test_daemon_ping);

	return g_test_run ();
}
