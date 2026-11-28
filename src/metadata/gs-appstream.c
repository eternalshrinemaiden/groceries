/* gs-appstream.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-appstream.h"

struct _GsAppstream
{
	GObject parent_instance;

	AsPool *pool;
	/* Both tables borrow AsComponent pointers owned by the pool. */
	GHashTable *by_id;
	GHashTable *by_pkgname;
};

G_DEFINE_TYPE (GsAppstream, gs_appstream, G_TYPE_OBJECT)

static void
gs_appstream_finalize (GObject *object)
{
	GsAppstream *self = GS_APPSTREAM (object);

	g_clear_object (&self->pool);
	g_clear_pointer (&self->by_id, g_hash_table_unref);
	g_clear_pointer (&self->by_pkgname, g_hash_table_unref);

	G_OBJECT_CLASS (gs_appstream_parent_class)->finalize (object);
}

static void
gs_appstream_class_init (GsAppstreamClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = gs_appstream_finalize;
}

static void
gs_appstream_init (GsAppstream *self)
{
	self->pool = as_pool_new ();
	as_pool_add_flags (self->pool,
	                   AS_POOL_FLAG_LOAD_OS_CATALOG |
	                   AS_POOL_FLAG_LOAD_OS_METAINFO |
	                   AS_POOL_FLAG_LOAD_OS_DESKTOP_FILES |
	                   AS_POOL_FLAG_LOAD_FLATPAK);
	self->by_id = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	self->by_pkgname = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
}

GsAppstream *
gs_appstream_new (void)
{
	return g_object_new (GS_TYPE_APPSTREAM, NULL);
}

void
gs_appstream_set_std_data_locations (GsAppstream *self, gboolean enabled)
{
	g_return_if_fail (GS_IS_APPSTREAM (self));
	as_pool_set_load_std_data_locations (self->pool, enabled);
}

void
gs_appstream_add_data_location (GsAppstream   *self,
                                const gchar   *directory,
                                AsFormatStyle  style)
{
	g_return_if_fail (GS_IS_APPSTREAM (self));
	g_return_if_fail (directory != NULL);
	as_pool_add_extra_data_location (self->pool, directory, style);
}

static void
gs_appstream_build_indexes (GsAppstream *self)
{
	AsComponentBox *box = as_pool_get_components (self->pool);
	guint i;

	g_hash_table_remove_all (self->by_id);
	g_hash_table_remove_all (self->by_pkgname);

	for (i = 0; i < as_component_box_len (box); i++) {
		AsComponent *cpt = as_component_box_index_safe (box, i);
		const gchar *id;
		gchar **pkgnames;

		id = as_component_get_id (cpt);
		if (id != NULL)
			g_hash_table_insert (self->by_id, g_strdup (id), cpt);

		pkgnames = as_component_get_pkgnames (cpt);
		if (pkgnames != NULL) {
			gchar **p;
			for (p = pkgnames; *p != NULL; p++)
				g_hash_table_insert (self->by_pkgname, g_strdup (*p), cpt);
		}
	}
}

gboolean
gs_appstream_load (GsAppstream   *self,
                   GCancellable  *cancellable,
                   GError       **error)
{
	g_return_val_if_fail (GS_IS_APPSTREAM (self), FALSE);

	if (!as_pool_load (self->pool, cancellable, error))
		return FALSE;

	gs_appstream_build_indexes (self);
	return TRUE;
}

static const gchar *
gs_appstream_component_icon (AsComponent *cpt)
{
	AsIcon *stock = as_component_get_icon_stock (cpt);

	if (stock != NULL && as_icon_get_name (stock) != NULL)
		return as_icon_get_name (stock);

	return as_component_get_id (cpt);
}

static gboolean
gs_appstream_component_is_desktop (AsComponent *cpt)
{
	GPtrArray *launchables = as_component_get_launchables (cpt);

	return launchables != NULL && launchables->len > 0;
}

static void
gs_appstream_enrich_app (GsApp *app, AsComponent *cpt)
{
	const gchar *name = as_component_get_name (cpt);
	const gchar *summary = as_component_get_summary (cpt);
	const gchar *description = as_component_get_description (cpt);
	const gchar *license = as_component_get_project_license (cpt);
	gchar **pkgnames = as_component_get_pkgnames (cpt);

	if (name != NULL)
		gs_app_set_name (app, name);
	if (summary != NULL)
		gs_app_set_summary (app, summary);
	if (description != NULL)
		gs_app_set_description (app, description);
	if (license != NULL)
		gs_app_set_license (app, license);

	gs_app_set_icon (app, gs_appstream_component_icon (cpt));

	if (pkgnames != NULL && pkgnames[0] != NULL)
		gs_app_set_keywords (app, (const gchar * const *) pkgnames);

	if (gs_appstream_component_is_desktop (cpt))
		gs_app_set_kind (app, GS_APP_KIND_DESKTOP);
}

