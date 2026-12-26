/* SPDX-FileCopyrightText: 2025 Elad Dvash */
/* SPDX-License-Identifier: Apache-2.0 */

#include "themes.h"

#include <pbl/i18n/i18n.h>
#include <pbl/logging/logging.h>
#include <pbl/util/size.h>

#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/option_menu_window.h>

#define DEFAULT_THEME_HIGHLIGHT_COLOR GColorVividCerulean

typedef struct ColorDefinition {
  const char *name;
  const GColor color;
} ColorDefinition;

static const ColorDefinition s_color_definitions[11] = {
  {"Default", GColorClear},
  {"Red", GColorSunsetOrange},
  {"Orange", GColorChromeYellow},
  {"Yellow", GColorYellow},
  {"Green", GColorGreen},
  {"Cyan", GColorCyan},
  {"Light Blue", GColorVividCerulean},
  {"Periwinkle", GColorBabyBlueEyes},
  {"Purple", GColorLavenderIndigo},
  {"Magenta", GColorShockingPink},
  {"Pink", GColorBrilliantRose},
};
static const char *color_names[PBL_ARRAY_SIZE(s_color_definitions)];
static bool color_names_initialized = false;

static const char **prv_get_color_names(void) {
  if (!color_names_initialized) {
    for (size_t i = 0; i < PBL_ARRAY_SIZE(s_color_definitions); i++) {
      color_names[i] = (char *)s_color_definitions[i].name;
    }
    color_names_initialized = true;
  }
  return color_names;
}

static int prv_color_to_index(GColor color, GColor default_color) {
  if (color.argb == GColorClear.argb || color.argb == default_color.argb) {
    return 0;
  }
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_color_definitions); i++) {
    GColor selected_color = s_color_definitions[i].color;
    if ((uint8_t)(color.argb) == (uint8_t)(selected_color.argb)) {
      return i;
    }
  }
  return -1;
}

const char *settings_themes_get_color_label(void) {
  int idx =
      prv_color_to_index(shell_prefs_get_theme_highlight_color(), DEFAULT_THEME_HIGHLIGHT_COLOR);
  return s_color_definitions[idx < 0 ? 0 : idx].name;
}

static void prv_color_menu_select(OptionMenu *option_menu, int selection, void *context) {
  GColor color;
  if (selection == 0) {
    /* Default option selected -> restore default color. */
    color = DEFAULT_THEME_HIGHLIGHT_COLOR;
  } else {
    color = s_color_definitions[selection].color;
  }

  /* Set the theme highlight color */
  shell_prefs_set_theme_highlight_color(color);
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);

  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_option_menu_selection_will_change(OptionMenu *option_menu, uint16_t new_row,
                                                  uint16_t old_row, void *context) {
  if (new_row == old_row) {
    return;
  }
  GColor color = s_color_definitions[new_row].color;
  if (color.argb != GColorClear.argb) {
    option_menu_set_highlight_colors(option_menu, color, gcolor_legible_over(color));
  } else {
    option_menu_set_highlight_colors(option_menu, DEFAULT_THEME_HIGHLIGHT_COLOR,
                                     gcolor_legible_over(DEFAULT_THEME_HIGHLIGHT_COLOR));
  }
}

void settings_themes_color_menu_push(void) {
  const char *title = pbl_i18n_noop("Accent colour");
  int selected =
      prv_color_to_index(shell_prefs_get_theme_highlight_color(), DEFAULT_THEME_HIGHLIGHT_COLOR);
  const char **names = prv_get_color_names();
  const OptionMenuCallbacks callbacks = {
    .select = prv_color_menu_select,
    .selection_will_change = prv_option_menu_selection_will_change,
  };
  if (selected < 0) {
    // Invalid color stored - fall back to default instead of crashing
    // This can happen if an invalid color was synced from the phone
    PBL_LOG_WRN("Invalid menu color, using default");
    selected = 0;
  }
  OptionMenu *const option_menu = settings_option_menu_push(
      title, OptionMenuContentType_SingleLine, selected, &callbacks,
      PBL_ARRAY_SIZE(s_color_definitions), true /* icons_enabled */, names, nullptr);

  if (option_menu) {
    if (selected == 0) {
      option_menu_set_highlight_colors(option_menu, DEFAULT_THEME_HIGHLIGHT_COLOR,
                                       gcolor_legible_over(DEFAULT_THEME_HIGHLIGHT_COLOR));
    } else {
      option_menu_set_highlight_colors(option_menu, s_color_definitions[selected].color,
                                       gcolor_legible_over(s_color_definitions[selected].color));
    }
  }
}
