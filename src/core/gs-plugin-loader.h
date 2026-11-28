/* gs-plugin-loader.h
 *
 * Aggregates a set of GsPlugin backends and exposes an asynchronous,
 * main-thread-safe API. All backend work runs in worker threads.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <gio/gio.h>
#include <glib-object.h>

#include "gs-app.h"
#include "gs-app-list.h"
#include "gs-plugin.h"

G_BEGIN_DECLS

#define GS_TYPE_PLUGIN_LOADER (gs_plugin_loader_get_type ())
G_DECLARE_FINAL_TYPE (GsPluginLoader, gs_plugin_loader, GS, PLUGIN_LOADER, GObject)

GsPluginLoader *gs_plugin_loader_new (void);

void gs_plugin_loader_add_plugin (GsPluginLoader *self, GsPlugin *plugin);
guint gs_plugin_loader_get_n_plugins (GsPluginLoader *self);

void gs_plugin_loader_setup_async (GsPluginLoader      *self,
                                   GCancellable        *cancellable,
                                   GAsyncReadyCallback  callback,
                                   gpointer             user_data);
gboolean gs_plugin_loader_setup_finish (GsPluginLoader *self,
                                        GAsyncResult   *result,
                                        GError        **error);

void gs_plugin_loader_list_installed_async (GsPluginLoader      *self,
                                            GCancellable        *cancellable,
                                            GAsyncReadyCallback  callback,
                                            gpointer             user_data);
GsAppList *gs_plugin_loader_list_installed_finish (GsPluginLoader *self,
                                                   GAsyncResult   *result,
                                                   GError        **error);

void gs_plugin_loader_list_updates_async (GsPluginLoader      *self,
                                          GCancellable        *cancellable,
                                          GAsyncReadyCallback  callback,
                                          gpointer             user_data);
GsAppList *gs_plugin_loader_list_updates_finish (GsPluginLoader *self,
                                                 GAsyncResult   *result,
                                                 GError        **error);

void gs_plugin_loader_search_async (GsPluginLoader      *self,
                                    const gchar         *term,
                                    GCancellable        *cancellable,
                                    GAsyncReadyCallback  callback,
                                    gpointer             user_data);
GsAppList *gs_plugin_loader_search_finish (GsPluginLoader *self,
                                           GAsyncResult   *result,
                                           GError        **error);

void gs_plugin_loader_install_async (GsPluginLoader      *self,
                                     GsApp               *app,
                                     GCancellable        *cancellable,
                                     GAsyncReadyCallback  callback,
                                     gpointer             user_data);
gboolean gs_plugin_loader_install_finish (GsPluginLoader *self,
                                          GAsyncResult   *result,
                                          GError        **error);

void gs_plugin_loader_remove_async (GsPluginLoader      *self,
                                    GsApp               *app,
                                    GCancellable        *cancellable,
                                    GAsyncReadyCallback  callback,
                                    gpointer             user_data);
gboolean gs_plugin_loader_remove_finish (GsPluginLoader *self,
                                         GAsyncResult   *result,
                                         GError        **error);

void gs_plugin_loader_update_async (GsPluginLoader      *self,
                                    GsApp               *app,
                                    GCancellable        *cancellable,
                                    GAsyncReadyCallback  callback,
                                    gpointer             user_data);
gboolean gs_plugin_loader_update_finish (GsPluginLoader *self,
                                         GAsyncResult   *result,
                                         GError        **error);

G_END_DECLS
