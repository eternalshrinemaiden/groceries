/* gs-window.c
 *
 * Main window, modelled after GNOME Software (gs-shell.ui): an
 * AdwHeaderBar with an AdwViewSwitcher, a GtkSearchBar, an AdwViewStack
 * for Overview / Installed / Updates / Search, and an AdwViewSwitcherBar
 * for narrow windows. The details view is an AdwNavigationView page.
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib/gi18n.h>

#include "config.h"
#include "gs-application.h"
#include "gs-app-list.h"
#include "gs-app-tile.h"
#include "gs-plugin-loader.h"
#include "gs-window.h"

#ifdef HAVE_APPSTREAM
#include "gs-appstream.h"
#endif

typedef enum {
	ACTION_INSTALL,
	ACTION_REMOVE,
	ACTION_UPDATE,
} ActionKind;

struct _GsWindow
{
	AdwApplicationWindow parent_instance;

	GsApplication *application;
	GsPluginLoader *loader;
	GsAppstream *appstream;

	gboolean appstream_loaded;
	gboolean overview_populated;

	/* shell */
	GtkWidget *toast_overlay;
	GtkWidget *nav_view;
	GtkWidget *header;
	GtkWidget *search_bar;
	GtkWidget *search_entry;
	GtkWidget *search_button;
	GtkWidget *switcher_bar;
	GtkWidget *stack_main;

	/* overview */
	GtkWidget *explore_carousel;
	GtkWidget *explore_carousel_overlay;
	GtkWidget *explore_categories;
	GtkWidget *explore_curated;
	GtkWidget *explore_recent;
	GtkWidget *explore_all;

	/* installed */
	GtkWidget *installed_stack;
	GtkWidget *installed_apps_group;
	GtkWidget *installed_apps_list;
	GtkWidget *installed_system_group;
	GtkWidget *installed_system_list;

	/* updates */
	GtkWidget *updates_stack;
	GtkWidget *updates_apps_group;
	GtkWidget *updates_apps_list;
	GtkWidget *updates_system_group;
	GtkWidget *updates_system_list;

	/* search */
	GtkWidget *search_list;
	GtkWidget *search_status;
	GtkWidget *search_stack;

	GsAppList *search_results;
	gchar *search_text;

	/* details */
	GsApp *details_app;
	GtkWidget *details_action;
	GtkWidget *details_spinner;
};

G_DEFINE_TYPE (GsWindow, gs_window, ADW_TYPE_APPLICATION_WINDOW)

enum {
	PROP_0,
	PROP_APP,
	N_PROPS
};

static GParamSpec *props[N_PROPS];

/* ---- widget helpers ------------------------------------------------------ */

static GtkWidget *
wrap_scrolled (GtkWidget *child)
{
	GtkWidget *scrolled = gtk_scrolled_window_new ();

	gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
	                                GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
	gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), child);

	return scrolled;
}

static GtkWidget *
make_heading (const gchar *text)
{
	GtkWidget *label = gtk_label_new (text);

	gtk_label_set_xalign (GTK_LABEL (label), 0.0);
	gtk_widget_set_margin_top (label, 21);
	gtk_widget_set_margin_bottom (label, 6);
	gtk_widget_add_css_class (label, "heading");

	return label;
}

static GtkWidget *
make_status_page (const gchar *icon_name, const gchar *title, const gchar *description)
{
	GtkWidget *page = adw_status_page_new ();

	adw_status_page_set_icon_name (ADW_STATUS_PAGE (page), icon_name);
	adw_status_page_set_title (ADW_STATUS_PAGE (page), title);
	adw_status_page_set_description (ADW_STATUS_PAGE (page), description);

	return page;
}

static void
show_toast (GsWindow *self, const gchar *message)
{
	adw_toast_overlay_add_toast (ADW_TOAST_OVERLAY (self->toast_overlay),
	                             adw_toast_new (message));
}

static void
clear_list_box (GtkWidget *list_box)
{
	GtkWidget *child;

	g_return_if_fail (GTK_IS_WIDGET (list_box));
	child = gtk_widget_get_first_child (list_box);
	while (child != NULL) {
		GtkWidget *next = gtk_widget_get_next_sibling (child);
		gtk_list_box_remove (GTK_LIST_BOX (list_box), child);
		child = next;
	}
}

static GtkWidget *
make_flow_box (void)
{
	GtkWidget *flow = gtk_flow_box_new ();

	gtk_flow_box_set_selection_mode (GTK_FLOW_BOX (flow), GTK_SELECTION_NONE);
	gtk_flow_box_set_homogeneous (GTK_FLOW_BOX (flow), TRUE);
	gtk_flow_box_set_min_children_per_line (GTK_FLOW_BOX (flow), 1);
	gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (flow), 8);
	gtk_flow_box_set_column_spacing (GTK_FLOW_BOX (flow), 14);
	gtk_flow_box_set_row_spacing (GTK_FLOW_BOX (flow), 14);

	return flow;
}

/* ---- details ------------------------------------------------------------- */

static const gchar *
action_label_for (GsApp *app)
{
	switch (gs_app_get_state (app)) {
	case GS_APP_STATE_INSTALLED:
		return _("Remove");
	case GS_APP_STATE_UPDATABLE:
		return _("Update");
	default:
		return _("Install");
	}
}

static ActionKind
action_kind_for (GsApp *app)
{
	switch (gs_app_get_state (app)) {
	case GS_APP_STATE_INSTALLED:
		return ACTION_REMOVE;
	case GS_APP_STATE_UPDATABLE:
		return ACTION_UPDATE;
	default:
		return ACTION_INSTALL;
	}
}

static void
on_details_action_destroyed (GtkWidget *button, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);

	if (self->details_action == button)
		self->details_action = NULL;
	if (self->details_spinner == button)
		self->details_spinner = NULL;
}

static void
on_action_done (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	g_autoptr (GError) error = NULL;
	ActionKind kind = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (self->details_action),
	                                                      "action"));
	gboolean ok = FALSE;

	switch (kind) {
	case ACTION_REMOVE:
		ok = gs_plugin_loader_remove_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (self->details_app, GS_APP_STATE_AVAILABLE);
		break;
	case ACTION_UPDATE:
		ok = gs_plugin_loader_update_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (self->details_app, GS_APP_STATE_INSTALLED);
		break;
	case ACTION_INSTALL:
	default:
		ok = gs_plugin_loader_install_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (self->details_app, GS_APP_STATE_INSTALLED);
		break;
	}

	if (self->details_spinner != NULL) {
		gtk_spinner_stop (GTK_SPINNER (self->details_spinner));
		gtk_widget_set_visible (self->details_spinner, FALSE);
	}
	if (self->details_action != NULL) {
		gtk_widget_set_sensitive (self->details_action, TRUE);
		gtk_button_set_label (GTK_BUTTON (self->details_action),
		                      action_label_for (self->details_app));
	}

	if (ok)
		show_toast (self, _("Done"));
	else
		show_toast (self, error != NULL ? error->message : _("Operation failed"));
}

