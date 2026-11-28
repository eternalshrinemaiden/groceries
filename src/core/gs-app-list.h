/* gs-app-list.h
 *
 * An ordered, de-duplicated collection of GsApp objects.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>

#include "gs-app.h"

G_BEGIN_DECLS

#define GS_TYPE_APP_LIST (gs_app_list_get_type ())
G_DECLARE_FINAL_TYPE (GsAppList, gs_app_list, GS, APP_LIST, GObject)

GsAppList *gs_app_list_new (void);

guint gs_app_list_length (GsAppList *self);
GsApp *gs_app_list_get (GsAppList *self, guint index);

void gs_app_list_add (GsAppList *self, GsApp *app);
void gs_app_list_add_list (GsAppList *self, GsAppList *other);

GsApp *gs_app_list_find_by_id (GsAppList *self, const gchar *id);

/* Sort in place by display name. */
void gs_app_list_sort_by_name (GsAppList *self);

G_END_DECLS
