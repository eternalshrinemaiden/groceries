/* gs-app-tile.c
 *
 * Copyright 2026 Svyata
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "config.h"
#include "gs-app-tile.h"

static const gchar *
app_icon_name (GsApp *app)
{
	const gchar *icon = gs_app_get_icon (app);

	if (icon != NULL)
		return icon;

	return gs_app_get_id (app);
}

GtkWidget *
gs_app_tile_new (GsApp *app)
{
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
	GtkWidget *image = gtk_image_new_from_icon_name (app_icon_name (app));
	GtkWidget *name = gtk_label_new (gs_app_get_name (app));

	gtk_widget_add_css_class (box, "card");
	gtk_widget_set_size_request (box, 120, 160);
	gtk_widget_set_margin_top (box, 6);
	gtk_widget_set_margin_bottom (box, 6);
	gtk_widget_set_margin_start (box, 6);
	gtk_widget_set_margin_end (box, 6);

	gtk_image_set_pixel_size (GTK_IMAGE (image), 64);
	gtk_widget_set_halign (image, GTK_ALIGN_CENTER);
	gtk_widget_set_valign (image, GTK_ALIGN_CENTER);
	gtk_widget_set_vexpand (image, TRUE);

	gtk_label_set_xalign (GTK_LABEL (name), 0.5);
	gtk_label_set_justify (GTK_LABEL (name), GTK_JUSTIFY_CENTER);
	gtk_label_set_wrap (GTK_LABEL (name), TRUE);
	gtk_label_set_lines (GTK_LABEL (name), 2);
	gtk_label_set_ellipsize (GTK_LABEL (name), PANGO_ELLIPSIZE_END);
	gtk_widget_set_valign (name, GTK_ALIGN_START);

	gtk_box_append (GTK_BOX (box), image);
	gtk_box_append (GTK_BOX (box), name);

	g_object_set_data_full (G_OBJECT (box), "gs-app", g_object_ref (app), g_object_unref);

	return box;
}

GtkWidget *
gs_feature_tile_new (GsApp *app)
{
	GtkWidget *button = gtk_button_new ();
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
	GtkWidget *image = gtk_image_new_from_icon_name (app_icon_name (app));
	GtkWidget *title = gtk_label_new (gs_app_get_name (app));
	GtkWidget *subtitle = gtk_label_new (gs_app_get_summary (app));

	gtk_widget_add_css_class (button, "featured-tile");
	gtk_widget_set_halign (button, GTK_ALIGN_FILL);

	gtk_widget_set_margin_top (box, 50);
	gtk_widget_set_margin_bottom (box, 50);
	gtk_widget_set_margin_start (box, 50);
	gtk_widget_set_margin_end (box, 50);

	gtk_image_set_pixel_size (GTK_IMAGE (image), 128);
	gtk_widget_set_halign (image, GTK_ALIGN_CENTER);
	gtk_widget_add_css_class (image, "icon-dropshadow");

	gtk_label_set_xalign (GTK_LABEL (title), 0.5);
	gtk_widget_set_halign (title, GTK_ALIGN_CENTER);
	gtk_widget_add_css_class (title, "title-1");

	gtk_label_set_xalign (GTK_LABEL (subtitle), 0.5);
	gtk_label_set_justify (GTK_LABEL (subtitle), GTK_JUSTIFY_CENTER);
	gtk_label_set_ellipsize (GTK_LABEL (subtitle), PANGO_ELLIPSIZE_END);
	gtk_label_set_lines (GTK_LABEL (subtitle), 1);
	gtk_widget_add_css_class (subtitle, "caption");

	gtk_box_append (GTK_BOX (box), image);
	gtk_box_append (GTK_BOX (box), title);
	gtk_box_append (GTK_BOX (box), subtitle);
	gtk_button_set_child (GTK_BUTTON (button), box);

	g_object_set_data_full (G_OBJECT (button), "gs-app", g_object_ref (app), g_object_unref);

	return button;
}

GtkWidget *
gs_category_tile_new (const gchar *label, const gchar *icon_name)
{
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
	GtkWidget *image = gtk_image_new_from_icon_name (icon_name);
	GtkWidget *lbl = gtk_label_new (label);

	gtk_widget_add_css_class (box, "card");
	gtk_widget_add_css_class (box, "activatable");
	gtk_widget_add_css_class (box, "category-tile");
	gtk_widget_set_halign (box, GTK_ALIGN_CENTER);

	gtk_image_set_icon_size (GTK_IMAGE (image), GTK_ICON_SIZE_LARGE);

	gtk_label_set_xalign (GTK_LABEL (lbl), 0.0);
	gtk_label_set_ellipsize (GTK_LABEL (lbl), PANGO_ELLIPSIZE_END);

	gtk_box_append (GTK_BOX (box), image);
	gtk_box_append (GTK_BOX (box), lbl);

	return box;
}

GtkWidget *
gs_app_row_new (GsApp *app)
{
	GtkWidget *row = gtk_list_box_row_new ();
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
	GtkWidget *icon = gtk_image_new ();
	GtkWidget *name_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
	GtkWidget *name = gtk_label_new (gs_app_get_name (app));
	GtkWidget *summary = gtk_label_new (gs_app_get_summary (app));
	GtkWidget *button = gtk_button_new ();

	gtk_widget_add_css_class (row, "app");
	gtk_widget_add_css_class (box, "header");
	gtk_widget_set_margin_start (box, 12);
	gtk_widget_set_margin_end (box, 12);

	gtk_widget_set_margin_top (icon, 12);
	gtk_widget_set_margin_bottom (icon, 12);
	gtk_image_set_from_icon_name (GTK_IMAGE (icon), app_icon_name (app));
	gtk_image_set_pixel_size (GTK_IMAGE (icon), 64);
	gtk_widget_add_css_class (icon, "icon-dropshadow");
	gtk_widget_set_valign (icon, GTK_ALIGN_CENTER);

	gtk_label_set_xalign (GTK_LABEL (name), 0.0);
	gtk_label_set_ellipsize (GTK_LABEL (name), PANGO_ELLIPSIZE_END);
	gtk_label_set_lines (GTK_LABEL (name), 3);
	gtk_label_set_wrap (GTK_LABEL (name), TRUE);
	gtk_widget_add_css_class (name, "title");

	gtk_label_set_xalign (GTK_LABEL (summary), 0.0);
	gtk_label_set_ellipsize (GTK_LABEL (summary), PANGO_ELLIPSIZE_END);
	gtk_label_set_lines (GTK_LABEL (summary), 2);
	gtk_label_set_wrap (GTK_LABEL (summary), TRUE);
	gtk_widget_add_css_class (summary, "subtitle");

	gtk_box_append (GTK_BOX (name_box), name);
	gtk_box_append (GTK_BOX (name_box), summary);
	gtk_widget_set_hexpand (name_box, TRUE);
	gtk_widget_set_valign (name_box, GTK_ALIGN_CENTER);

	gtk_widget_set_halign (button, GTK_ALIGN_END);
	gtk_widget_set_valign (button, GTK_ALIGN_CENTER);
	gtk_widget_add_css_class (button, "pill");

	gtk_box_append (GTK_BOX (box), icon);
	gtk_box_append (GTK_BOX (box), name_box);
	gtk_box_append (GTK_BOX (box), button);
	gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), box);

	g_object_set_data_full (G_OBJECT (row), "gs-app", g_object_ref (app), g_object_unref);
	g_object_set_data (G_OBJECT (row), "action-button", button);
	g_object_set_data_full (G_OBJECT (button), "gs-app",
	                        g_object_ref (app), g_object_unref);

	return row;
}

GtkWidget *
gs_app_row_get_action_button (GtkWidget *row)
{
	return g_object_get_data (G_OBJECT (row), "action-button");
}
