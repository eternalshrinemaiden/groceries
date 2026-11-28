/* gs-app-tile.h
 *
 * Reusable widgets mirroring GNOME Software: an app card tile, a featured
 * banner tile, a category tile and an app list row.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <gtk/gtk.h>

#include "gs-app.h"

G_BEGIN_DECLS

/* A GtkFlowBox-compatible card tile (icon + name). */
GtkWidget *gs_app_tile_new (GsApp *app);

/* A large featured banner tile (GtkButton) for the overview carousel. */
GtkWidget *gs_feature_tile_new (GsApp *app);

/* A category tile (GtkFlowBoxChild-compatible box). */
GtkWidget *gs_category_tile_new (const gchar *label, const gchar *icon_name);

/* A GtkListBoxRow: icon, name, summary and an action button. */
GtkWidget *gs_app_row_new (GsApp *app);

/* The action button embedded in a row created by gs_app_row_new(). */
GtkWidget *gs_app_row_get_action_button (GtkWidget *row);

G_END_DECLS
