/* gs-appstream.h
 *
 * AppStream metadata: loads the AppStream pool, indexes components by
 * their id and by the packages they provide, and enriches GsApp objects
 * coming from the backends.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <appstream.h>
#include <glib-object.h>

#include "gs-app.h"
#include "gs-app-list.h"

G_BEGIN_DECLS

#define GS_TYPE_APPSTREAM (gs_appstream_get_type ())
G_DECLARE_FINAL_TYPE (GsAppstream, gs_appstream, GS, APPSTREAM, GObject)

GsAppstream *gs_appstream_new (void);

/* Test hooks: control standard data locations and add a custom directory. */
void gs_appstream_set_std_data_locations (GsAppstream   *self,
                                          gboolean       enabled);
void gs_appstream_add_data_location (GsAppstream   *self,
                                     const gchar   *directory,
                                     AsFormatStyle  style);

gboolean gs_appstream_load (GsAppstream   *self,
                            GCancellable  *cancellable,
                            GError       **error);

/* Search the catalog; returns freshly built GsApp objects (source "appstream"). */
GsAppList *gs_appstream_search (GsAppstream *self, const gchar *term);

/* All desktop-application components, sorted by name, up to @limit
 * (0 = unlimited). */
GsAppList *gs_appstream_get_components (GsAppstream *self, guint limit);

/* Desktop-application components in @category (AppStream category id,
 * e.g. "Graphics"); @category NULL returns all. */
GsAppList *gs_appstream_get_components_by_category (GsAppstream *self,
                                                    const gchar *category,
                                                    guint        limit);

/* Enrich @app from the catalog. Returns TRUE if a matching component was
 * found. Matching is by component id for Flatpak apps and by provided
 * package name for repository packages. */
gboolean gs_appstream_refine_app (GsAppstream *self, GsApp *app);

G_END_DECLS
