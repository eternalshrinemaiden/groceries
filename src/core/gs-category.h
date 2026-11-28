/* gs-category.h
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>

G_BEGIN_DECLS

#define GS_TYPE_CATEGORY (gs_category_get_type ())
G_DECLARE_FINAL_TYPE (GsCategory, gs_category, GS, CATEGORY, GObject)

GsCategory *gs_category_new (const gchar *id);

const gchar *gs_category_get_id (GsCategory *self);

const gchar *gs_category_get_name (GsCategory *self);
void gs_category_set_name (GsCategory *self, const gchar *name);

const gchar *gs_category_get_icon (GsCategory *self);
void gs_category_set_icon (GsCategory *self, const gchar *icon);

G_END_DECLS
