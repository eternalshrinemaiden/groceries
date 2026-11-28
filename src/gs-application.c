/* gs-application.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib/gi18n.h>

#include "config.h"
#include "gs-application.h"
#include "ui/gs-window.h"

#ifdef HAVE_FLATPAK
#include "gs-plugin-flatpak.h"
#endif
#ifdef HAVE_ALPM
#include "gs-plugin-alpm.h"
#endif
#ifdef HAVE_APPSTREAM
#include "gs-appstream.h"
#endif

struct _GsApplication
{
	AdwApplication parent_instance;

	GsPluginLoader *loader;
	GsAppstream *appstream;
};

G_DEFINE_TYPE (GsApplication, gs_application, ADW_TYPE_APPLICATION)

static void
gs_application_activate (GApplication *application)
{
	GtkWindow *window;

	window = gtk_application_get_active_window (GTK_APPLICATION (application));
	if (window == NULL)
		window = GTK_WINDOW (gs_window_new (GS_APPLICATION (application)));

	gtk_window_present (window);
}

static void
gs_application_about (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	GsApplication *self = GS_APPLICATION (user_data);
	GtkWindow *window = gtk_application_get_active_window (GTK_APPLICATION (self));
	AdwDialog *dialog = adw_about_dialog_new ();

	(void) action;
	(void) parameter;

	adw_about_dialog_set_application_name (ADW_ABOUT_DIALOG (dialog), _("Groceries"));
	adw_about_dialog_set_application_icon (ADW_ABOUT_DIALOG (dialog), APPLICATION_ID);
	adw_about_dialog_set_developer_name (ADW_ABOUT_DIALOG (dialog), "Svyata");
	adw_about_dialog_set_version (ADW_ABOUT_DIALOG (dialog), PACKAGE_VERSION);
	adw_about_dialog_set_comments (ADW_ABOUT_DIALOG (dialog),
	                               _("Application center for Arch Linux"));
	adw_about_dialog_set_website (ADW_ABOUT_DIALOG (dialog), "https://example.org/groceries");
	adw_about_dialog_set_license_type (ADW_ABOUT_DIALOG (dialog), GTK_LICENSE_GPL_3_0);

	adw_dialog_present (dialog, GTK_WIDGET (window));
}

static void
gs_application_quit (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	(void) action;
	(void) parameter;
	g_application_quit (G_APPLICATION (user_data));
}

static const GActionEntry app_entries[] = {
	{ .name = "about", .activate = gs_application_about },
	{ .name = "quit", .activate = gs_application_quit },
};

static void
gs_application_startup (GApplication *application)
{
	G_APPLICATION_CLASS (gs_application_parent_class)->startup (application);

	gtk_window_set_default_icon_name (APPLICATION_ID);

	g_action_map_add_action_entries (G_ACTION_MAP (application), app_entries,
	                                 G_N_ELEMENTS (app_entries), application);
}

static void
gs_application_finalize (GObject *object)
{
	GsApplication *self = GS_APPLICATION (object);

	g_clear_object (&self->loader);
	g_clear_object (&self->appstream);

	G_OBJECT_CLASS (gs_application_parent_class)->finalize (object);
}

static void
gs_application_class_init (GsApplicationClass *klass)
{
	GApplicationClass *app_class = G_APPLICATION_CLASS (klass);
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = gs_application_finalize;
	app_class->startup = gs_application_startup;
	app_class->activate = gs_application_activate;
}

static void
gs_application_init (GsApplication *self)
{
	GtkCssProvider *provider;
	g_autofree gchar *css_path = NULL;

	self->loader = gs_plugin_loader_new ();

#ifdef HAVE_FLATPAK
	gs_plugin_loader_add_plugin (self->loader,
	                             GS_PLUGIN (gs_plugin_flatpak_new (GS_APP_SCOPE_USER)));
	gs_plugin_loader_add_plugin (self->loader,
	                             GS_PLUGIN (gs_plugin_flatpak_new (GS_APP_SCOPE_SYSTEM)));
#endif
#ifdef HAVE_ALPM
	gs_plugin_loader_add_plugin (self->loader,
	                             GS_PLUGIN (gs_plugin_alpm_new ()));
#endif

#ifdef HAVE_APPSTREAM
	self->appstream = gs_appstream_new ();
#else
	self->appstream = NULL;
#endif

	if (g_file_test (PKGDATADIR "/style.css", G_FILE_TEST_EXISTS)) {
		provider = gtk_css_provider_new ();
		css_path = g_build_filename (PKGDATADIR, "style.css", NULL);
		gtk_css_provider_load_from_path (provider, css_path);
		gtk_style_context_add_provider_for_display (gdk_display_get_default (),
		                                            GTK_STYLE_PROVIDER (provider),
		                                            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	}
}

GsPluginLoader *
gs_application_get_plugin_loader (GsApplication *self)
{
	g_return_val_if_fail (GS_IS_APPLICATION (self), NULL);
	return self->loader;
}

GsAppstream *
gs_application_get_appstream (GsApplication *self)
{
	g_return_val_if_fail (GS_IS_APPLICATION (self), NULL);
	return self->appstream;
}

GsApplication *
gs_application_new (void)
{
	return g_object_new (GS_TYPE_APPLICATION,
	                     "application-id", APPLICATION_ID,
	                     "flags", G_APPLICATION_DEFAULT_FLAGS,
	                     NULL);
}