static void
on_action_clicked (GtkButton *button, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	ActionKind kind;

	if (self->details_app == NULL)
		return;

	kind = action_kind_for (self->details_app);
	g_object_set_data (G_OBJECT (button), "action", GINT_TO_POINTER (kind));
	gtk_widget_set_sensitive (GTK_WIDGET (button), FALSE);

	if (self->details_spinner != NULL) {
		gtk_widget_set_visible (self->details_spinner, TRUE);
		gtk_spinner_start (GTK_SPINNER (self->details_spinner));
	}

	switch (kind) {
	case ACTION_REMOVE:
		gs_plugin_loader_remove_async (self->loader, self->details_app, NULL,
		                               on_action_done, self);
		break;
	case ACTION_UPDATE:
		gs_plugin_loader_update_async (self->loader, self->details_app, NULL,
		                               on_action_done, self);
		break;
	case ACTION_INSTALL:
	default:
		gs_plugin_loader_install_async (self->loader, self->details_app, NULL,
		                                on_action_done, self);
		break;
	}
}

/* AppStream descriptions are HTML-ish; AdwActionRow subtitles are parsed as
 * Pango markup, so strip tags and escape the remainder. */
static gchar *
plain_text_from_html (const gchar *text)
{
	GString *out;
	gboolean in_tag = FALSE;
	const gchar *p;

	if (text == NULL)
		return NULL;

	out = g_string_new (NULL);
	for (p = text; *p != '\0'; p++) {
		if (*p == '<') {
			in_tag = TRUE;
			continue;
		}
		if (*p == '>') {
			in_tag = FALSE;
			continue;
		}
		if (!in_tag)
			g_string_append_c (out, (*p == '\n' || *p == '\t') ? ' ' : *p);
	}

	return g_string_free (out, FALSE);
}

static AdwActionRow *
details_row_new (const gchar *title, const gchar *subtitle)
{
	AdwActionRow *row = ADW_ACTION_ROW (adw_action_row_new ());

	adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title != NULL ? title : "");
	if (subtitle != NULL)
		adw_action_row_set_subtitle (row, subtitle);

	return row;
}

static GtkWidget *
make_details_page (GsWindow *self, GsApp *app)
{
	GtkWidget *status;
	GtkWidget *clamp;
	GtkWidget *content;
	GtkWidget *group;
	GtkWidget *toolbar;
	GtkWidget *header;
	GtkWidget *page;
	const gchar *icon_name = gs_app_get_icon (app);
	const gchar *summary = gs_app_get_summary (app);
	const gchar *description = gs_app_get_description (app);
	g_autofree gchar *size = NULL;

	if (icon_name == NULL)
		icon_name = gs_app_get_id (app);

	status = adw_status_page_new ();
	adw_status_page_set_icon_name (ADW_STATUS_PAGE (status), icon_name);
	adw_status_page_set_title (ADW_STATUS_PAGE (status), gs_app_get_name (app));
	if (summary != NULL)
		adw_status_page_set_description (ADW_STATUS_PAGE (status), summary);
	gtk_widget_add_css_class (status, "compact");

	content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 18);
	gtk_widget_set_margin_top (content, 12);
	gtk_widget_set_margin_bottom (content, 24);

	self->details_action = gtk_button_new_with_label (action_label_for (app));
	gtk_widget_add_css_class (self->details_action, "suggested-action");
	gtk_widget_add_css_class (self->details_action, "pill");
	gtk_widget_set_halign (self->details_action, GTK_ALIGN_CENTER);
	g_signal_connect (self->details_action, "clicked",
	                  G_CALLBACK (on_action_clicked), self);
	g_signal_connect (self->details_action, "destroy",
	                  G_CALLBACK (on_details_action_destroyed), self);

	self->details_spinner = gtk_spinner_new ();
	gtk_widget_set_visible (self->details_spinner, FALSE);
	gtk_widget_set_halign (self->details_spinner, GTK_ALIGN_CENTER);
	g_signal_connect (self->details_spinner, "destroy",
	                  G_CALLBACK (on_details_action_destroyed), self);

	gtk_box_append (GTK_BOX (content), self->details_action);
	gtk_box_append (GTK_BOX (content), self->details_spinner);

	if (description != NULL) {
		g_autofree gchar *stripped = plain_text_from_html (description);
		g_autofree gchar *escaped = g_markup_escape_text (stripped, -1);

		group = adw_preferences_group_new ();
		adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (group), _("Description"));
		adw_preferences_group_add (ADW_PREFERENCES_GROUP (group),
		                           GTK_WIDGET (details_row_new (NULL, escaped)));
		gtk_box_append (GTK_BOX (content), group);
	}

	group = adw_preferences_group_new ();
	adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (group), _("Details"));
	if (gs_app_get_version (app) != NULL)
		adw_preferences_group_add (ADW_PREFERENCES_GROUP (group),
		                           GTK_WIDGET (details_row_new (_("Version"),
		                                                        gs_app_get_version (app))));
	if (gs_app_get_size_installed (app) > 0) {
		size = g_format_size (gs_app_get_size_installed (app));
		adw_preferences_group_add (ADW_PREFERENCES_GROUP (group),
		                           GTK_WIDGET (details_row_new (_("Size"), size)));
	}
	if (gs_app_get_license (app) != NULL)
		adw_preferences_group_add (ADW_PREFERENCES_GROUP (group),
		                           GTK_WIDGET (details_row_new (_("License"),
		                                                        gs_app_get_license (app))));
	if (gs_app_get_source (app) != NULL)
		adw_preferences_group_add (ADW_PREFERENCES_GROUP (group),
		                           GTK_WIDGET (details_row_new (_("Source"),
		                                                        gs_app_get_source (app))));
	gtk_box_append (GTK_BOX (content), group);

	clamp = adw_clamp_new ();
	adw_clamp_set_child (ADW_CLAMP (clamp), content);
	adw_status_page_set_child (ADW_STATUS_PAGE (status), clamp);

	header = adw_header_bar_new ();
	{
		GtkWidget *title = adw_window_title_new (gs_app_get_name (app), NULL);
		adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), title);
	}
	toolbar = adw_toolbar_view_new ();
	adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
	adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), status);

	page = GTK_WIDGET (adw_navigation_page_new (toolbar, gs_app_get_name (app)));

	return page;
}