static GsApp *
gs_appstream_component_to_app (AsComponent *cpt)
{
	g_autoptr (GsApp) app = gs_app_new (as_component_get_id (cpt));

	gs_app_set_source (app, "appstream");
	gs_app_set_state (app, GS_APP_STATE_UNKNOWN);
	gs_app_set_kind (app, GS_APP_KIND_UNKNOWN);

	gs_appstream_enrich_app (app, cpt);

	return g_steal_pointer (&app);
}

GsAppList *
gs_appstream_search (GsAppstream *self, const gchar *term)
{
	GsAppList *result = gs_app_list_new ();
	AsComponentBox *box;
	guint i;

	g_return_val_if_fail (GS_IS_APPSTREAM (self), result);
	g_return_val_if_fail (term != NULL, result);

	box = as_pool_search (self->pool, term);
	if (box == NULL)
		return result;

	for (i = 0; i < as_component_box_len (box); i++) {
		AsComponent *cpt = as_component_box_index_safe (box, i);
		g_autoptr (GsApp) app = gs_appstream_component_to_app (cpt);
		gs_app_list_add (result, app);
	}

	return result;
}

GsAppList *
gs_appstream_get_components (GsAppstream *self, guint limit)
{
	GsAppList *result = gs_app_list_new ();
	AsComponentBox *box;
	guint i;

	g_return_val_if_fail (GS_IS_APPSTREAM (self), result);

	box = as_pool_get_components_by_kind (self->pool, AS_COMPONENT_KIND_DESKTOP_APP);
	if (box == NULL)
		return result;

	for (i = 0; i < as_component_box_len (box); i++) {
		AsComponent *cpt = as_component_box_index_safe (box, i);
		g_autoptr (GsApp) app = gs_appstream_component_to_app (cpt);

		gs_app_list_add (result, app);
		if (limit > 0 && gs_app_list_length (result) >= limit)
			break;
	}

	gs_app_list_sort_by_name (result);
	return result;
}

GsAppList *
gs_appstream_get_components_by_category (GsAppstream *self,
                                         const gchar *category,
                                         guint        limit)
{
	GsAppList *result = gs_app_list_new ();
	AsComponentBox *box;
	g_auto (GStrv) categories = NULL;
	guint i;

	g_return_val_if_fail (GS_IS_APPSTREAM (self), result);

	if (category == NULL)
		return gs_appstream_get_components (self, limit);

	categories = g_new0 (gchar *, 2);
	categories[0] = g_strdup (category);

	box = as_pool_get_components_by_categories (self->pool, categories);
	if (box == NULL)
		return result;

	for (i = 0; i < as_component_box_len (box); i++) {
		AsComponent *cpt = as_component_box_index_safe (box, i);
		g_autoptr (GsApp) app = gs_appstream_component_to_app (cpt);

		gs_app_list_add (result, app);
		if (limit > 0 && gs_app_list_length (result) >= limit)
			break;
	}

	gs_app_list_sort_by_name (result);
	return result;
}

static AsComponent *
gs_appstream_lookup_by_id (GsAppstream *self, const gchar *id)
{
	if (id == NULL)
		return NULL;
	return g_hash_table_lookup (self->by_id, id);
}

static AsComponent *
gs_appstream_lookup_by_pkgname (GsAppstream *self, const gchar *pkgname)
{
	if (pkgname == NULL)
		return NULL;
	return g_hash_table_lookup (self->by_pkgname, pkgname);
}

gboolean
gs_appstream_refine_app (GsAppstream *self, GsApp *app)
{
	const gchar *source;
	const gchar *id;
	AsComponent *cpt = NULL;

	g_return_val_if_fail (GS_IS_APPSTREAM (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	source = gs_app_get_source (app);
	id = gs_app_get_id (app);

	if (source != NULL && g_str_has_prefix (source, "flatpak"))
		cpt = gs_appstream_lookup_by_id (self, id);
	else
		cpt = gs_appstream_lookup_by_pkgname (self, id);

	if (cpt == NULL)
		return FALSE;

	gs_appstream_enrich_app (app, cpt);
	return TRUE;
}
