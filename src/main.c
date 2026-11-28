/* main.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <adwaita.h>
#include <glib/gi18n.h>

#include "config.h"
#include "gs-application.h"

int
main (int argc, char *argv[])
{
	g_autoptr (GsApplication) application = NULL;

	bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
	bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
	textdomain (GETTEXT_PACKAGE);

	g_set_application_name (_("Groceries"));

	application = gs_application_new ();

	return g_application_run (G_APPLICATION (application), argc, argv);
}
