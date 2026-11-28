/* gs-app.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-app.h"

struct _GsApp
{
	GObject parent_instance;

	gchar *id;
	gchar *name;
	gchar *summary;
	gchar *description;
	gchar *icon;
	gchar *version;
	gchar *update_version;
	gchar *license;
	gchar *source;
	GsAppState state;
	GsAppKind kind;
	GsAppScope scope;
	guint64 size_download;
	guint64 size_installed;
	gchar **keywords;
};

enum {
	PROP_0,
	PROP_ID,
	PROP_NAME,
	PROP_SUMMARY,
	PROP_DESCRIPTION,
	PROP_ICON,
	PROP_VERSION,
	PROP_UPDATE_VERSION,
	PROP_LICENSE,
	PROP_SOURCE,
	PROP_STATE,
	PROP_KIND,
	PROP_SCOPE,
	PROP_SIZE_DOWNLOAD,
	PROP_SIZE_INSTALLED,
	PROP_KEYWORDS,
	N_PROPS
};

static GParamSpec *props[N_PROPS];

G_DEFINE_TYPE (GsApp, gs_app, G_TYPE_OBJECT)

GType
gs_app_state_get_type (void)
{
	static gsize id = 0;

	if (g_once_init_enter (&id)) {
		static const GEnumValue values[] = {
			{ GS_APP_STATE_UNKNOWN,   "GS_APP_STATE_UNKNOWN",   "unknown" },
			{ GS_APP_STATE_AVAILABLE, "GS_APP_STATE_AVAILABLE", "available" },
			{ GS_APP_STATE_INSTALLED, "GS_APP_STATE_INSTALLED", "installed" },
			{ GS_APP_STATE_INSTALLING,"GS_APP_STATE_INSTALLING","installing" },
			{ GS_APP_STATE_REMOVING,  "GS_APP_STATE_REMOVING",  "removing" },
			{ GS_APP_STATE_UPDATABLE, "GS_APP_STATE_UPDATABLE", "updatable" },
			{ 0, NULL, NULL },
		};
		GType type = g_enum_register_static ("GsAppState", values);
		g_once_init_leave (&id, type);
	}

	return (GType) id;
}

GType
gs_app_kind_get_type (void)
{
	static gsize id = 0;

	if (g_once_init_enter (&id)) {
		static const GEnumValue values[] = {
			{ GS_APP_KIND_UNKNOWN, "GS_APP_KIND_UNKNOWN", "unknown" },
			{ GS_APP_KIND_DESKTOP, "GS_APP_KIND_DESKTOP", "desktop" },
			{ GS_APP_KIND_RUNTIME, "GS_APP_KIND_RUNTIME", "runtime" },
			{ GS_APP_KIND_ADDON,   "GS_APP_KIND_ADDON",   "addon" },
			{ 0, NULL, NULL },
		};
		GType type = g_enum_register_static ("GsAppKind", values);
		g_once_init_leave (&id, type);
	}

	return (GType) id;
}

GType
gs_app_scope_get_type (void)
{
	static gsize id = 0;

	if (g_once_init_enter (&id)) {
		static const GEnumValue values[] = {
			{ GS_APP_SCOPE_UNKNOWN, "GS_APP_SCOPE_UNKNOWN", "unknown" },
			{ GS_APP_SCOPE_USER,    "GS_APP_SCOPE_USER",    "user" },
			{ GS_APP_SCOPE_SYSTEM,  "GS_APP_SCOPE_SYSTEM",  "system" },
			{ 0, NULL, NULL },
		};
		GType type = g_enum_register_static ("GsAppScope", values);
		g_once_init_leave (&id, type);
	}

	return (GType) id;
}

static void
gs_app_get_property (GObject    *object,
                     guint       prop_id,
                     GValue     *value,
                     GParamSpec *pspec)
{
	GsApp *self = GS_APP (object);

	switch (prop_id) {
	case PROP_ID:
		g_value_set_string (value, self->id);
		break;
	case PROP_NAME:
		g_value_set_string (value, self->name);
		break;
	case PROP_SUMMARY:
		g_value_set_string (value, self->summary);
		break;
	case PROP_DESCRIPTION:
		g_value_set_string (value, self->description);
		break;
	case PROP_ICON:
		g_value_set_string (value, self->icon);
		break;
	case PROP_VERSION:
		g_value_set_string (value, self->version);
		break;
	case PROP_UPDATE_VERSION:
		g_value_set_string (value, self->update_version);
		break;
	case PROP_LICENSE:
		g_value_set_string (value, self->license);
		break;
	case PROP_SOURCE:
		g_value_set_string (value, self->source);
		break;
	case PROP_STATE:
		g_value_set_enum (value, self->state);
		break;
	case PROP_KIND:
		g_value_set_enum (value, self->kind);
		break;
	case PROP_SCOPE:
		g_value_set_enum (value, self->scope);
		break;
	case PROP_SIZE_DOWNLOAD:
		g_value_set_uint64 (value, self->size_download);
		break;
	case PROP_SIZE_INSTALLED:
		g_value_set_uint64 (value, self->size_installed);
		break;
	case PROP_KEYWORDS:
		g_value_set_boxed (value, self->keywords);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_app_set_property (GObject      *object,
                     guint         prop_id,
                     const GValue *value,
                     GParamSpec   *pspec)
{
	GsApp *self = GS_APP (object);

	switch (prop_id) {
	case PROP_ID:
		self->id = g_value_dup_string (value);
		break;
	case PROP_NAME:
		gs_app_set_name (self, g_value_get_string (value));
		break;
	case PROP_SUMMARY:
		gs_app_set_summary (self, g_value_get_string (value));
		break;
	case PROP_DESCRIPTION:
		gs_app_set_description (self, g_value_get_string (value));
		break;
	case PROP_ICON:
		gs_app_set_icon (self, g_value_get_string (value));
		break;
	case PROP_VERSION:
		gs_app_set_version (self, g_value_get_string (value));
		break;
	case PROP_UPDATE_VERSION:
		gs_app_set_update_version (self, g_value_get_string (value));
		break;
	case PROP_LICENSE:
		gs_app_set_license (self, g_value_get_string (value));
		break;
	case PROP_SOURCE:
		gs_app_set_source (self, g_value_get_string (value));
		break;
	case PROP_STATE:
		gs_app_set_state (self, g_value_get_enum (value));
		break;
	case PROP_KIND:
		gs_app_set_kind (self, g_value_get_enum (value));
		break;
	case PROP_SCOPE:
		gs_app_set_scope (self, g_value_get_enum (value));
		break;
	case PROP_SIZE_DOWNLOAD:
		gs_app_set_size_download (self, g_value_get_uint64 (value));
		break;
	case PROP_SIZE_INSTALLED:
		gs_app_set_size_installed (self, g_value_get_uint64 (value));
		break;
	case PROP_KEYWORDS:
		gs_app_set_keywords (self, g_value_get_boxed (value));
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_app_finalize (GObject *object)
{
	GsApp *self = GS_APP (object);

	g_free (self->id);
	g_free (self->name);
	g_free (self->summary);
	g_free (self->description);
	g_free (self->icon);
	g_free (self->version);
	g_free (self->update_version);
	g_free (self->license);
	g_free (self->source);
	g_strfreev (self->keywords);

	G_OBJECT_CLASS (gs_app_parent_class)->finalize (object);
}

static void
gs_app_class_init (GsAppClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->get_property = gs_app_get_property;
	object_class->set_property = gs_app_set_property;
	object_class->finalize = gs_app_finalize;

	props[PROP_ID] =
		g_param_spec_string ("id", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
	props[PROP_NAME] =
		g_param_spec_string ("name", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_SUMMARY] =
		g_param_spec_string ("summary", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_DESCRIPTION] =
		g_param_spec_string ("description", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_ICON] =
		g_param_spec_string ("icon", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_VERSION] =
		g_param_spec_string ("version", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_UPDATE_VERSION] =
		g_param_spec_string ("update-version", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_LICENSE] =
		g_param_spec_string ("license", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_SOURCE] =
		g_param_spec_string ("source", NULL, NULL, NULL,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_STATE] =
		g_param_spec_enum ("state", NULL, NULL, GS_TYPE_APP_STATE,
		                   GS_APP_STATE_UNKNOWN,
		                   G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_KIND] =
		g_param_spec_enum ("kind", NULL, NULL, GS_TYPE_APP_KIND,
		                   GS_APP_KIND_UNKNOWN,
		                   G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_SCOPE] =
		g_param_spec_enum ("scope", NULL, NULL, GS_TYPE_APP_SCOPE,
		                   GS_APP_SCOPE_UNKNOWN,
		                   G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_SIZE_DOWNLOAD] =
		g_param_spec_uint64 ("size-download", NULL, NULL, 0, G_MAXUINT64, 0,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_SIZE_INSTALLED] =
		g_param_spec_uint64 ("size-installed", NULL, NULL, 0, G_MAXUINT64, 0,
		                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	props[PROP_KEYWORDS] =
		g_param_spec_boxed ("keywords", NULL, NULL, G_TYPE_STRV,
		                    G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
gs_app_init (GsApp *self)
{
	self->id = NULL;
	self->state = GS_APP_STATE_UNKNOWN;
	self->kind = GS_APP_KIND_UNKNOWN;
	self->scope = GS_APP_SCOPE_UNKNOWN;
}

GsApp *
gs_app_new (const gchar *id)
{
	g_return_val_if_fail (id != NULL, NULL);

	return g_object_new (GS_TYPE_APP, "id", id, NULL);
}

const gchar *
gs_app_get_id (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->id;
}

const gchar *
gs_app_get_name (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->name;
}

void
gs_app_set_name (GsApp *self, const gchar *name)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->name, name) == 0)
		return;
	g_free (self->name);
	self->name = g_strdup (name);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_NAME]);
}

const gchar *
gs_app_get_summary (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->summary;
}

void
gs_app_set_summary (GsApp *self, const gchar *summary)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->summary, summary) == 0)
		return;
	g_free (self->summary);
	self->summary = g_strdup (summary);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SUMMARY]);
}

const gchar *
gs_app_get_description (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->description;
}

void
gs_app_set_description (GsApp *self, const gchar *description)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->description, description) == 0)
		return;
	g_free (self->description);
	self->description = g_strdup (description);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_DESCRIPTION]);
}

const gchar *
gs_app_get_icon (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->icon;
}

void
gs_app_set_icon (GsApp *self, const gchar *icon)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->icon, icon) == 0)
		return;
	g_free (self->icon);
	self->icon = g_strdup (icon);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ICON]);
}

const gchar *
gs_app_get_version (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->version;
}

void
gs_app_set_version (GsApp *self, const gchar *version)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->version, version) == 0)
		return;
	g_free (self->version);
	self->version = g_strdup (version);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_VERSION]);
}

const gchar *
gs_app_get_update_version (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->update_version;
}

void
gs_app_set_update_version (GsApp *self, const gchar *version)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->update_version, version) == 0)
		return;
	g_free (self->update_version);
	self->update_version = g_strdup (version);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_UPDATE_VERSION]);
}

const gchar *
gs_app_get_license (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->license;
}

void
gs_app_set_license (GsApp *self, const gchar *license)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->license, license) == 0)
		return;
	g_free (self->license);
	self->license = g_strdup (license);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_LICENSE]);
}

const gchar *
gs_app_get_source (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return self->source;
}

void
gs_app_set_source (GsApp *self, const gchar *source)
{
	g_return_if_fail (GS_IS_APP (self));
	if (g_strcmp0 (self->source, source) == 0)
		return;
	g_free (self->source);
	self->source = g_strdup (source);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SOURCE]);
}

GsAppState
gs_app_get_state (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), GS_APP_STATE_UNKNOWN);
	return self->state;
}

void
gs_app_set_state (GsApp *self, GsAppState state)
{
	g_return_if_fail (GS_IS_APP (self));
	if (self->state == state)
		return;
	self->state = state;
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_STATE]);
}

GsAppKind
gs_app_get_kind (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), GS_APP_KIND_UNKNOWN);
	return self->kind;
}

void
gs_app_set_kind (GsApp *self, GsAppKind kind)
{
	g_return_if_fail (GS_IS_APP (self));
	if (self->kind == kind)
		return;
	self->kind = kind;
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_KIND]);
}

GsAppScope
gs_app_get_scope (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), GS_APP_SCOPE_UNKNOWN);
	return self->scope;
}

void
gs_app_set_scope (GsApp *self, GsAppScope scope)
{
	g_return_if_fail (GS_IS_APP (self));
	if (self->scope == scope)
		return;
	self->scope = scope;
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SCOPE]);
}

guint64
gs_app_get_size_download (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), 0);
	return self->size_download;
}

void
gs_app_set_size_download (GsApp *self, guint64 size)
{
	g_return_if_fail (GS_IS_APP (self));
	if (self->size_download == size)
		return;
	self->size_download = size;
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SIZE_DOWNLOAD]);
}

guint64
gs_app_get_size_installed (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), 0);
	return self->size_installed;
}

void
gs_app_set_size_installed (GsApp *self, guint64 size)
{
	g_return_if_fail (GS_IS_APP (self));
	if (self->size_installed == size)
		return;
	self->size_installed = size;
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SIZE_INSTALLED]);
}

const gchar * const *
gs_app_get_keywords (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);
	return (const gchar * const *) self->keywords;
}

void
gs_app_set_keywords (GsApp *self, const gchar * const *keywords)
{
	g_return_if_fail (GS_IS_APP (self));
	g_strfreev (self->keywords);
	self->keywords = g_strdupv ((gchar **) keywords);
	g_object_notify_by_pspec (G_OBJECT (self), props[PROP_KEYWORDS]);
}

gchar *
gs_app_get_unique_id (GsApp *self)
{
	g_return_val_if_fail (GS_IS_APP (self), NULL);

	if (self->source == NULL)
		return g_strdup (self->id);

	return g_strdup_printf ("%s:%s", self->source, self->id);
}

gint
gs_app_compare_by_name (gconstpointer a, gconstpointer b)
{
	GsApp *app_a = GS_APP (*(gpointer *) a);
	GsApp *app_b = GS_APP (*(gpointer *) b);
	const gchar *name_a = gs_app_get_name (app_a);
	const gchar *name_b = gs_app_get_name (app_b);

	if (name_a == NULL)
		name_a = "";
	if (name_b == NULL)
		name_b = "";

	return g_utf8_collate (name_a, name_b);
}
