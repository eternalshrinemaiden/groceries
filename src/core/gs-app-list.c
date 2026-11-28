/* gs-app-list.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-app-list.h"

struct _GsAppList
{
	GObject parent_instance;

	GPtrArray *apps;       /* GsApp* */
	GHashTable *by_uuid;   /* unique id -> GsApp* (borrowed) */
};

G_DEFINE_TYPE (GsAppList, gs_app_list, G_TYPE_OBJECT)

static void
gs_app_list_finalize (GObject *object)
{
	GsAppList *self = GS_APP_LIST (object);

	g_clear_pointer (&self->apps, g_ptr_array_unref);
	g_clear_pointer (&self->by_uuid, g_hash_table_unref);

	G_OBJECT_CLASS (gs_app_list_parent_class)->finalize (object);
}

static void
gs_app_list_class_init (GsAppListClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = gs_app_list_finalize;
}

static void
gs_app_list_init (GsAppList *self)
{
	self->apps = g_ptr_array_new_with_free_func (g_object_unref);
	self->by_uuid = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
}

GsAppList *
gs_app_list_new (void)
{
	return g_object_new (GS_TYPE_APP_LIST, NULL);
}

guint
gs_app_list_length (GsAppList *self)
{
	g_return_val_if_fail (GS_IS_APP_LIST (self), 0);
	return self->apps->len;
}

GsApp *
gs_app_list_get (GsAppList *self, guint index)
{
	g_return_val_if_fail (GS_IS_APP_LIST (self), NULL);
	g_return_val_if_fail (index < self->apps->len, NULL);
	return g_ptr_array_index (self->apps, index);
}

void
gs_app_list_add (GsAppList *self, GsApp *app)
{
	g_autofree gchar *uuid = NULL;

	g_return_if_fail (GS_IS_APP_LIST (self));
	g_return_if_fail (GS_IS_APP (app));

	uuid = gs_app_get_unique_id (app);
	if (g_hash_table_contains (self->by_uuid, uuid))
		return;

	g_ptr_array_add (self->apps, g_object_ref (app));
	g_hash_table_insert (self->by_uuid, g_steal_pointer (&uuid), app);
}

void
gs_app_list_add_list (GsAppList *self, GsAppList *other)
{
	guint i;

	g_return_if_fail (GS_IS_APP_LIST (self));
	g_return_if_fail (GS_IS_APP_LIST (other));
	if (self == other)
		return;

	for (i = 0; i < other->apps->len; i++)
		gs_app_list_add (self, g_ptr_array_index (other->apps, i));
}

GsApp *
gs_app_list_find_by_id (GsAppList *self, const gchar *id)
{
	guint i;

	g_return_val_if_fail (GS_IS_APP_LIST (self), NULL);
	g_return_val_if_fail (id != NULL, NULL);

	for (i = 0; i < self->apps->len; i++) {
		GsApp *app = g_ptr_array_index (self->apps, i);
		g_autofree gchar *uuid = gs_app_get_unique_id (app);

		if (g_strcmp0 (gs_app_get_id (app), id) == 0 ||
		    g_strcmp0 (uuid, id) == 0)
			return app;
	}

	return NULL;
}

void
gs_app_list_sort_by_name (GsAppList *self)
{
	g_return_if_fail (GS_IS_APP_LIST (self));
	g_ptr_array_sort (self->apps, gs_app_compare_by_name);
}
