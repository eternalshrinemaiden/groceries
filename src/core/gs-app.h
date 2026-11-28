/* gs-app.h
 *
 * The core application model. A GsApp represents a single installable
 * entity (a repository package or a Flatpak ref), possibly aggregating
 * information from several backends.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>

G_BEGIN_DECLS

#define GS_TYPE_APP (gs_app_get_type ())
G_DECLARE_FINAL_TYPE (GsApp, gs_app, GS, APP, GObject)

typedef enum {
	GS_APP_STATE_UNKNOWN,
	GS_APP_STATE_AVAILABLE,
	GS_APP_STATE_INSTALLED,
	GS_APP_STATE_INSTALLING,
	GS_APP_STATE_REMOVING,
	GS_APP_STATE_UPDATABLE,
} GsAppState;

typedef enum {
	GS_APP_KIND_UNKNOWN,
	GS_APP_KIND_DESKTOP,
	GS_APP_KIND_RUNTIME,
	GS_APP_KIND_ADDON,
} GsAppKind;

typedef enum {
	GS_APP_SCOPE_UNKNOWN,
	GS_APP_SCOPE_USER,
	GS_APP_SCOPE_SYSTEM,
} GsAppScope;

#define GS_TYPE_APP_STATE (gs_app_state_get_type ())
GType gs_app_state_get_type (void);

#define GS_TYPE_APP_KIND (gs_app_kind_get_type ())
GType gs_app_kind_get_type (void);

#define GS_TYPE_APP_SCOPE (gs_app_scope_get_type ())
GType gs_app_scope_get_type (void);

GsApp *gs_app_new (const gchar *id);

const gchar *gs_app_get_id (GsApp *self);

const gchar *gs_app_get_name (GsApp *self);
void gs_app_set_name (GsApp *self, const gchar *name);

const gchar *gs_app_get_summary (GsApp *self);
void gs_app_set_summary (GsApp *self, const gchar *summary);

const gchar *gs_app_get_description (GsApp *self);
void gs_app_set_description (GsApp *self, const gchar *description);

const gchar *gs_app_get_icon (GsApp *self);
void gs_app_set_icon (GsApp *self, const gchar *icon);

const gchar *gs_app_get_version (GsApp *self);
void gs_app_set_version (GsApp *self, const gchar *version);

const gchar *gs_app_get_update_version (GsApp *self);
void gs_app_set_update_version (GsApp *self, const gchar *version);

const gchar *gs_app_get_license (GsApp *self);
void gs_app_set_license (GsApp *self, const gchar *license);

const gchar *gs_app_get_source (GsApp *self);
void gs_app_set_source (GsApp *self, const gchar *source);

GsAppState gs_app_get_state (GsApp *self);
void gs_app_set_state (GsApp *self, GsAppState state);

GsAppKind gs_app_get_kind (GsApp *self);
void gs_app_set_kind (GsApp *self, GsAppKind kind);

GsAppScope gs_app_get_scope (GsApp *self);
void gs_app_set_scope (GsApp *self, GsAppScope scope);

guint64 gs_app_get_size_download (GsApp *self);
void gs_app_set_size_download (GsApp *self, guint64 size);

guint64 gs_app_get_size_installed (GsApp *self);
void gs_app_set_size_installed (GsApp *self, guint64 size);

const gchar * const *gs_app_get_keywords (GsApp *self);
void gs_app_set_keywords (GsApp *self, const gchar * const *keywords);

/* "source:id" when a source is set, otherwise just the id. */
gchar *gs_app_get_unique_id (GsApp *self);

/* qsort/GCompareFunc-compatible comparison by display name. */
gint gs_app_compare_by_name (gconstpointer a, gconstpointer b);

G_END_DECLS
