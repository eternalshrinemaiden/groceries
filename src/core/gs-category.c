/* gs-category.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-category.h"

struct _GsCategory
{
	GObject parent_instance;

	gchar *id;
	gchar *name;
	gchar *icon;
};

enum {
	PROP_0,
	PROP_ID,
	PROP_NAME,
	PROP_ICON,
	N_PROPS
};

static GParamSpec *props[N_PROPS];

G_DEFINE_TYPE (GsCategory, gs_category, G_TYPE_OBJECT)

static void
gs_category_get_property (GObject    *object,
                          guint       prop_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
	GsCategory *self = GS_CATEGORY (object);

	switch (prop_id) {
	case PROP_ID:
		g_value_set_string (value, self->id);
		break;
	case PROP_NAME:
		g_value_set_string (value, self->name);
		break;
	case PROP_ICON:
		g_value_set_string (value, self->icon);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_category_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
	GsCategory *self = GS_CATEGORY (object);

	switch (prop_id) {
	case PROP_ID:
		self->id = g_value_dup_string (value);
		break;
	case PROP_NAME:
		gs_category_set_name (self, g_value_get_string (value));
		break;
	case PROP_ICON:
		gs_category_set_icon (self, g_value_get_string (value));
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_category_finalize (GObject *object)
{
	GsCategory *self = GS_CATEGORY (object);

	g_free (self->id);
	g_free (self->name);
	g_free (self->icon);

	G_OBJECT_CLASS (gs_category_parent_class)->finalize (object);
}

static void
gs_category_class_init (GsCategoryClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->get_property = gs_category_get_property;
	object_class->set_property = gs_category_set_property;
	object_class->finalize = gs_category_finalize;

	props[PROP_ID] =
		g_param_spec_string ("id", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
	props[PROP_NAME] =
		g_param_spec_string ("name", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_ICON] =
		g_param_spec_string ("icon", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
gs_category_init (GsCategory *self)
{
	(void) self;
}

GsCategory *
gs_category_new (const gchar *id)
{
	g_return_val_if_fail (id != NULL, NULL);

	return g_object_new (GS_TYPE_CATEGORY, "id", id, NULL);
}

const gchar *
gs_category_get_id (GsCategory *self)
{
	g_return_val_if_fail (GS_IS_CATEGORY (self), NULL);
	return self->id;
}

const gchar *
gs_category_get_name (GsCategory *self)
{
	g_return_val_if_fail (GS_IS_CATEGORY (self), NULL);
	return self->name;
}

void
gs_category_set_name (GsCategory *self, const gchar *name)
{
	g_return_if_fail (GS_IS_CATEGORY (self));
	if (g_strcmp0 (self->name, name) == 0)
		return;
	g_free (self->name);
	self->name = g_strdup (name);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_NAME]);
}

const gchar *
gs_category_get_icon (GsCategory *self)
{
	g_return_val_if_fail (GS_IS_CATEGORY (self), NULL);
	return self->icon;
}

void
gs_category_set_icon (GsCategory *self, const gchar *icon)
{
	g_return_if_fail (GS_IS_CATEGORY (self));
	if (g_strcmp0 (self->icon, icon) == 0)
		return;
	g_free (self->icon);
	self->icon = g_strdup (icon);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ICON]);
}
