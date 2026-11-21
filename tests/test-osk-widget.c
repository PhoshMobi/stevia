/*
 * Copyright (C) 2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "pos-osk-widget.c"


#include "pos-osk-key.h"
#include "pos-main.h"

#include <glib.h>


#define pos_assert_is_shift(w, l, i) G_STMT_START{ \
  PosOskWidgetKeyboardLayer *__layer = pos_osk_widget_get_current_layer ((w)); \
  PosOskWidgetRow *__shift_row = pos_osk_widget_get_row (w, __layer->n_rows) - 2; \
  PosOskKey *__shift = g_ptr_array_index (__shift_row->keys, 0); \
  g_assert_cmpstr (pos_osk_key_get_label (__shift), ==, (l)); \
  g_assert_cmpstr (pos_osk_key_get_icon (__shift), ==, (i)); \
}G_STMT_END


#define pos_assert_is_symbols(w, l) G_STMT_START{ \
  PosOskWidgetKeyboardLayer *__layer = pos_osk_widget_get_current_layer ((w)); \
  PosOskWidgetRow *__sym_row = pos_osk_widget_get_row (w, __layer->n_rows) - 1; \
  PosOskKey *__sym = g_ptr_array_index (__sym_row->keys, 0); \
  g_assert_cmpstr (pos_osk_key_get_label (__sym), ==, (l)); \
  g_assert_null (pos_osk_key_get_icon (__sym)); \
}G_STMT_END


static void
test_switch_layer (void)
{
  gboolean success;
  g_autoptr (GError) err = NULL;
  PosOskWidget *osk_widget = pos_osk_widget_new (PHOSH_OSK_FEATURE_DEFAULT);
  PosOskWidgetRow *row;
  PosOskKey *shift, *symbols, *any;

  pos_init ();

  success = pos_osk_widget_set_layout (osk_widget, "us", "us", "English (US)", "us", NULL, &err);
  g_assert_no_error (err);
  g_assert_true (success);

  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);

  row = pos_osk_widget_get_row (osk_widget, 2);
  shift = g_ptr_array_index (row->keys, 0);
  g_assert_cmpint (pos_osk_key_get_use (shift), ==, POS_OSK_KEY_USE_TOGGLE);
  g_assert_cmpint (pos_osk_key_get_layer (shift), ==, POS_OSK_WIDGET_LAYER_CAPS);

  row = pos_osk_widget_get_row (osk_widget, 3);
  symbols = g_ptr_array_index (row->keys, 0);
  g_assert_cmpint (pos_osk_key_get_use (symbols), ==, POS_OSK_KEY_USE_TOGGLE);
  g_assert_cmpint (pos_osk_key_get_layer (symbols), ==, POS_OSK_WIDGET_LAYER_SYMBOLS);

  row = pos_osk_widget_get_row (osk_widget, 0);
  any = g_ptr_array_index (row->keys, 0);
  g_assert_cmpint (pos_osk_key_get_use (any), ==, POS_OSK_KEY_USE_KEY);

  /* Regular key doesn't switch layers */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  switch_layer (osk_widget, any);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);

  /* shift switches to caps layer… */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_CAPS);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");
  pos_assert_is_symbols (osk_widget, "={<");
  /* …and back  to normal */
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");
  pos_assert_is_symbols (osk_widget, "123");

  /* symbols switches to symbols layer… */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS);
  pos_assert_is_shift (osk_widget, "={<", NULL);
  pos_assert_is_symbols (osk_widget, "ABC");
  /* …and back  to normal */
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");
  pos_assert_is_symbols (osk_widget, "123");

  /* symbols then shift switches to symbols2 layer… */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  switch_layer (osk_widget, symbols);
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS2);
  pos_assert_is_shift (osk_widget, "123", NULL);
  pos_assert_is_symbols (osk_widget, "ABC");
  /* … shift then back  to symbols */
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS);
  pos_assert_is_shift (osk_widget, "={<", NULL);
  pos_assert_is_symbols (osk_widget, "ABC");
  /* … symbols then back to normal */
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");

  /* shift then symbols switches to symbols2 layer… */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_CAPS);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS2);
  pos_assert_is_shift (osk_widget, "123", NULL);
  pos_assert_is_symbols (osk_widget, "ABC");
  /* … symbols then back to normal */
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);
  pos_assert_is_shift (osk_widget, NULL, "keyboard-shift-filled-symbolic");
  /* shift on symbols2 goes back to symbols */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_SYMBOLS2);
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS);
  pos_assert_is_shift (osk_widget, "={<", NULL);
  pos_assert_is_symbols (osk_widget, "ABC");

  /* shift switches caps lock back to normal */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  set_caps_lock (osk_widget, TRUE);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_CAPS);
  switch_layer (osk_widget, shift);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_NORMAL);
  g_assert_false (osk_widget->caps_lock);

  /* symbol switches caps lock to symbol and disables caps lock */
  pos_osk_widget_set_layer (osk_widget, POS_OSK_WIDGET_LAYER_NORMAL);
  set_caps_lock (osk_widget, TRUE);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_CAPS);
  switch_layer (osk_widget, symbols);
  g_assert_cmpint (pos_osk_widget_get_layer (osk_widget), ==, POS_OSK_WIDGET_LAYER_SYMBOLS2);
  g_assert_false (osk_widget->caps_lock);
}

