/* gs-plugin.h
 *
 * Backend plugin interface. Plugins provide package sources (Arch
 * repositories via libalpm, Flatpak, ...). All vfuncs run off the main
 * thread: the GsPluginLoader invokes them from worker threads and exposes
 * an asynchronous API to the UI.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <gio/gio.h>
#include <glib-object.h>

#include "gs-app.h"
#include "gs-app-list.h"

G_BEGIN_DECLS

#define GS_TYPE_PLUGIN (gs_plugin_get_type ())
G_DECLARE_INTERFACE (GsPlugin, gs_plugin, GS, PLUGIN, GObject)

typedef enum {
	GS_PLUGIN_ERROR_FAILED,
	GS_PLUGIN_ERROR_NOT_SUPPORTED,
	GS_PLUGIN_ERROR_INTERNAL,
} GsPluginError;

#define GS_PLUGIN_ERROR (gs_plugin_error_quark ())
GQuark gs_plugin_error_quark (void);

struct _GsPluginInterface
{
	GTypeInterface parent_iface;

	gboolean   (*setup)          (GsPlugin     *self,
	                              GCancellable *cancellable,
	                              GError      **error);
	GsAppList *(*list_installed) (GsPlugin     *self,
	                              GCancellable *cancellable,
	                              GError      **error);
	GsAppList *(*list_updates)   (GsPlugin     *self,
	                              GCancellable *cancellable,
	                              GError      **error);
	GsAppList *(*search)         (GsPlugin     *self,
	                              const gchar  *term,
	                              GCancellable *cancellable,
	                              GError      **error);
	gboolean   (*get_details)    (GsPlugin     *self,
	                              GsApp        *app,
	                              GCancellable *cancellable,
	                              GError      **error);
	gboolean   (*install)        (GsPlugin     *self,
	                              GsApp        *app,
	                              GCancellable *cancellable,
	                              GError      **error);
	gboolean   (*remove)         (GsPlugin     *self,
	                              GsApp        *app,
	                              GCancellable *cancellable,
	                              GError      **error);
	gboolean   (*update)         (GsPlugin     *self,
	                              GsApp        *app,
	                              GCancellable *cancellable,
	                              GError      **error);
};

gboolean   gs_plugin_setup          (GsPlugin     *self,
                                     GCancellable *cancellable,
                                     GError      **error);
GsAppList *gs_plugin_list_installed (GsPlugin     *self,
                                     GCancellable *cancellable,
                                     GError      **error);
GsAppList *gs_plugin_list_updates  (GsPlugin     *self,
                                     GCancellable *cancellable,
                                     GError      **error);
GsAppList *gs_plugin_search         (GsPlugin     *self,
                                     const gchar  *term,
                                     GCancellable *cancellable,
                                     GError      **error);
gboolean   gs_plugin_get_details    (GsPlugin     *self,
                                     GsApp        *app,
                                     GCancellable *cancellable,
                                     GError      **error);
gboolean   gs_plugin_install        (GsPlugin     *self,
                                     GsApp        *app,
                                     GCancellable *cancellable,
                                     GError      **error);
gboolean   gs_plugin_remove         (GsPlugin     *self,
                                     GsApp        *app,
                                     GCancellable *cancellable,
                                     GError      **error);
gboolean   gs_plugin_update         (GsPlugin     *self,
                                     GsApp        *app,
                                     GCancellable *cancellable,
                                     GError      **error);

G_END_DECLS
