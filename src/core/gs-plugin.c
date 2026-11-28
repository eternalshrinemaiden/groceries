/* gs-plugin.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-plugin.h"

G_DEFINE_INTERFACE (GsPlugin, gs_plugin, G_TYPE_OBJECT)

GQuark
gs_plugin_error_quark (void)
{
	return g_quark_from_static_string ("gs-plugin-error-quark");
}

static void
gs_plugin_default_init (GsPluginInterface *iface)
{
	(void) iface;
}

gboolean
gs_plugin_setup (GsPlugin *self, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), FALSE);

	if (iface->setup != NULL)
		return iface->setup (self, cancellable, error);

	return TRUE;
}

GsAppList *
gs_plugin_list_installed (GsPlugin *self, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), NULL);

	if (iface->list_installed != NULL)
		return iface->list_installed (self, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "list_installed is not supported");
	return NULL;
}

GsAppList *
gs_plugin_list_updates (GsPlugin *self, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), NULL);

	if (iface->list_updates != NULL)
		return iface->list_updates (self, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "list_updates is not supported");
	return NULL;
}

GsAppList *
gs_plugin_search (GsPlugin *self, const gchar *term, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), NULL);
	g_return_val_if_fail (term != NULL, NULL);

	if (iface->search != NULL)
		return iface->search (self, term, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "search is not supported");
	return NULL;
}

gboolean
gs_plugin_get_details (GsPlugin *self, GsApp *app, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	if (iface->get_details != NULL)
		return iface->get_details (self, app, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "get_details is not supported");
	return FALSE;
}

gboolean
gs_plugin_install (GsPlugin *self, GsApp *app, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	if (iface->install != NULL)
		return iface->install (self, app, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "install is not supported");
	return FALSE;
}

gboolean
gs_plugin_remove (GsPlugin *self, GsApp *app, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	if (iface->remove != NULL)
		return iface->remove (self, app, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "remove is not supported");
	return FALSE;
}

gboolean
gs_plugin_update (GsPlugin *self, GsApp *app, GCancellable *cancellable, GError **error)
{
	GsPluginInterface *iface = GS_PLUGIN_GET_IFACE (self);

	g_return_val_if_fail (GS_IS_PLUGIN (self), FALSE);
	g_return_val_if_fail (GS_IS_APP (app), FALSE);

	if (iface->update != NULL)
		return iface->update (self, app, cancellable, error);

	g_set_error_literal (error, GS_PLUGIN_ERROR, GS_PLUGIN_ERROR_NOT_SUPPORTED,
	                     "update is not supported");
	return FALSE;
}