static void
open_details (GsWindow *self, GsApp *app)
{
	GtkWidget *page;

	g_return_if_fail (GS_IS_APP (app));

	g_set_object (&self->details_app, app);

#ifdef HAVE_APPSTREAM
	if (self->appstream_loaded && self->appstream != NULL)
		gs_appstream_refine_app (self->appstream, app);
#endif

	page = make_details_page (self, app);
	adw_navigation_view_push (ADW_NAVIGATION_VIEW (self->nav_view),
	                          ADW_NAVIGATION_PAGE (page));
}

static void
on_row_activated (GtkListBox *box, GtkListBoxRow *row, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	GsApp *app;

	(void) box;

	if (row == NULL)
		return;

	app = g_object_get_data (G_OBJECT (row), "gs-app");
	if (app != NULL)
		open_details (self, app);
}

static void
on_flow_child_activated (GtkFlowBox *flow, GtkFlowBoxChild *child, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	GtkWidget *inner;
	GsApp *app;

	(void) flow;

	if (child == NULL)
		return;

	inner = gtk_flow_box_child_get_child (child);
	if (inner == NULL)
		return;

	app = g_object_get_data (G_OBJECT (inner), "gs-app");
	if (app != NULL)
		open_details (self, app);
}

static void
on_feature_clicked (GtkButton *button, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	GsApp *app = g_object_get_data (G_OBJECT (button), "gs-app");

	if (app != NULL)
		open_details (self, app);
}

static void
on_carousel_scroll (GtkButton *button, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	gint delta = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "delta"));
	guint n = adw_carousel_get_n_pages (ADW_CAROUSEL (self->explore_carousel));
	gint cur, next;

	if (n == 0)
		return;

	cur = (gint) (adw_carousel_get_position (ADW_CAROUSEL (self->explore_carousel)) + 0.5);
	next = cur + delta;
	if (next < 0)
		next = 0;
	if (next >= (gint) n)
		next = (gint) n - 1;

	adw_carousel_scroll_to (ADW_CAROUSEL (self->explore_carousel),
	                        adw_carousel_get_nth_page (ADW_CAROUSEL (self->explore_carousel),
	                                                   (guint) next),
	                        TRUE);
}

static GtkWidget *
make_carousel_nav_button (GsWindow *self, const gchar *icon_name, gint delta)
{
	GtkWidget *button = gtk_button_new_from_icon_name (icon_name);

	gtk_widget_add_css_class (button, "circular");
	gtk_widget_add_css_class (button, "flat");
	gtk_widget_add_css_class (button, "image-button");
	gtk_widget_set_valign (button, GTK_ALIGN_CENTER);
	gtk_widget_set_margin_top (button, 9);
	gtk_widget_set_margin_bottom (button, 9);
	g_object_set_data (G_OBJECT (button), "delta", GINT_TO_POINTER (delta));
	g_signal_connect (button, "clicked", G_CALLBACK (on_carousel_scroll), self);

	return button;
}

/* ---- row action buttons -------------------------------------------------- */

static void
on_row_action_done (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GtkButton *button = GTK_BUTTON (user_data);
	GsWindow *self = g_object_get_data (G_OBJECT (button), "window");
	GsApp *app = g_object_get_data (G_OBJECT (button), "gs-app");
	ActionKind kind = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "action"));
	g_autoptr (GError) error = NULL;
	gboolean ok = FALSE;

	switch (kind) {
	case ACTION_REMOVE:
		ok = gs_plugin_loader_remove_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (app, GS_APP_STATE_AVAILABLE);
		break;
	case ACTION_UPDATE:
		ok = gs_plugin_loader_update_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (app, GS_APP_STATE_INSTALLED);
		break;
	case ACTION_INSTALL:
	default:
		ok = gs_plugin_loader_install_finish (GS_PLUGIN_LOADER (source), result, &error);
		if (ok)
			gs_app_set_state (app, GS_APP_STATE_INSTALLED);
		break;
	}

	gtk_widget_set_sensitive (GTK_WIDGET (button), TRUE);
	gtk_button_set_label (button, action_label_for (app));

	if (self != NULL) {
		if (ok)
			show_toast (self, _("Done"));
		else
			show_toast (self, error != NULL ? error->message : _("Operation failed"));
	}
}

static void
on_row_action_clicked (GtkButton *button, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	GsApp *app = g_object_get_data (G_OBJECT (button), "gs-app");
	ActionKind kind;

	if (app == NULL)
		return;

	kind = action_kind_for (app);
	g_object_set_data (G_OBJECT (button), "action", GINT_TO_POINTER (kind));
	gtk_widget_set_sensitive (GTK_WIDGET (button), FALSE);

	switch (kind) {
	case ACTION_REMOVE:
		gs_plugin_loader_remove_async (self->loader, app, NULL, on_row_action_done, button);
		break;
	case ACTION_UPDATE:
		gs_plugin_loader_update_async (self->loader, app, NULL, on_row_action_done, button);
		break;
	case ACTION_INSTALL:
	default:
		gs_plugin_loader_install_async (self->loader, app, NULL, on_row_action_done, button);
		break;
	}
}

/* ---- lists --------------------------------------------------------------- */

static void
add_app_row (GsWindow *self, GtkWidget *list_box, GsApp *app)
{
	GtkWidget *row = gs_app_row_new (app);
	GtkWidget *button = gs_app_row_get_action_button (row);

	if (button != NULL) {
		gtk_button_set_label (GTK_BUTTON (button), action_label_for (app));
		g_object_set_data (G_OBJECT (button), "window", self);
		g_signal_connect (button, "clicked",
		                  G_CALLBACK (on_row_action_clicked), self);
	}

	gtk_list_box_append (GTK_LIST_BOX (list_box), row);
}

static void
populate_list_box (GsWindow *self, GtkWidget *list_box, GsAppList *apps)
{
	guint i;

	if (!GTK_IS_WIDGET (list_box))
		return;

	clear_list_box (list_box);

	for (i = 0; i < gs_app_list_length (apps); i++) {
		GsApp *app = gs_app_list_get (apps, i);

#ifdef HAVE_APPSTREAM
		if (self->appstream_loaded && self->appstream != NULL)
			gs_appstream_refine_app (self->appstream, app);
#endif

		add_app_row (self, list_box, app);
	}
}

/* ---- async callbacks ----------------------------------------------------- */

