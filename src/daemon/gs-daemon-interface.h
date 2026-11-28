/* gs-daemon-interface.h
 *
 * Shared D-Bus interface definition for the Groceries privileged daemon.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#define GS_DAEMON_NAME "org.svyata.Groceries.Daemon"
#define GS_DAEMON_PATH "/org/svyata/Groceries/Daemon"
#define GS_DAEMON_INTERFACE "org.svyata.Groceries.Daemon"

/* Kept in sync with data/dbus/org.svyata.Groceries.Daemon.xml */
#define GS_DAEMON_INTROSPECTION_XML \
	"<node>" \
	"  <interface name='" GS_DAEMON_INTERFACE "'>" \
	"    <method name='Ping'>" \
	"      <arg type='s' name='response' direction='out'/>" \
	"    </method>" \
	"    <method name='GetVersion'>" \
	"      <arg type='s' name='version' direction='out'/>" \
	"    </method>" \
	"    <method name='Install'>" \
	"      <arg type='s' name='pkgname' direction='in'/>" \
	"    </method>" \
	"    <method name='Remove'>" \
	"      <arg type='s' name='pkgname' direction='in'/>" \
	"    </method>" \
	"    <method name='Update'>" \
	"      <arg type='s' name='pkgname' direction='in'/>" \
	"    </method>" \
	"    <signal name='Progress'>" \
	"      <arg type='s' name='operation'/>" \
	"      <arg type='s' name='status'/>" \
	"      <arg type='u' name='percent'/>" \
	"    </signal>" \
	"  </interface>" \
	"</node>"
