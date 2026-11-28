/* gs-plugin-alpm.h
 *
 * libalpm backend plugin (read operations). Implements GsPlugin for the
 * local pacman database and the configured sync repositories.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>

#include "gs-plugin.h"

G_BEGIN_DECLS

#define GS_TYPE_PLUGIN_ALPM (gs_plugin_alpm_get_type ())
G_DECLARE_FINAL_TYPE (GsPluginAlpm, gs_plugin_alpm, GS, PLUGIN_ALPM, GObject)

/* Opens the system pacman databases: root "/" and dbpath "/var/lib/pacman". */
GsPluginAlpm *gs_plugin_alpm_new (void);

/* For tests and custom roots. @dbpath may be NULL to default to
 * "<root>/var/lib/pacman". */
GsPluginAlpm *gs_plugin_alpm_new_for_root (const gchar *root,
                                           const gchar *dbpath,
                                           const gchar *source);

const gchar *gs_plugin_alpm_get_source (GsPluginAlpm *self);

G_END_DECLS