static void
on_installed_ready (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	g_autoptr (GError) error = NULL;
	g_autoptr (GsAppList) list = NULL;
	guint i;

	list = gs_plugin_loader_list_installed_finish (GS_PLUGIN_LOADER (source),
	                                               result, &error);
	if (list == NULL) {
		g_warning ("list installed failed: %s", error->message);
		return;
	}

	gs_app_list_sort_by_name (list);
	clear_list_box (self->installed_apps_list);
	clear_list_box (self->installed_system_list);

	for (i = 0; i < gs_app_list_length (list); i++) {
		GsApp *app = gs_app_list_get (list, i);

#ifdef HAVE_APPSTREAM
		if (self->appstream_loaded && self->appstream != NULL)
			gs_appstream_refine_app (self->appstream, app);
#endif

		if (gs_app_get_kind (app) == GS_APP_KIND_DESKTOP)
			add_app_row (self, self->installed_apps_list, app);
		else
			add_app_row (self, self->installed_system_list, app);
	}

	gtk_widget_set_visible (self->installed_apps_group,
	                        gtk_widget_get_first_child (self->installed_apps_list) != NULL);
	gtk_widget_set_visible (self->installed_system_group,
	                        gtk_widget_get_first_child (self->installed_system_list) != NULL);
	gtk_stack_set_visible_child_name (GTK_STACK (self->installed_stack), "view");
}

static void
on_updates_ready (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	g_autoptr (GError) error = NULL;
	g_autoptr (GsAppList) list = NULL;
	guint i;

	list = gs_plugin_loader_list_updates_finish (GS_PLUGIN_LOADER (source),
	                                             result, &error);
	if (list == NULL) {
		g_warning ("list updates failed: %s", error->message);
		return;
	}

	clear_list_box (self->updates_apps_list);
	clear_list_box (self->updates_system_list);

	for (i = 0; i < gs_app_list_length (list); i++) {
		GsApp *app = gs_app_list_get (list, i);

#ifdef HAVE_APPSTREAM
		if (self->appstream_loaded && self->appstream != NULL)
			gs_appstream_refine_app (self->appstream, app);
#endif

		if (gs_app_get_kind (app) == GS_APP_KIND_DESKTOP)
			add_app_row (self, self->updates_apps_list, app);
		else
			add_app_row (self, self->updates_system_list, app);
	}

	gtk_widget_set_visible (self->updates_apps_group,
	                        gtk_widget_get_first_child (self->updates_apps_list) != NULL);
	gtk_widget_set_visible (self->updates_system_group,
	                        gtk_widget_get_first_child (self->updates_system_list) != NULL);
	gtk_stack_set_visible_child_name (GTK_STACK (self->updates_stack),
	                                  gs_app_list_length (list) > 0 ? "view" : "empty");
}

static void
populate_overview (GsWindow *self)
{
#ifdef HAVE_APPSTREAM
	g_autoptr (GsAppList) apps = NULL;
	guint i;

	if (self->appstream == NULL || self->overview_populated)
		return;

	apps = gs_appstream_get_components (self->appstream, 60);

	for (i = 0; i < gs_app_list_length (apps); i++) {
		GsApp *app = gs_app_list_get (apps, i);
		GtkWidget *feature;

		if (i < 6) {
			feature = gs_feature_tile_new (app);
			g_signal_connect (feature, "clicked",
			                  G_CALLBACK (on_feature_clicked), self);
			adw_carousel_append (ADW_CAROUSEL (self->explore_carousel), feature);
		}
		if (i < 12)
			gtk_flow_box_append (GTK_FLOW_BOX (self->explore_curated),
			                     gs_app_tile_new (app));
		if (i >= 12 && i < 24)
			gtk_flow_box_append (GTK_FLOW_BOX (self->explore_recent),
			                     gs_app_tile_new (app));
		gtk_flow_box_append (GTK_FLOW_BOX (self->explore_all),
		                     gs_app_tile_new (app));
	}

	self->overview_populated = TRUE;
#else
	(void) self;
#endif
}

static void
appstream_load_thread (GTask        *task,
                       gpointer      source_object,
                       gpointer      task_data,
                       GCancellable *cancellable)
{
	GsAppstream *appstream = task_data;

	(void) source_object;
#ifdef HAVE_APPSTREAM
	{
		g_autoptr (GError) error = NULL;

		if (!gs_appstream_load (appstream, cancellable, &error)) {
			g_task_return_error (task, g_steal_pointer (&error));
			return;
		}
	}
#else
	(void) appstream;
	(void) cancellable;
#endif
	g_task_return_boolean (task, TRUE);
}

static void
on_appstream_loaded (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	g_autoptr (GError) error = NULL;

	(void) source;

	if (!g_task_propagate_boolean (G_TASK (result), &error)) {
		g_warning ("appstream load failed: %s", error->message);
		return;
	}

	self->appstream_loaded = TRUE;

	populate_overview (self);

	gs_plugin_loader_list_installed_async (self->loader, NULL,
	                                       on_installed_ready, self);
	gs_plugin_loader_list_updates_async (self->loader, NULL,
	                                     on_updates_ready, self);
}

static void
start_loads (GsWindow *self)
{
#ifdef HAVE_APPSTREAM
	if (self->appstream != NULL) {
		g_autoptr (GTask) task = g_task_new (self, NULL, on_appstream_loaded, self);
		g_task_set_task_data (task, self->appstream, NULL);
		g_task_run_in_thread (task, appstream_load_thread);
	}
#endif

	gs_plugin_loader_list_installed_async (self->loader, NULL,
	                                       on_installed_ready, self);
	gs_plugin_loader_list_updates_async (self->loader, NULL,
	                                     on_updates_ready, self);
}

/* ---- search -------------------------------------------------------------- */

static void
render_search (GsWindow *self)
{
	gboolean has_results = gs_app_list_length (self->search_results) > 0;

	populate_list_box (self, self->search_list, self->search_results);
	gtk_stack_set_visible_child_name (GTK_STACK (self->search_stack),
	                                  has_results ? "results" : "empty");
	adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main), "search");
}

static void
on_loader_search_ready (GObject *source, GAsyncResult *result, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	g_autoptr (GError) error = NULL;
	g_autoptr (GsAppList) list = NULL;

	list = gs_plugin_loader_search_finish (GS_PLUGIN_LOADER (source), result, &error);
	if (list == NULL) {
		g_warning ("search failed: %s", error->message);
		return;
	}

	gs_app_list_add_list (self->search_results, list);
	gs_app_list_sort_by_name (self->search_results);
	render_search (self);
}