typedef struct {
  GtkWidget    *win;
  PosOskWidget *osk;
  GString      *typed;
} SlideFixture;


static void
on_slide_key_symbol (PosOskWidget *osk, const char *symbol, GString *typed)
{
  g_string_append (typed, symbol);
}


static void
slide_send (SlideFixture *f, GdkEventType type, double x, double y)
{
  GdkEvent *event = gdk_event_new (type);
  GdkDevice *device;

  device = gdk_seat_get_pointer (gdk_display_get_default_seat (gdk_display_get_default ()));
  event->touch.window = g_object_ref (gtk_widget_get_window (GTK_WIDGET (f->osk)));
  event->touch.x = x;
  event->touch.y = y;
  event->touch.sequence = GINT_TO_POINTER (1);
  event->touch.emulating_pointer = TRUE;
  event->touch.time = g_get_monotonic_time () / 1000;
  gdk_event_set_device (event, device);
  gdk_event_set_source_device (event, device);
  gtk_main_do_event (event);
  gdk_event_free (event);
}


static void
slide_wait (int ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    while (g_main_context_iteration (NULL, FALSE));
    g_usleep (1000);
  }
}


static GtkWidget *
find_button (GtkWidget *widget)
{
  g_autoptr (GList) children = NULL;
  GtkWidget *found = NULL;

  if (GTK_IS_BUTTON (widget))
    return widget;
  if (!GTK_IS_CONTAINER (widget))
    return NULL;

  children = gtk_container_get_children (GTK_CONTAINER (widget));
  for (GList *l = children; l && !found; l = l->next)
    found = find_button (l->data);
  return found;
}


/* Long press a key with accents and return the popup's first symbol button */
static GtkWidget *
slide_open_popup (SlideFixture *f, const char *symbol, double *kx, double *ky)
{
  PosOskWidgetKeyboardLayer *layer = pos_osk_widget_get_current_layer (f->osk);
  const GdkRectangle *box = NULL;

  for (int r = 0; r < f->osk->layout.n_rows && !box; r++) {
    PosOskWidgetRow *row = pos_osk_widget_get_row (f->osk, r);

    for (int k = 0; k < pos_osk_widget_row_get_num_keys (row); k++) {
      PosOskKey *key = pos_osk_widget_row_get_key (row, k);

      if (g_strcmp0 (pos_osk_key_get_symbol (key), symbol) == 0) {
        box = pos_osk_key_get_box (key);
        break;
      }
    }
  }
  g_assert_nonnull (box);
  *kx = layer->offset_x + box->x + box->width / 2.0;
  *ky = box->y + box->height / 2.0;

  slide_send (f, GDK_TOUCH_BEGIN, *kx, *ky);
  slide_wait (300);
  g_assert_nonnull (f->osk->char_popup);
  g_assert_true (gtk_widget_get_visible (f->osk->char_popup));

  return find_button (f->osk->char_popup);
}


