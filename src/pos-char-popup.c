/*
 * Copyright (C) 2023 The Phosh Developers
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#define G_LOG_DOMAIN "pos-char-popup"

#include "pos-config.h"

#include "pos-char-popup.h"

enum {
  SELECTED,
  N_SIGNALS
};
static guint signals[N_SIGNALS];

enum {
  PROP_0,
  PROP_SYMBOLS,
  PROP_LAST_PROP
};
static GParamSpec *props[PROP_LAST_PROP];

/**
 * PosCharPopup:
 *
 * A character popup
 */
struct _PosCharPopup {
  GtkPopover parent;

  GtkWidget *symbols_grid;
  GtkWidget *hovered;
};
G_DEFINE_TYPE (PosCharPopup, pos_char_popup, GTK_TYPE_POPOVER)


static void
pos_char_popup_set_property (GObject      *object,
                             guint         property_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  PosCharPopup *self = POS_CHAR_POPUP (object);

  switch (property_id) {
  case PROP_SYMBOLS:
    pos_char_popup_set_symbols (self, g_value_get_boxed (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    break;
  }
}


static void
pos_char_popup_get_property (GObject    *object,
                             guint       property_id,
                             GValue     *value,
                             GParamSpec *pspec)
{

  switch (property_id) {
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    break;
  }
}


/* Widget coordinates of a touch event relative to the widget owning the event window */
static GtkWidget *
event_widget_coords (GdkEventTouch *event, double *x, double *y)
{
  GdkWindow *window = event->window;
  GtkWidget *widget = NULL;
  GtkAllocation alloc;

  *x = event->x;
  *y = event->y;
  gdk_window_get_user_data (window, (gpointer *) &widget);
  if (!GTK_IS_WIDGET (widget))
    return NULL;

  while (window && window != gtk_widget_get_window (widget)) {
    gdk_window_coords_to_parent (window, *x, *y, x, y);
    window = gdk_window_get_parent (window);
  }
  if (!window)
    return NULL;

  if (!gtk_widget_get_has_window (widget)) {
    gtk_widget_get_allocation (widget, &alloc);
    *x -= alloc.x;
    *y -= alloc.y;
  }
  return widget;
}


static GtkWidget *
button_at (PosCharPopup *self, GtkWidget *from, double x, double y)
{
  g_autoptr (GList) children = gtk_container_get_children (GTK_CONTAINER (self->symbols_grid));

  for (GList *l = children; l; l = l->next) {
    GtkWidget *btn = l->data;
    int bx, by;

    if (!gtk_widget_is_drawable (btn))
      continue;
    if (!gtk_widget_translate_coordinates (from, btn, (int) x, (int) y, &bx, &by))
      continue;
    if (bx >= 0 && by >= 0 &&
        bx < gtk_widget_get_allocated_width (btn) &&
        by < gtk_widget_get_allocated_height (btn))
      return btn;
  }
  return NULL;
}


static void
set_hovered (PosCharPopup *self, GtkWidget *btn)
{
  if (self->hovered == btn)
    return;
  if (self->hovered)
    gtk_widget_unset_state_flags (self->hovered, GTK_STATE_FLAG_ACTIVE | GTK_STATE_FLAG_PRELIGHT);
  g_set_weak_pointer (&self->hovered, btn);
  if (btn)
    gtk_widget_set_state_flags (btn, GTK_STATE_FLAG_ACTIVE | GTK_STATE_FLAG_PRELIGHT, FALSE);
}


/*
 * Widgets inside the popover usually don't get touch events when a finger
 * slides onto them. Handle that here, so accented characters in the popup can
 * be selected by sliding onto them without lifting the finger.
 */
static gboolean
pos_char_popup_touch_event (GtkWidget *widget, GdkEventTouch *event)
{
  PosCharPopup *self = POS_CHAR_POPUP (widget);
  GtkWidget *from, *btn;
  double x, y;

  from = event_widget_coords (event, &x, &y);
  if (from && from != widget && !gtk_widget_is_ancestor (from, widget)) {
    btn = button_at (self, from, x, y);
    if (event->type == GDK_TOUCH_BEGIN || event->type == GDK_TOUCH_UPDATE) {
      set_hovered (self, btn);
    } else {
      set_hovered (self, NULL);
      if (event->type == GDK_TOUCH_END && btn) {
        g_debug ("Slide selected '%s'", gtk_button_get_label (GTK_BUTTON (btn)));
        /* Destroys the popup */
        gtk_button_clicked (GTK_BUTTON (btn));
        return GDK_EVENT_STOP;
      }
    }
  }

  return GTK_WIDGET_CLASS (pos_char_popup_parent_class)->touch_event (widget, event);
}


static void
pos_char_popup_dispose (GObject *object)
{
  PosCharPopup *self = POS_CHAR_POPUP (object);

  g_clear_weak_pointer (&self->hovered);
  G_OBJECT_CLASS (pos_char_popup_parent_class)->dispose (object);
}


static void
pos_char_popup_class_init (PosCharPopupClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = pos_char_popup_get_property;
  object_class->set_property = pos_char_popup_set_property;
  object_class->dispose = pos_char_popup_dispose;
  widget_class->touch_event = pos_char_popup_touch_event;

  props[PROP_SYMBOLS] =
    g_param_spec_boxed ("symbols",
                        "",
                        "",
                        G_TYPE_STRV,
                        G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, PROP_LAST_PROP, props);

  signals[SELECTED] = g_signal_new ("selected",
                                    G_TYPE_FROM_CLASS (klass),
                                    G_SIGNAL_RUN_LAST,
                                    0, NULL, NULL, NULL,
                                    G_TYPE_NONE,
                                    1,
                                    G_TYPE_STRING);

  gtk_widget_class_set_css_name (widget_class, "pos-char-popup");

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/mobi/phosh/stevia/ui/char-popup.ui");
  gtk_widget_class_bind_template_child (widget_class, PosCharPopup, symbols_grid);
}


static void
pos_char_popup_init (PosCharPopup *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}


PosCharPopup *
pos_char_popup_new (GtkWidget *relative_to, GStrv symbols)
{
  return POS_CHAR_POPUP (g_object_new (POS_TYPE_CHAR_POPUP,
                                       "relative-to", relative_to,
                                       "symbols", symbols,
                                       NULL));
}


static void
on_button_clicked (PosCharPopup *self, GtkButton *btn)
{
  const char *symbol;

  symbol = gtk_button_get_label (btn);

  g_signal_emit (self, signals[SELECTED], 0, symbol);
}


static guint
elements_per_row (guint n_syms)
{
  switch (n_syms) {
  case 0 ... 4:
    /* one row */
    return n_syms;
  case 5 ... 10:
    /* two rows */
    return (n_syms + 1) / 2;
  default:
    return n_syms / 5;
  }
}

void
pos_char_popup_set_symbols (PosCharPopup *self, GStrv symbols)
{
  guint n_per_row, n_syms;
  int left = 0, top = 0;

  g_return_if_fail (POS_IS_CHAR_POPUP (self));

  set_hovered (self, NULL);
  gtk_container_foreach (GTK_CONTAINER (self->symbols_grid),
                         (GtkCallback) gtk_widget_destroy, NULL);

  if (symbols == NULL)
    return;

  n_syms = g_strv_length (symbols);
  n_per_row = elements_per_row (n_syms);

  for (int i = 0; i < n_syms; i++) {
    GtkWidget *btn = gtk_button_new_with_label (symbols[i]);

    g_signal_connect_swapped (btn, "clicked", G_CALLBACK (on_button_clicked), self);
    gtk_widget_set_visible (btn, TRUE);

    if (left == n_per_row) {
      left = 0;
      top++;
    }

    gtk_grid_attach (GTK_GRID (self->symbols_grid), btn, left, top, 1, 1);
    left++;
  }
}