static void
do_search (GsWindow *self, const gchar *text)
{
	g_autoptr (GsAppList) appstream_results = NULL;

	if (text == NULL || text[0] == '\0') {
		adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main),
		                                       "overview");
		return;
	}

	g_free (self->search_text);
	self->search_text = g_strdup (text);

	g_clear_object (&self->search_results);
	self->search_results = gs_app_list_new ();

#ifdef HAVE_APPSTREAM
	if (self->appstream_loaded && self->appstream != NULL)
		appstream_results = gs_appstream_search (self->appstream, text);
#endif

	if (appstream_results != NULL)
		gs_app_list_add_list (self->search_results, appstream_results);

	gs_app_list_sort_by_name (self->search_results);
	render_search (self);

	gs_plugin_loader_search_async (self->loader, text, NULL,
	                               on_loader_search_ready, self);
}

static void
on_search_changed (GtkSearchEntry *entry, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	const gchar *text = gtk_editable_get_text (GTK_EDITABLE (entry));

	do_search (self, text);
}

static void
on_search_mode_changed (GtkSearchBar *bar, GParamSpec *pspec, gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);

	(void) pspec;

	if (!gtk_search_bar_get_search_mode (bar))
		adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main),
		                                       "overview");
}

/* ---- page builders ------------------------------------------------------- */

static GtkWidget *
make_category_page (GsWindow *self, const gchar *label, const gchar *category)
{
	GtkWidget *header;
	GtkWidget *toolbar;
	GtkWidget *page;
	GtkWidget *flow;
	GtkWidget *box;
	AdwClamp *clamp;

	flow = make_flow_box ();
	gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (flow), 8);
	g_signal_connect (flow, "child-activated", G_CALLBACK (on_flow_child_activated), self);

#ifdef HAVE_APPSTREAM
	if (self->appstream != NULL) {
		g_autoptr (GsAppList) apps =
			gs_appstream_get_components_by_category (self->appstream, category, 200);
		guint i;

		for (i = 0; i < gs_app_list_length (apps); i++)
			gtk_flow_box_append (GTK_FLOW_BOX (flow),
			                     gs_app_tile_new (gs_app_list_get (apps, i)));
	}
#endif

	box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
	gtk_widget_set_margin_top (box, 24);
	gtk_widget_set_margin_bottom (box, 36);
	gtk_widget_set_margin_start (box, 12);
	gtk_widget_set_margin_end (box, 12);
	gtk_box_append (GTK_BOX (box), flow);

	clamp = ADW_CLAMP (adw_clamp_new ());
	adw_clamp_set_maximum_size (clamp, 1000);
	adw_clamp_set_tightening_threshold (clamp, 600);
	adw_clamp_set_child (clamp, box);

	header = adw_header_bar_new ();
	{
		GtkWidget *title = adw_window_title_new (label, NULL);
		adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), title);
	}
	toolbar = adw_toolbar_view_new ();
	adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
	adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar),
	                              wrap_scrolled (GTK_WIDGET (clamp)));

	page = GTK_WIDGET (adw_navigation_page_new (toolbar, label));

	return page;
}

static void
open_category (GsWindow *self, const gchar *label, const gchar *category)
{
	GtkWidget *page = make_category_page (self, label, category);

	adw_navigation_view_push (ADW_NAVIGATION_VIEW (self->nav_view),
	                          ADW_NAVIGATION_PAGE (page));
}

static void
on_category_tile_clicked (GtkGestureClick *gesture, int n_press, double x, double y,
                          gpointer user_data)
{
	GsWindow *self = GS_WINDOW (user_data);
	GtkWidget *tile = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (gesture));
	const gchar *category = g_object_get_data (G_OBJECT (tile), "category");
	const gchar *label = g_object_get_data (G_OBJECT (tile), "label");

	(void) n_press;
	(void) x;
	(void) y;

	open_category (self, label != NULL ? label : "", category);
}

static void
add_category_tile (GsWindow *self, const gchar *label, const gchar *icon_name,
                   const gchar *category)
{
	GtkWidget *tile = gs_category_tile_new (label, icon_name);
	GtkGesture *gesture = gtk_gesture_click_new ();

	g_object_set_data (G_OBJECT (tile), "category", (gpointer) category);
	g_object_set_data (G_OBJECT (tile), "label", (gpointer) label);
	gtk_widget_set_halign (tile, GTK_ALIGN_FILL);
	gtk_gesture_single_set_button (GTK_GESTURE_SINGLE (gesture), GDK_BUTTON_PRIMARY);
	g_signal_connect (gesture, "pressed", G_CALLBACK (on_category_tile_clicked), self);
	gtk_widget_add_controller (tile, GTK_EVENT_CONTROLLER (gesture));

	gtk_flow_box_append (GTK_FLOW_BOX (self->explore_categories), tile);
}