static void
slide_fixture_setup (SlideFixture *f, gconstpointer unused)
{
  g_autoptr (GError) err = NULL;

  /* As the app does, for the keys' icons */
  gtk_icon_theme_add_resource_path (gtk_icon_theme_get_default (), "/mobi/phosh/stevia/icons");
  g_object_set (gtk_settings_get_default (), "gtk-long-press-time", 100, NULL);
  f->typed = g_string_new ("");
  f->win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  f->osk = pos_osk_widget_new (PHOSH_OSK_FEATURE_DEFAULT);
  g_assert_true (pos_osk_widget_set_layout (f->osk, "us", "us", "English (US)", "us", NULL, &err));
  g_assert_no_error (err);
  pos_osk_widget_set_key_height (f->osk, 48);
  gtk_widget_set_size_request (GTK_WIDGET (f->osk), 420, 272);
  gtk_container_add (GTK_CONTAINER (f->win), GTK_WIDGET (f->osk));
  gtk_widget_show (GTK_WIDGET (f->osk));
  gtk_widget_show (f->win);
  slide_wait (50);
  g_signal_connect (f->osk, "key-symbol", G_CALLBACK (on_slide_key_symbol), f->typed);
}


static void
slide_fixture_teardown (SlideFixture *f, gconstpointer unused)
{
  gtk_widget_destroy (f->win);
  g_string_free (f->typed, TRUE);
  g_object_set (gtk_settings_get_default (), "gtk-long-press-time", 500, NULL);
}


static void
test_char_popup_slide_select (SlideFixture *f, gconstpointer unused)
{
  g_autofree char *label = NULL;
  GtkWidget *btn;
  double kx, ky;
  int bx, by;

  btn = slide_open_popup (f, "u", &kx, &ky);
  g_assert_nonnull (btn);
  label = g_strdup (gtk_button_get_label (GTK_BUTTON (btn)));
  g_assert_true (gtk_widget_translate_coordinates (btn, GTK_WIDGET (f->osk),
                                                   gtk_widget_get_allocated_width (btn) / 2,
                                                   gtk_widget_get_allocated_height (btn) / 2,
                                                   &bx, &by));

  /* Sliding onto the symbol highlights it, lifting there types it */
  slide_send (f, GDK_TOUCH_UPDATE, (kx + bx) / 2, (ky + by) / 2);
  slide_send (f, GDK_TOUCH_UPDATE, bx, by);
  g_assert_true (gtk_widget_get_state_flags (btn) & GTK_STATE_FLAG_ACTIVE);
  slide_send (f, GDK_TOUCH_END, bx, by);
  slide_wait (20);

  g_assert_cmpstr (f->typed->str, ==, label);
  g_assert_null (f->osk->char_popup);
}


static void
test_char_popup_lift_on_key (SlideFixture *f, gconstpointer unused)
{
  GtkWidget *btn;
  double kx, ky;

  btn = slide_open_popup (f, "u", &kx, &ky);
  g_assert_nonnull (btn);

  /* Lifting off the popup types nothing and keeps the popup for a tap */
  slide_send (f, GDK_TOUCH_UPDATE, kx + 1, ky);
  slide_send (f, GDK_TOUCH_END, kx + 1, ky);
  slide_wait (20);

  g_assert_cmpstr (f->typed->str, ==, "");
  g_assert_nonnull (f->osk->char_popup);
  g_assert_true (gtk_widget_get_visible (f->osk->char_popup));
  g_assert_false (gtk_widget_get_state_flags (btn) & GTK_STATE_FLAG_ACTIVE);
}


int
main (int argc, char *argv[])
{
  int ret;

  gtk_test_init (&argc, &argv, NULL);

  pos_init ();

  g_test_add_func ("/pos/osk-widget/switch_layer", test_switch_layer);
  g_test_add ("/pos/osk-widget/char_popup_slide_select", SlideFixture, NULL,
              slide_fixture_setup, test_char_popup_slide_select, slide_fixture_teardown);
  g_test_add ("/pos/osk-widget/char_popup_lift_on_key", SlideFixture, NULL,
              slide_fixture_setup, test_char_popup_lift_on_key, slide_fixture_teardown);

  ret = g_test_run ();

  pos_uninit ();
  return ret;
}
