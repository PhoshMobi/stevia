/*
 * Copyright (C) 2026 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pos-vk-driver.c"

#include <xkbcommon/xkbcommon.h>

/* Enough to skip past all reserved keycodes */
#define NUM_SYMBOLS 150
/* Highest evdev code that fits into the keymap (keycodes have an offset of 8) */
#define MAX_EVDEV 247


static GStrv
make_symbols (guint n_symbols)
{
  g_autoptr (GStrvBuilder) symbols = g_strv_builder_new ();

  for (guint i = 0; i < n_symbols; i++) {
    char symbol[8] = { 0 };

    g_unichar_to_utf8 (0x0400 + i, symbol);
    g_strv_builder_add (symbols, symbol);
  }

  return g_strv_builder_end (symbols);
}


static struct xkb_keymap *
compile_overlay_keymap (struct xkb_context *context, PosVkDriver *driver, GStrv symbols)
{
  g_autofree char *keymap_str = NULL;
  struct xkb_keymap *keymap;

  pos_vk_driver_fill_overlay_keycodes (driver, (const char * const *)symbols);
  keymap_str = pos_vk_driver_build_keymap (driver, NULL);
  keymap = xkb_keymap_new_from_string (context, keymap_str, XKB_KEYMAP_FORMAT_TEXT_V1,
                                       XKB_KEYMAP_COMPILE_NO_FLAGS);
  g_assert_nonnull (keymap);

  return keymap;
}


/* Keycodes we reserve must have the same keysyms as in a keymap without generated symbols */
static void
test_overlay_keymap_keeps_reserved_keys (void)
{
  g_autoptr (PosVkDriver) driver = g_object_new (POS_TYPE_VK_DRIVER, NULL);
  g_auto (GStrv) symbols = make_symbols (NUM_SYMBOLS);
  g_auto (GStrv) no_symbols = make_symbols (0);
  struct xkb_context *context = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  struct xkb_keymap *baseline = compile_overlay_keymap (context, driver, no_symbols);
  struct xkb_keymap *keymap = compile_overlay_keymap (context, driver, symbols);
  GHashTableIter iter;
  gpointer value;
  int last_keycode = 0, n_reserved = 0;

  for (int evdev = 0; evdev <= MAX_EVDEV; evdev++) {
    xkb_keycode_t code = evdev + 8;
    xkb_level_index_t n_levels;

    if (is_valid_for_electron_apps (evdev))
      continue;

    n_reserved++;
    n_levels = xkb_keymap_num_levels_for_key (baseline, code, 0);
    g_assert_cmpuint (xkb_keymap_num_levels_for_key (keymap, code, 0), ==, n_levels);

    for (xkb_level_index_t level = 0; level < n_levels; level++) {
      const xkb_keysym_t *syms, *baseline_syms;
      int n, baseline_n;

      n = xkb_keymap_key_get_syms_by_level (keymap, code, 0, level, &syms);
      baseline_n = xkb_keymap_key_get_syms_by_level (baseline, code, 0, level, &baseline_syms);
      g_assert_cmpint (n, ==, baseline_n);
      for (int i = 0; i < n; i++)
        g_assert_cmpuint (syms[i], ==, baseline_syms[i]);
    }
  }
  g_assert_cmpint (n_reserved, >, 0);

  /* Make sure we handed out keycodes past all reserved ones */
  g_hash_table_iter_init (&iter, driver->keycodes);
  while (g_hash_table_iter_next (&iter, NULL, &value))
    last_keycode = MAX (last_keycode, (int)((PosKeycode *)value)->keycode);
  g_assert_cmpint (last_keycode, >, KEY_NEW);
  g_assert_cmpint (last_keycode, <=, MAX_EVDEV);

  xkb_keymap_unref (baseline);
  xkb_keymap_unref (keymap);
  xkb_context_unref (context);
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/pos/vk-driver/overlay-keymap/keeps-reserved-keys",
                   test_overlay_keymap_keeps_reserved_keys);

  return g_test_run ();
}