static GtkWidget *
make_overview_page (GsWindow *self)
{
	AdwClamp *clamp;
	GtkWidget *box;
	GtkWidget *dots;
	static const struct {
		const gchar *label;
		const gchar *icon;
		const gchar *category;
	} categories[] = {
		{ N_("Graphics"),    "applications-graphics-symbolic",    "Graphics" },
		{ N_("Games"),       "applications-games-symbolic",       "Game" },
		{ N_("Development"), "applications-engineering-symbolic", "Development" },
		{ N_("Utilities"),   "applications-utilities-symbolic",   "Utility" },
		{ N_("Science"),     "applications-science-symbolic",     "Science" },
		{ N_("Multimedia"),  "applications-multimedia-symbolic",  "AudioVideo" },
	};
	guint i;

	clamp = ADW_CLAMP (adw_clamp_new ());
	adw_clamp_set_maximum_size (clamp, 1000);
	adw_clamp_set_tightening_threshold (clamp, 600);

	box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
	gtk_widget_set_margin_top (box, 24);
	gtk_widget_set_margin_bottom (box, 36);
	gtk_widget_set_margin_start (box, 12);
	gtk_widget_set_margin_end (box, 12);
	gtk_widget_set_valign (box, GTK_ALIGN_START);

	self->explore_carousel = adw_carousel_new ();
	gtk_widget_add_css_class (self->explore_carousel, "card");
	gtk_widget_set_size_request (self->explore_carousel, -1, 318);
	gtk_widget_set_valign (self->explore_carousel, GTK_ALIGN_START);

	{
		GtkWidget *overlay = gtk_overlay_new ();
		GtkWidget *prev;
		GtkWidget *next;

		gtk_widget_set_valign (overlay, GTK_ALIGN_START);
		gtk_overlay_set_child (GTK_OVERLAY (overlay), self->explore_carousel);

		prev = make_carousel_nav_button (self, "go-previous-symbolic", -1);
		gtk_widget_set_halign (prev, GTK_ALIGN_START);
		gtk_widget_set_margin_start (prev, 9);
		gtk_overlay_add_overlay (GTK_OVERLAY (overlay), prev);

		next = make_carousel_nav_button (self, "go-next-symbolic", 1);
		gtk_widget_set_halign (next, GTK_ALIGN_END);
		gtk_widget_set_margin_end (next, 9);
		gtk_overlay_add_overlay (GTK_OVERLAY (overlay), next);

		self->explore_carousel_overlay = overlay;
	}

	dots = adw_carousel_indicator_dots_new ();
	adw_carousel_indicator_dots_set_carousel (ADW_CAROUSEL_INDICATOR_DOTS (dots),
	                                          ADW_CAROUSEL (self->explore_carousel));

	self->explore_categories = gtk_flow_box_new ();
	gtk_widget_set_margin_top (self->explore_categories, 21);
	gtk_widget_set_margin_bottom (self->explore_categories, 6);
	gtk_flow_box_set_selection_mode (GTK_FLOW_BOX (self->explore_categories), GTK_SELECTION_NONE);
	gtk_flow_box_set_homogeneous (GTK_FLOW_BOX (self->explore_categories), TRUE);
	gtk_flow_box_set_min_children_per_line (GTK_FLOW_BOX (self->explore_categories), 1);
	gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (self->explore_categories), 3);
	gtk_flow_box_set_row_spacing (GTK_FLOW_BOX (self->explore_categories), 14);
	gtk_flow_box_set_column_spacing (GTK_FLOW_BOX (self->explore_categories), 14);
	for (i = 0; i < G_N_ELEMENTS (categories); i++)
		add_category_tile (self, _(categories[i].label), categories[i].icon,
		                   categories[i].category);

	self->explore_curated = make_flow_box ();
	self->explore_recent = make_flow_box ();
	self->explore_all = make_flow_box ();

	g_signal_connect (self->explore_curated, "child-activated",
	                  G_CALLBACK (on_flow_child_activated), self);
	g_signal_connect (self->explore_recent, "child-activated",
	                  G_CALLBACK (on_flow_child_activated), self);
	g_signal_connect (self->explore_all, "child-activated",
	                  G_CALLBACK (on_flow_child_activated), self);

	gtk_box_append (GTK_BOX (box), self->explore_carousel_overlay);
	gtk_box_append (GTK_BOX (box), self->explore_categories);
	gtk_box_append (GTK_BOX (box), make_heading (_("Editor’s Choice")));
	gtk_box_append (GTK_BOX (box), self->explore_curated);
	gtk_box_append (GTK_BOX (box), make_heading (_("New & Updated")));
	gtk_box_append (GTK_BOX (box), self->explore_recent);
	gtk_box_append (GTK_BOX (box), make_heading (_("Available Apps")));
	gtk_box_append (GTK_BOX (box), self->explore_all);

	adw_clamp_set_child (clamp, box);

	return wrap_scrolled (GTK_WIDGET (clamp));
}

static GtkWidget *
make_installed_page (GsWindow *self)
{
	GtkWidget *stack = gtk_stack_new ();
	GtkWidget *scrolled = gtk_scrolled_window_new ();
	AdwClamp *clamp = ADW_CLAMP (adw_clamp_new ());
	GtkWidget *content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	GtkWidget *spinner = adw_spinner_new ();

	adw_clamp_set_maximum_size (clamp, 600);
	adw_clamp_set_tightening_threshold (clamp, 400);
	gtk_widget_add_css_class (scrolled, "list-page");
	gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
	                                GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

	self->installed_apps_group = adw_preferences_group_new ();
	adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (self->installed_apps_group),
	                                 _("Apps"));
	gtk_widget_set_visible (self->installed_apps_group, FALSE);
	gtk_widget_add_css_class (self->installed_apps_group, "section");
	self->installed_apps_list = gtk_list_box_new ();
	gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->installed_apps_list),
	                                 GTK_SELECTION_NONE);
	gtk_widget_add_css_class (self->installed_apps_list, "boxed-list");
	g_signal_connect (self->installed_apps_list, "row-activated",
	                  G_CALLBACK (on_row_activated), self);
	adw_preferences_group_add (ADW_PREFERENCES_GROUP (self->installed_apps_group),
	                           self->installed_apps_list);

	self->installed_system_group = adw_preferences_group_new ();
	adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (self->installed_system_group),
	                                 _("System Apps"));
	gtk_widget_set_visible (self->installed_system_group, FALSE);
	gtk_widget_add_css_class (self->installed_system_group, "section");
	self->installed_system_list = gtk_list_box_new ();
	gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->installed_system_list),
	                                 GTK_SELECTION_NONE);
	gtk_widget_add_css_class (self->installed_system_list, "boxed-list");
	g_signal_connect (self->installed_system_list, "row-activated",
	                  G_CALLBACK (on_row_activated), self);
	adw_preferences_group_add (ADW_PREFERENCES_GROUP (self->installed_system_group),
	                           self->installed_system_list);

	gtk_box_append (GTK_BOX (content), self->installed_apps_group);
	gtk_box_append (GTK_BOX (content), self->installed_system_group);
	adw_clamp_set_child (clamp, content);
	gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), GTK_WIDGET (clamp));

	gtk_stack_add_named (GTK_STACK (stack), spinner, "spinner");
	gtk_stack_add_named (GTK_STACK (stack), scrolled, "view");
	self->installed_stack = stack;

	return stack;
}

