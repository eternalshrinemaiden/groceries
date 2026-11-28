/* gs-application.h
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <adwaita.h>

#include "gs-plugin-loader.h"

G_BEGIN_DECLS

typedef struct _GsAppstream GsAppstream;

#define GS_TYPE_APPLICATION (gs_application_get_type ())
G_DECLARE_FINAL_TYPE (GsApplication, gs_application, GS, APPLICATION, AdwApplication)

GsApplication *gs_application_new (void);

GsPluginLoader *gs_application_get_plugin_loader (GsApplication *self);
GsAppstream *gs_application_get_appstream (GsApplication *self);

G_END_DECLS
