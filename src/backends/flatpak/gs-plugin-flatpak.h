/* gs-plugin-flatpak.h
 *
 * Flatpak backend plugin (read operations). Implements GsPlugin for a
 * single Flatpak installation (user or system).
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <flatpak.h>
#include <glib-object.h>

#include "gs-plugin.h"

G_BEGIN_DECLS

#define GS_TYPE_PLUGIN_FLATPAK (gs_plugin_flatpak_get_type ())
G_DECLARE_FINAL_TYPE (GsPluginFlatpak, gs_plugin_flatpak, GS, PLUGIN_FLATPAK, GObject)

/* Opens the standard user or system installation. Never fails to
 * construct: if the installation cannot be opened, list/search return
 * empty results and a warning is logged. */
GsPluginFlatpak *gs_plugin_flatpak_new (GsAppScope scope);

/* For tests and custom locations. */
GsPluginFlatpak *gs_plugin_flatpak_new_for_path (GFile       *path,
                                                 gboolean     user,
                                                 const gchar *source,
                                                 GsAppScope   scope);

const gchar *gs_plugin_flatpak_get_source (GsPluginFlatpak *self);

gboolean gs_plugin_flatpak_launch (GsPluginFlatpak *self,
                                   GsApp           *app,
                                   GCancellable    *cancellable,
                                   GError         **error);

G_END_DECLS