static GtkWidget *
make_updates_page (GsWindow *self)
{
	GtkWidget *stack = gtk_stack_new ();
	GtkWidget *scrolled = gtk_scrolled_window_new ();
	AdwClamp *clamp = ADW_CLAMP (adw_clamp_new ());
	GtkWidget *content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	GtkWidget *spinner = adw_spinner_new ();
	GtkWidget *empty;

	adw_clamp_set_maximum_size (clamp, 600);
	adw_clamp_set_tightening_threshold (clamp, 400);
	gtk_widget_add_css_class (scrolled, "list-page");
	gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
	                                GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

	self->updates_apps_group = adw_preferences_group_new ();
	adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (self->updates_apps_group),
	                                 _("Software Updates"));
	gtk_widget_set_visible (self->updates_apps_group, FALSE);
	gtk_widget_add_css_class (self->updates_apps_group, "section");
	self->updates_apps_list = gtk_list_box_new ();
	gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->updates_apps_list),
	                                 GTK_SELECTION_NONE);
	gtk_widget_add_css_class (self->updates_apps_list, "boxed-list");
	g_signal_connect (self->updates_apps_list, "row-activated",
	                  G_CALLBACK (on_row_activated), self);
	adw_preferences_group_add (ADW_PREFERENCES_GROUP (self->updates_apps_group),
	                           self->updates_apps_list);

	self->updates_system_group = adw_preferences_group_new ();
	adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (self->updates_system_group),
	                                 _("System Updates"));
	gtk_widget_set_visible (self->updates_system_group, FALSE);
	gtk_widget_add_css_class (self->updates_system_group, "section");
	self->updates_system_list = gtk_list_box_new ();
	gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->updates_system_list),
	                                 GTK_SELECTION_NONE);
	gtk_widget_add_css_class (self->updates_system_list, "boxed-list");
	g_signal_connect (self->updates_system_list, "row-activated",
	                  G_CALLBACK (on_row_activated), self);
	adw_preferences_group_add (ADW_PREFERENCES_GROUP (self->updates_system_group),
	                           self->updates_system_list);

	gtk_box_append (GTK_BOX (content), self->updates_apps_group);
	gtk_box_append (GTK_BOX (content), self->updates_system_group);
	adw_clamp_set_child (clamp, content);
	gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), GTK_WIDGET (clamp));

	empty = make_status_page ("software-update-available-symbolic",
	                          _("Up to date"),
	                          _("All your software is up to date."));

	gtk_stack_add_named (GTK_STACK (stack), spinner, "spinner");
	gtk_stack_add_named (GTK_STACK (stack), scrolled, "view");
	gtk_stack_add_named (GTK_STACK (stack), empty, "empty");
	self->updates_stack = stack;

	return stack;
}

static GtkWidget *
make_search_page (GsWindow *self)
{
	self->search_list = gtk_list_box_new ();
	gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->search_list), GTK_SELECTION_NONE);
	gtk_widget_add_css_class (self->search_list, "boxed-list");
	g_signal_connect (self->search_list, "row-activated",
	                  G_CALLBACK (on_row_activated), self);

	self->search_status = make_status_page ("system-search-symbolic",
	                                        _("No results"),
	                                        _("Try a different search term."));

	self->search_stack = gtk_stack_new ();
	gtk_stack_add_named (GTK_STACK (self->search_stack),
	                     wrap_scrolled (self->search_list), "results");
	gtk_stack_add_named (GTK_STACK (self->search_stack), self->search_status, "empty");

	return self->search_stack;
}

/* ---- UI construction ----------------------------------------------------- */

static gboolean
on_key_pressed (GtkEventControllerKey *controller,
                guint                  keyval,
                guint                  keycode,
                GdkModifierType        state,
                gpointer               user_data)
{
	GsWindow *self = GS_WINDOW (user_data);

	(void) controller;
	(void) keycode;

	if ((state & GDK_CONTROL_MASK) != 0 && keyval == GDK_KEY_f) {
		gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (self->search_button), TRUE);
		gtk_widget_grab_focus (self->search_entry);
		return TRUE;
	}

	if ((state & GDK_ALT_MASK) != 0) {
		switch (keyval) {
		case GDK_KEY_1:
			adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main),
			                                       "overview");
			return TRUE;
		case GDK_KEY_2:
			adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main),
			                                       "installed");
			return TRUE;
		case GDK_KEY_3:
			adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (self->stack_main),
			                                       "updates");
			return TRUE;
		default:
			break;
		}
	}

	if (keyval == GDK_KEY_Escape) {
		if (adw_navigation_view_pop (ADW_NAVIGATION_VIEW (self->nav_view)))
			return TRUE;
	}

	return FALSE;
}

static GtkWidget *
make_primary_menu (void)
{
	GMenu *menu = g_menu_new ();
	GMenu *section = g_menu_new ();
	GtkWidget *button = gtk_menu_button_new ();

	g_menu_append (section, _("About Groceries"), "app.about");
	g_menu_append (section, _("Quit"), "app.quit");
	g_menu_append_section (menu, NULL, G_MENU_MODEL (section));

	gtk_menu_button_set_icon_name (GTK_MENU_BUTTON (button), "open-menu-symbolic");
	gtk_menu_button_set_menu_model (GTK_MENU_BUTTON (button), G_MENU_MODEL (menu));
	gtk_widget_add_css_class (button, "image-button");
	gtk_widget_set_tooltip_text (button, _("Main Menu"));
	gtk_accessible_update_property (GTK_ACCESSIBLE (button),
	                                GTK_ACCESSIBLE_PROPERTY_LABEL, _("Main Menu"), -1);

	return button;
}

static void
build_ui (GsWindow *self)
{
	GtkWidget *toolbar_view;
	GtkWidget *switcher;
	GtkWidget *clamp;
	GtkWidget *menu_button;
	GtkWidget *nav_page;
	AdwViewStackPage *page;
	AdwBreakpoint *breakpoint;

	/* main stack */
	self->stack_main = adw_view_stack_new ();
	page = adw_view_stack_add_titled (ADW_VIEW_STACK (self->stack_main),
	                                  make_overview_page (self), "overview", _("Explore"));
	adw_view_stack_page_set_icon_name (page, "view-app-grid-symbolic");
	page = adw_view_stack_add_titled (ADW_VIEW_STACK (self->stack_main),
	                                  make_installed_page (self), "installed", _("Installed"));
	adw_view_stack_page_set_icon_name (page, "drive-harddisk-symbolic");
	adw_view_stack_add_named (ADW_VIEW_STACK (self->stack_main),
	                          make_search_page (self), "search");
	page = adw_view_stack_add_titled (ADW_VIEW_STACK (self->stack_main),
	                                  make_updates_page (self), "updates", _("Updates"));
	adw_view_stack_page_set_icon_name (page, "software-update-available-symbolic");

	/* header bar */
	self->header = adw_header_bar_new ();

	switcher = adw_view_switcher_new ();
	adw_view_switcher_set_stack (ADW_VIEW_SWITCHER (switcher),
	                             ADW_VIEW_STACK (self->stack_main));
	adw_view_switcher_set_policy (ADW_VIEW_SWITCHER (switcher), ADW_VIEW_SWITCHER_POLICY_WIDE);
	adw_header_bar_set_title_widget (ADW_HEADER_BAR (self->header), switcher);

	self->search_button = gtk_toggle_button_new ();
	gtk_button_set_icon_name (GTK_BUTTON (self->search_button), "edit-find-symbolic");
	gtk_widget_add_css_class (self->search_button, "image-button");
	gtk_widget_set_tooltip_text (self->search_button, _("Search"));
	gtk_accessible_update_property (GTK_ACCESSIBLE (self->search_button),
	                                GTK_ACCESSIBLE_PROPERTY_LABEL, _("Search"), -1);
	adw_header_bar_pack_start (ADW_HEADER_BAR (self->header), self->search_button);

	menu_button = make_primary_menu ();
	adw_header_bar_pack_end (ADW_HEADER_BAR (self->header), menu_button);

	/* search bar */
	self->search_bar = gtk_search_bar_new ();
	gtk_search_bar_set_key_capture_widget (GTK_SEARCH_BAR (self->search_bar),
	                                       GTK_WIDGET (self));
	g_object_bind_property (self->search_button, "active",
	                        self->search_bar, "search-mode-enabled",
	                        G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);

	clamp = adw_clamp_new ();
	adw_clamp_set_maximum_size (ADW_CLAMP (clamp), 500);
	adw_clamp_set_tightening_threshold (ADW_CLAMP (clamp), 500);
	gtk_widget_set_hexpand (clamp, TRUE);
	self->search_entry = gtk_search_entry_new ();
	gtk_search_entry_set_placeholder_text (GTK_SEARCH_ENTRY (self->search_entry),
	                                       _("Search apps"));
	gtk_search_entry_set_search_delay (GTK_SEARCH_ENTRY (self->search_entry), 500);
	g_signal_connect (self->search_entry, "search-changed",
	                  G_CALLBACK (on_search_changed), self);
	adw_clamp_set_child (ADW_CLAMP (clamp), self->search_entry);
	gtk_search_bar_set_child (GTK_SEARCH_BAR (self->search_bar), clamp);
	gtk_search_bar_connect_entry (GTK_SEARCH_BAR (self->search_bar),
	                              GTK_EDITABLE (self->search_entry));
	g_signal_connect (self->search_bar, "notify::search-mode-enabled",
	                  G_CALLBACK (on_search_mode_changed), self);

	/* switcher bar (narrow) */
	self->switcher_bar = adw_view_switcher_bar_new ();
	adw_view_switcher_bar_set_stack (ADW_VIEW_SWITCHER_BAR (self->switcher_bar),
	                                 ADW_VIEW_STACK (self->stack_main));

	/* toolbar view */
	toolbar_view = adw_toolbar_view_new ();
	adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), self->header);
	adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), self->search_bar);
	adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar_view), self->stack_main);
	adw_toolbar_view_add_bottom_bar (ADW_TOOLBAR_VIEW (toolbar_view), self->switcher_bar);

	/* navigation view for details */
	self->nav_view = adw_navigation_view_new ();
	nav_page = GTK_WIDGET (adw_navigation_page_new (toolbar_view, _("Groceries")));
	adw_navigation_view_add (ADW_NAVIGATION_VIEW (self->nav_view),
	                         ADW_NAVIGATION_PAGE (nav_page));

	/* toast overlay */
	self->toast_overlay = adw_toast_overlay_new ();
	adw_toast_overlay_set_child (ADW_TOAST_OVERLAY (self->toast_overlay), self->nav_view);
	adw_application_window_set_content (ADW_APPLICATION_WINDOW (self), self->toast_overlay);

	/* keyboard shortcuts */
	{
		GtkEventController *key = gtk_event_controller_key_new ();
		g_signal_connect (key, "key-pressed", G_CALLBACK (on_key_pressed), self);
		gtk_widget_add_controller (GTK_WIDGET (self), key);
	}

	/* narrow breakpoint reveals the switcher bar */
	{
		g_autoptr (AdwBreakpointCondition) condition =
			adw_breakpoint_condition_parse ("max-width: 550sp");

		if (condition != NULL) {
			breakpoint = adw_breakpoint_new (condition);
			adw_breakpoint_add_setters (breakpoint, G_OBJECT (self->switcher_bar),
			                            "reveal", TRUE, NULL);
			adw_application_window_add_breakpoint (ADW_APPLICATION_WINDOW (self),
			                                       breakpoint);
		}
	}
}

/* ---- GObject plumbing ---------------------------------------------------- */

static void
gs_window_constructed (GObject *object)
{
	GsWindow *self = GS_WINDOW (object);

	G_OBJECT_CLASS (gs_window_parent_class)->constructed (object);

	self->loader = g_object_ref (gs_application_get_plugin_loader (self->application));
	self->appstream = gs_application_get_appstream (self->application);
	if (self->appstream != NULL)
		g_object_ref (self->appstream);

	build_ui (self);
	start_loads (self);
}

static void
gs_window_finalize (GObject *object)
{
	GsWindow *self = GS_WINDOW (object);

	g_clear_object (&self->loader);
	g_clear_object (&self->appstream);
	g_clear_object (&self->application);
	g_clear_object (&self->search_results);
	g_clear_object (&self->details_app);
	g_free (self->search_text);

	G_OBJECT_CLASS (gs_window_parent_class)->finalize (object);
}

static void
gs_window_get_property (GObject    *object,
                        guint       prop_id,
                        GValue     *value,
                        GParamSpec *pspec)
{
	GsWindow *self = GS_WINDOW (object);

	switch (prop_id) {
	case PROP_APP:
		g_value_set_object (value, self->application);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_window_set_property (GObject      *object,
                        guint         prop_id,
                        const GValue *value,
                        GParamSpec   *pspec)
{
	GsWindow *self = GS_WINDOW (object);

	switch (prop_id) {
	case PROP_APP:
		g_set_object (&self->application, g_value_get_object (value));
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
gs_window_class_init (GsWindowClass *klass)
{
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	object_class->constructed = gs_window_constructed;
	object_class->finalize = gs_window_finalize;
	object_class->get_property = gs_window_get_property;
	object_class->set_property = gs_window_set_property;

	props[PROP_APP] =
		g_param_spec_object ("app", NULL, NULL, GS_TYPE_APPLICATION,
		                     G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
gs_window_init (GsWindow *self)
{
	self->search_text = NULL;
	self->search_results = NULL;
	self->details_app = NULL;
	self->details_action = NULL;
	self->details_spinner = NULL;
	self->overview_populated = FALSE;
	gtk_window_set_default_size (GTK_WINDOW (self), 1200, 800);
	gtk_window_set_title (GTK_WINDOW (self), _("Groceries"));
}

GsWindow *
gs_window_new (GsApplication *application)
{
	g_return_val_if_fail (GS_IS_APPLICATION (application), NULL);

	return g_object_new (GS_TYPE_WINDOW,
	                     "application", application,
	                     "app", application,
	                     NULL);
}
