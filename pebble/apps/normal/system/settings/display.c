/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "display.h"

#include "backlight_color.h"
#include "content_size.h"
#include "dark_mode_menu.h"
#include "themes.h"
#include "window.h"

#include <stdio.h>
#include <string.h>

#include <pbl/drivers/als.h>
#include <pbl/i18n/i18n.h>
#include <pbl/kernel/fatal.h>
#include <pbl/util/math.h>
#include <pbl/util/misc.h>
#include <pbl/util/size.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/app_timer.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/process_state/app_state/app_state.h>
#include <pebble/resource/language_pack.h>
#include <pebble/services/clock.h>
#include <pebble/services/language_pack.h>
#include <pebble/services/light.h>
#include <pebble/shell/prefs.h>
#include <pebble/shell/system_theme.h>
#include <pebble/shell/watchface_saver.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/dialog.h>
#include <pebble/ui/dialogs/simple_dialog.h>
#include <pebble/ui/time_range_selection_window.h>
#include <pebble/ui/ui.h>
#include <resource/resource_ids.auto.h>

// Forward decl so the parent menu can push the Backlight submenu.
#ifdef CONFIG_BACKLIGHT
static void prv_backlight_submenu_push(void);
#endif

typedef struct {
  ShellLanguage language;
  uint8_t slot;
  struct pbl_i18n_catalog_info info;
} DisplayLanguageChoice;

#define NUM_LANGUAGE_CHOICES (LANGUAGE_PACK_COUNT + 2)

typedef struct SettingsDisplayData {
  SettingsCallbacks callbacks;
  DarkModeMenu dark_mode_menu;
#ifdef CONFIG_BACKLIGHT
  SettingsCallbacks motion_light_callbacks;
  TimeRangeSelectionWindowData motion_schedule_window;
  char motion_light_buffer[40];
  char motion_schedule_buffer[32];
#endif
  DisplayLanguageChoice language_choices[NUM_LANGUAGE_CHOICES];
  const char *language_labels[NUM_LANGUAGE_CHOICES];
  uint8_t language_choice_count;
} SettingsDisplayData;

#ifdef CONFIG_BACKLIGHT
typedef struct SettingsBacklightData {
  SettingsCallbacks callbacks;
#ifdef CONFIG_ALS
  char als_value_buffer[16]; // Buffer for ALS value display
#endif
  char backlight_percent_buffer[16]; // Buffer for backlight percentage display
  AppTimer *update_timer;            // Timer for live updating debug values
#ifdef CONFIG_ALS
  bool als_primed; // Whether we currently hold a pbl_als_prime() ref
#endif
} SettingsBacklightData;
#endif

static void prv_language_menu_select(OptionMenu *option_menu, int selection, void *context) {
  SettingsDisplayData *data = settings_option_menu_get_context((SettingsOptionMenuData *)context);
  if (selection < 0 || selection >= data->language_choice_count) {
    app_window_stack_remove(&option_menu->window, true /* animated */);
    return;
  }
  const DisplayLanguageChoice *choice = &data->language_choices[selection];
  if (choice->language != ShellLanguageEnglish) {
    struct pbl_i18n_catalog_info current;
    const bool valid = choice->language == ShellLanguageEmbedded
                           ? language_pack_get_embedded_info(&current)
                           : language_pack_get_info(choice->slot, &current);
    if (!valid || current.version != choice->info.version ||
        strcmp(current.locale, choice->info.locale) != 0) {
      app_window_stack_remove(&option_menu->window, true /* animated */);
      return;
    }
  }
  app_window_stack_remove(&option_menu->window, true /* animated */);
  shell_prefs_set_language(choice->language);
}

static void prv_add_language_choice(SettingsDisplayData *data, ShellLanguage language, uint8_t slot,
                                    const struct pbl_i18n_catalog_info *info,
                                    const char *literal_label) {
  const uint8_t index = data->language_choice_count++;
  DisplayLanguageChoice *choice = &data->language_choices[index];
  *choice = (DisplayLanguageChoice){
    .language = language,
    .slot = slot,
    .info = info ? *info : (struct pbl_i18n_catalog_info){},
  };
  data->language_labels[index] = info ? choice->info.name : literal_label;
}

static void prv_language_menu_push(SettingsDisplayData *data) {
  data->language_choice_count = 0;
  prv_add_language_choice(data, ShellLanguageEnglish, 0, NULL, "English");

  struct pbl_i18n_catalog_info embedded;
  const bool has_embedded = language_pack_has_embedded() &&
                            language_pack_get_embedded_info(&embedded);
  if (has_embedded) {
    prv_add_language_choice(data, ShellLanguageEmbedded, 0, &embedded, NULL);
  }
  for (uint8_t slot = 0; slot < LANGUAGE_PACK_COUNT; ++slot) {
    struct pbl_i18n_catalog_info pack;
    if (!language_pack_get_info(slot, &pack)) {
      continue;
    }
    // An older Italian pack may still be installed: offer a single Italian entry.
    if (has_embedded && language_pack_info_is_embedded(&pack)) {
      continue;
    }
    prv_add_language_choice(data, shell_language_for_pack_slot(slot), slot, &pack, NULL);
  }

  int selected = 0;
  if (!shell_prefs_get_language_english()) {
    const ShellLanguage current = shell_prefs_get_language();
    for (uint8_t i = 1; i < data->language_choice_count; ++i) {
      if (data->language_choices[i].language == current) {
        selected = i;
        break;
      }
    }
  }
  const OptionMenuCallbacks callbacks = {
    .select = prv_language_menu_select,
  };
  settings_option_menu_push(pbl_i18n_noop("Language"), OptionMenuContentType_SingleLine, selected,
                            &callbacks, data->language_choice_count, false /* icons_enabled */,
                            data->language_labels, data);
}

// Watchface Saver
/////////////////////////////

#define WATCHFACE_SAVER_NOTICE_TIMEOUT_MS 3000

typedef struct SettingsWatchfaceSaverData {
  SettingsCallbacks callbacks;
} SettingsWatchfaceSaverData;

enum SettingsWatchfaceSaverItem {
  SettingsWatchfaceSaverPauseAnimations,
  SettingsWatchfaceSaverAtLowBattery,
  NumSettingsWatchfaceSaverItems
};

static void prv_watchface_saver_notice_show(const char *text) {
  SimpleDialog *simple_dialog = simple_dialog_create("WatchfaceSaver");
  if (!simple_dialog) {
    return;
  }
  Dialog *dialog = simple_dialog_get_dialog(simple_dialog);
  dialog_set_text(dialog, pbl_i18n_get(text, dialog));
  dialog_set_icon(dialog, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_timeout(dialog, WATCHFACE_SAVER_NOTICE_TIMEOUT_MS);
  pbl_i18n_free_all(dialog);
  simple_dialog_set_fit_text(simple_dialog);
  app_simple_dialog_push(simple_dialog);
}

static void prv_watchface_saver_deinit_cb(SettingsCallbacks *context) {
  SettingsWatchfaceSaverData *data = (SettingsWatchfaceSaverData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

static void prv_watchface_saver_draw_row_cb(SettingsCallbacks *context, GContext *ctx,
                                            const Layer *cell_layer, uint16_t row, bool selected) {
  SettingsWatchfaceSaverData *data = (SettingsWatchfaceSaverData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;
  switch (row) {
    case SettingsWatchfaceSaverPauseAnimations:
      title = pbl_i18n_noop("Pause Animations");
      subtitle = shell_prefs_get_watchface_saver_pause_animations() ? pbl_i18n_noop("On")
                                                                    : pbl_i18n_noop("Off");
      break;
    case SettingsWatchfaceSaverAtLowBattery:
      title = pbl_i18n_noop("At Low Battery");
      subtitle = shell_prefs_get_watchface_saver_at_low_battery() ? pbl_i18n_noop("On")
                                                                  : pbl_i18n_noop("Off");
      break;
    default:
      pbl_panic();
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static void prv_watchface_saver_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  switch (row) {
    case SettingsWatchfaceSaverPauseAnimations: {
      const bool enable = !shell_prefs_get_watchface_saver_pause_animations();
      shell_prefs_set_watchface_saver_pause_animations(enable);
      if (enable) {
        prv_watchface_saver_notice_show(pbl_i18n_noop(
            "Works only with watchfaces that support it. They stop animating and update once a "
            "minute."));
      }
      break;
    }
    case SettingsWatchfaceSaverAtLowBattery: {
      const bool enable = !shell_prefs_get_watchface_saver_at_low_battery();
      shell_prefs_set_watchface_saver_at_low_battery(enable);
      if (enable) {
        prv_watchface_saver_notice_show(
            pbl_i18n_noop("Turns saver on at 20% battery or less, and off while charging."));
      }
      break;
    }
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
}

static uint16_t prv_watchface_saver_num_rows_cb(SettingsCallbacks *context) {
  return NumSettingsWatchfaceSaverItems;
}

static void prv_watchface_saver_submenu_push(void) {
  SettingsWatchfaceSaverData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsWatchfaceSaverData){};
  data->callbacks = (SettingsCallbacks){
    .deinit = prv_watchface_saver_deinit_cb,
    .draw_row = prv_watchface_saver_draw_row_cb,
    .select_click = prv_watchface_saver_select_click_cb,
    .num_rows = prv_watchface_saver_num_rows_cb,
  };
  Window *window = settings_window_create_with_title(
      SettingsMenuItemDisplay, pbl_i18n_noop("Watchface Saver"), &data->callbacks);
  app_window_stack_push(window, true /* animated */);
}

// Text Size
/////////////////////////////

static const char *s_text_size_names[] = {
  [SettingsContentSize_Small] = pbl_i18n_noop("Smaller"),
  [SettingsContentSize_Default] = pbl_i18n_ctx_noop("TextSize", "Default"),
  [SettingsContentSize_Large] = pbl_i18n_noop("Larger"),
};

static void prv_text_size_menu_select(OptionMenu *option_menu, int selection, void *context) {
  system_theme_set_content_size(settings_content_size_to_preferred_size(selection));
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_text_size_menu_push(SettingsDisplayData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_text_size_menu_select,
  };
  /// The option in the Settings app for choosing the text size of the system UI.
  const char *title = pbl_i18n_noop("Text Size");
  const SettingsContentSize index =
      settings_content_size_from_preferred_size(system_theme_get_content_size());
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            SettingsContentSizeCount, true /* icons_enabled */, s_text_size_names,
                            data);
}

#ifdef CONFIG_BACKLIGHT
// Intensity Settings
/////////////////////////////

static const uint32_t s_intensity_values[] = {10, 25, 50, 100};

static const char *s_intensity_labels[] = {
  pbl_i18n_noop("Low"), pbl_i18n_noop("Medium"), pbl_i18n_noop("High"), pbl_i18n_noop("Blinding")
};

#define BACKLIGHT_SCALE_GRANULARITY 5
// Normalize the result from light get brightness as it sometimes
// will round down/up by a %
static uint8_t prv_get_scaled_brightness(void) {
  return BACKLIGHT_SCALE_GRANULARITY *
         PBL_DIV_ROUND_UP(backlight_get_intensity(), BACKLIGHT_SCALE_GRANULARITY);
}

static int prv_intensity_get_selection_index() {
  const uint8_t intensity = prv_get_scaled_brightness();
  for (int i = 0; i < (int)PBL_ARRAY_SIZE(s_intensity_values); i++) {
    if (s_intensity_values[i] == intensity) {
      return i;
    }
  }
  return 0;
}

static void prv_intensity_menu_select(OptionMenu *option_menu, int selection, void *context) {
  backlight_set_intensity(s_intensity_values[selection]);
  app_window_stack_remove(&option_menu->window, true /*animated*/);
}

static void prv_intensity_menu_push(SettingsBacklightData *data) {
  const int index = prv_intensity_get_selection_index();
  const OptionMenuCallbacks callbacks = {
    .select = prv_intensity_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("INTENSITY"), pbl_i18n_noop("Intensity"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_intensity_labels), true /* icons_enabled */,
                            s_intensity_labels, data);
}
#endif // CONFIG_BACKLIGHT

#ifdef CONFIG_ORIENTATION_MANAGER
// Orientation Settings
/////////////////////////////
static const char *s_display_orientation_labels[] = {
  pbl_i18n_ctx_noop("Orientation", "Default"),
  pbl_i18n_noop("Left-Handed"),
};

static int prv_display_orientation_get_selection_index() {
  return display_orientation_is_left() ? 1 : 0;
}

static void prv_display_orientation_menu_select(OptionMenu *option_menu, int selection,
                                                void *context) {
  if (prv_display_orientation_get_selection_index() == selection) {
    // No change
    app_window_stack_remove(&option_menu->window, true /* animated */);
    return;
  }

  display_orientation_set_left(!display_orientation_is_left());
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_display_orientation_menu_push(SettingsDisplayData *data) {
  const int index = prv_display_orientation_get_selection_index();
  const OptionMenuCallbacks callbacks = {
    .select = prv_display_orientation_menu_select,
  };

  const char *title = pbl_i18n_noop("Orientation");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_display_orientation_labels), true,
                            s_display_orientation_labels, data);
}
#endif

#ifdef CONFIG_BACKLIGHT
// Timeout Settings
/////////////////////////////

static const uint32_t s_timeout_values[] = {3000, 5000, 8000};

static const char *s_timeout_labels[] = {
  pbl_i18n_noop("3 Seconds"), pbl_i18n_noop("5 Seconds"), pbl_i18n_noop("8 Seconds")
};

static int prv_timeout_get_selection_index() {
  uint32_t timeout_ms = backlight_get_timeout_ms();
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_timeout_values); i++) {
    if (s_timeout_values[i] == timeout_ms) {
      return i;
    }
  }
  return 0;
}

static void prv_timeout_menu_select(OptionMenu *option_menu, int selection, void *context) {
  backlight_set_timeout_ms(s_timeout_values[selection]);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_timeout_menu_push(SettingsBacklightData *data) {
  int index = prv_timeout_get_selection_index();
  const OptionMenuCallbacks callbacks = {
    .select = prv_timeout_menu_select,
  };
  const char *title =
      PBL_IF_RECT_ELSE(pbl_i18n_noop("LIGHT DURATION"), pbl_i18n_noop("Light duration"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_timeout_labels), true /* icons_enabled */,
                            s_timeout_labels, data);
}

// Touch Wake Settings
/////////////////////////////
#ifdef CONFIG_TOUCH
static const char *s_touch_wake_labels[] = {
  [BacklightTouchWake_DoubleTap] = pbl_i18n_noop("Double Tap"),
  [BacklightTouchWake_Tap] = pbl_i18n_noop("Tap"),
  [BacklightTouchWake_Off] = pbl_i18n_ctx_noop("TouchWake", "Off"),
};

static void prv_touch_wake_menu_select(OptionMenu *option_menu, int selection, void *context) {
  backlight_set_touch_wake((BacklightTouchWake)selection);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_touch_wake_menu_push(SettingsBacklightData *data) {
  const int index = (int)backlight_get_touch_wake();
  const OptionMenuCallbacks callbacks = {
    .select = prv_touch_wake_menu_select,
  };
  const char *title =
      PBL_IF_RECT_ELSE(pbl_i18n_noop("LIGHT ON TOUCH"), pbl_i18n_noop("Light on touch"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_touch_wake_labels), true /* icons_enabled */,
                            s_touch_wake_labels, data);
}
#endif

// Dynamic Backlight Settings
/////////////////////////////
#ifdef CONFIG_DYNAMIC_BACKLIGHT
static const char *s_dynamic_mode_labels[BacklightDynamicModeCount] = {
  [BacklightDynamicMode_Off] = pbl_i18n_ctx_noop("DynBacklight", "Off"),
  [BacklightDynamicMode_Bright] = pbl_i18n_noop("Bright"),
  [BacklightDynamicMode_Standard] = pbl_i18n_noop("Standard"),
  [BacklightDynamicMode_Dim] = pbl_i18n_noop("Dim"),
};

static void prv_dynamic_mode_menu_select(OptionMenu *option_menu, int selection, void *context) {
  light_set_dynamic_mode((BacklightDynamicMode)selection);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_dynamic_mode_menu_push(SettingsBacklightData *data) {
  const int index = (int)backlight_get_dynamic_mode();
  const OptionMenuCallbacks callbacks = {
    .select = prv_dynamic_mode_menu_select,
  };
  const char *title =
      PBL_IF_RECT_ELSE(pbl_i18n_noop("AUTO BRIGHTNESS"), pbl_i18n_noop("Auto brightness"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_dynamic_mode_labels), true /* icons_enabled */,
                            s_dynamic_mode_labels, data);
}
#endif

// Backlight Preset Settings
/////////////////////////////
static const char *s_backlight_preset_labels[BacklightPresetCount] = {
  [BacklightPreset_MaxBrightness] = pbl_i18n_noop("Max Brightness"),
  [BacklightPreset_Standard] = pbl_i18n_noop("Standard"),
  [BacklightPreset_BatterySaver] = pbl_i18n_noop("Battery Saver"),
  [BacklightPreset_Advanced] = pbl_i18n_noop("Advanced"),
};

static void prv_preset_menu_select(OptionMenu *option_menu, int selection, void *context) {
  backlight_set_preset((BacklightPreset)selection);
  if (selection != BacklightPreset_Advanced) {
    // Briefly turn the light on so the user sees the new preset's brightness.
    light_enable_interaction();
  }
  // Selecting (or leaving) Advanced adds/removes the Backlight Settings row.
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_preset_menu_push(SettingsDisplayData *data) {
  const int index = (int)backlight_get_preset();
  const OptionMenuCallbacks callbacks = {
    .select = prv_preset_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("LIGHT PRESET"), pbl_i18n_noop("Light preset"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_backlight_preset_labels), true /* icons_enabled */,
                            s_backlight_preset_labels, data);
}
#endif // CONFIG_BACKLIGHT

// Legacy App Mode Settings (Obelix only)
/////////////////////////////
#ifdef CONFIG_APP_SCALING
static const char *s_legacy_app_mode_labels[] = {
  pbl_i18n_noop("Centered"), pbl_i18n_noop("Scaled (sharp)"), pbl_i18n_noop("Scaled (smooth)")
};

static void prv_legacy_app_mode_menu_select(OptionMenu *option_menu, int selection, void *context) {
  shell_prefs_set_legacy_app_render_mode((LegacyAppRenderMode)selection);
  app_window_stack_remove(&option_menu->window, true /*animated*/);
}

static void prv_legacy_app_mode_menu_push(SettingsDisplayData *data) {
  const int index = (int)shell_prefs_get_legacy_app_render_mode();
  const OptionMenuCallbacks callbacks = {
    .select = prv_legacy_app_mode_menu_select,
  };
  const char *title = pbl_i18n_noop("Legacy app display");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_legacy_app_mode_labels), false /* icons_enabled */,
                            s_legacy_app_mode_labels, data);
}
#endif

#ifdef CONFIG_BACKLIGHT
// Backlight submenu
//////////////////////////////////////////////////////////////////////////////

enum SettingsBacklightItem {
  SettingsBacklightMode,
#ifdef CONFIG_ALS
  SettingsBacklightAmbientSensor,
#endif
#ifdef CONFIG_DYNAMIC_BACKLIGHT
  SettingsBacklightDynamicIntensity,
#endif
  SettingsBacklightIntensity,
#ifdef CONFIG_TOUCH
  SettingsBacklightTouchWake,
#endif
  SettingsBacklightTimeout,
  NumSettingsBacklightItems
};

static bool prv_backlight_item_is_visible(uint16_t item) {
  switch (item) {
    case SettingsBacklightMode:
    case SettingsBacklightTimeout:
      // Always shown, even when the backlight is off.
      return true;
#ifdef CONFIG_TOUCH
    // The wake-on-touch row is only relevant when global touch is enabled.
    // It gets hidden dynamically (not just gated at compile time) so users
    // don't see a dangling backlight option that can't do anything.
    case SettingsBacklightTouchWake:
      return backlight_is_enabled() && touch_is_globally_enabled();
#endif
    default:
      return backlight_is_enabled();
  }
}

static uint16_t prv_backlight_item_from_row(uint16_t row) {
  uint16_t visible_row = 0;
  for (uint16_t item = 0; item < NumSettingsBacklightItems; item++) {
    if (!prv_backlight_item_is_visible(item)) {
      continue;
    }
    if (visible_row == row) {
      return item;
    }
    visible_row++;
  }
  pbl_panic();
}

static void prv_backlight_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  switch (prv_backlight_item_from_row(row)) {
    case SettingsBacklightMode:
      light_toggle_enabled();
      break;
#ifdef CONFIG_TOUCH
    case SettingsBacklightTouchWake:
      prv_touch_wake_menu_push(data);
      break;
#endif
#ifdef CONFIG_ALS
    case SettingsBacklightAmbientSensor:
      light_toggle_ambient_sensor_enabled();
      break;
#endif
#ifdef CONFIG_DYNAMIC_BACKLIGHT
    case SettingsBacklightDynamicIntensity:
      prv_dynamic_mode_menu_push(data);
      break;
#endif
    case SettingsBacklightIntensity:
      prv_intensity_menu_push(data);
      break;
    case SettingsBacklightTimeout:
      prv_timeout_menu_push(data);
      break;
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
}

static void prv_backlight_draw_row_cb(SettingsCallbacks *context, GContext *ctx,
                                      const Layer *cell_layer, uint16_t row, bool selected) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;
  switch (prv_backlight_item_from_row(row)) {
    case SettingsBacklightMode:
      title = pbl_i18n_noop("Backlight");
      if (backlight_is_enabled()) {
#ifdef CONFIG_DYNAMIC_BACKLIGHT
        if (backlight_is_dynamic_intensity_enabled()) {
          uint8_t current_percent = light_get_current_brightness_percent();
          snprintf(data->backlight_percent_buffer, sizeof(data->backlight_percent_buffer),
                   pbl_i18n_get("On - %d%%", data), (int)current_percent);
          subtitle = data->backlight_percent_buffer;
        } else {
          subtitle = pbl_i18n_ctx_noop("DeviceState", "On");
        }
#else
        subtitle = pbl_i18n_ctx_noop("DeviceState", "On");
#endif
      } else {
        subtitle = pbl_i18n_ctx_noop("DeviceState", "Off");
      }
      break;
#ifdef CONFIG_TOUCH
    case SettingsBacklightTouchWake:
      title = pbl_i18n_noop("Light on touch");
      subtitle = s_touch_wake_labels[backlight_get_touch_wake()];
      break;
#endif
#ifdef CONFIG_ALS
    case SettingsBacklightAmbientSensor:
      title = pbl_i18n_noop("Light sensor");
      if (backlight_is_ambient_sensor_enabled()) {
        uint32_t als_value = light_get_ambient_gate_lux();
        snprintf(data->als_value_buffer, sizeof(data->als_value_buffer),
                 pbl_i18n_get("On · %d lux", data), (int)als_value);
        subtitle = data->als_value_buffer;
      } else {
        subtitle = pbl_i18n_ctx_noop("DeviceState", "Off");
      }
      break;
#endif
#ifdef CONFIG_DYNAMIC_BACKLIGHT
    case SettingsBacklightDynamicIntensity:
      title = pbl_i18n_noop("Auto brightness");
      subtitle = s_dynamic_mode_labels[backlight_get_dynamic_mode()];
      break;
#endif
    case SettingsBacklightIntensity:
#ifdef CONFIG_DYNAMIC_BACKLIGHT
      title = backlight_is_dynamic_intensity_enabled() ? pbl_i18n_noop("Max Intensity")
                                                       : pbl_i18n_noop("Intensity");
#else
      title = pbl_i18n_noop("Intensity");
#endif
      subtitle = s_intensity_labels[prv_intensity_get_selection_index()];
      break;
    case SettingsBacklightTimeout:
      title = pbl_i18n_noop("Light duration");
      subtitle = s_timeout_labels[prv_timeout_get_selection_index()];
      break;
    default:
      pbl_panic();
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static uint16_t prv_backlight_num_rows_cb(SettingsCallbacks *context) {
  uint16_t rows = 0;
  for (uint16_t item = 0; item < NumSettingsBacklightItems; item++) {
    if (prv_backlight_item_is_visible(item)) {
      rows++;
    }
  }
  return rows;
}

// Timer refresh while the Backlight submenu is visible — lets us live-update
// the ALS reading and the dynamic-backlight percentage subtitle.
#define UPDATE_INTERVAL_MS 500
static void prv_backlight_update_timer_cb(void *context) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
  data->update_timer = app_timer_register(UPDATE_INTERVAL_MS, prv_backlight_update_timer_cb, data);
}

static void prv_backlight_appear_cb(SettingsCallbacks *context) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  if (!data->update_timer) {
    data->update_timer =
        app_timer_register(UPDATE_INTERVAL_MS, prv_backlight_update_timer_cb, data);
  }
#ifdef CONFIG_ALS
  // Hold the ALS in continuous mode while this submenu is visible so the
  // 500 ms refresh tick doesn't pay a full integration time per read.
  if (!data->als_primed) {
    pbl_als_prime(ALS);
    data->als_primed = true;
  }
#endif
}

static void prv_backlight_hide_cb(SettingsCallbacks *context) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  if (data->update_timer) {
    app_timer_cancel(data->update_timer);
    data->update_timer = nullptr;
  }
#ifdef CONFIG_ALS
  if (data->als_primed) {
    pbl_als_release(ALS);
    data->als_primed = false;
  }
#endif
}

static void prv_backlight_deinit_cb(SettingsCallbacks *context) {
  SettingsBacklightData *data = (SettingsBacklightData *)context;
  if (data->update_timer) {
    app_timer_cancel(data->update_timer);
    data->update_timer = nullptr;
  }
#ifdef CONFIG_ALS
  if (data->als_primed) {
    pbl_als_release(ALS);
    data->als_primed = false;
  }
#endif
  pbl_i18n_free_all(data);
  app_free(data);
}

static void prv_backlight_submenu_push(void) {
  SettingsBacklightData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsBacklightData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_backlight_deinit_cb,
    .draw_row = prv_backlight_draw_row_cb,
    .select_click = prv_backlight_select_click_cb,
    .num_rows = prv_backlight_num_rows_cb,
    .appear = prv_backlight_appear_cb,
    .hide = prv_backlight_hide_cb,
  };

  const char *title = pbl_i18n_noop("Light settings");
  Window *window =
      settings_window_create_with_title(SettingsMenuItemDisplay, title, &data->callbacks);
  app_window_stack_push(window, true /* animated */);
}
#endif // CONFIG_BACKLIGHT

#if defined(CONFIG_BACKLIGHT) && defined(CONFIG_SENSOR_ACCEL)
// Motion light settings
/////////////////////////////

enum SettingsMotionLightItem {
  SettingsMotionLightEnabled,
  SettingsMotionLightNightOff,
  SettingsMotionLightTimes,
  NumSettingsMotionLightItems
};

static void prv_motion_schedule_format(const BacklightMotionSchedule *schedule, char *buf,
                                       size_t buf_size) {
  if (!buf || buf_size == 0U) {
    return;
  }
  buf[0] = '\0';
  if (!schedule) {
    return;
  }
  clock_format_time(buf, (uint8_t)buf_size, schedule->from_hour, schedule->from_minute, true);
  if (strlen(buf) + 3U < buf_size) {
    strcat(buf, " - ");
  }
  const size_t len = strlen(buf);
  clock_format_time(buf + len, (uint8_t)(buf_size - len), schedule->to_hour,
                    schedule->to_minute, true);
}

static void prv_motion_schedule_short_format(const BacklightMotionSchedule *schedule, char *buf,
                                             size_t buf_size) {
  if (!buf || buf_size == 0U) {
    return;
  }
  buf[0] = '\0';
  if (!schedule) {
    return;
  }
  if (schedule->from_minute == 0U && schedule->to_minute == 0U) {
    snprintf(buf, buf_size, "%02u-%02u", (unsigned)schedule->from_hour,
             (unsigned)schedule->to_hour);
  } else {
    snprintf(buf, buf_size, "%02u:%02u-%02u:%02u", (unsigned)schedule->from_hour,
             (unsigned)schedule->from_minute, (unsigned)schedule->to_hour,
             (unsigned)schedule->to_minute);
  }
}

static const char *prv_motion_light_summary(SettingsDisplayData *data) {
  if (!backlight_is_motion_enabled()) {
    return pbl_i18n_ctx_noop("DeviceState", "Off");
  }
  if (!backlight_is_enabled()) {
    return pbl_i18n_noop("On · light off");
  }
  if (!backlight_motion_schedule_is_enabled()) {
    return pbl_i18n_ctx_noop("DeviceState", "On");
  }
  BacklightMotionSchedule schedule;
  backlight_get_motion_schedule(&schedule);
  prv_motion_schedule_short_format(&schedule, data->motion_schedule_buffer,
                                   sizeof(data->motion_schedule_buffer));
  snprintf(data->motion_light_buffer, sizeof(data->motion_light_buffer),
           pbl_i18n_get("On · no %s", data), data->motion_schedule_buffer);
  return data->motion_light_buffer;
}

static void prv_motion_schedule_complete(TimeRangeSelectionWindowData *window, void *context) {
  (void)context;
  BacklightMotionSchedule schedule = {
    .from_hour = window->from.hour,
    .from_minute = window->from.minute,
    .to_hour = window->to.hour,
    .to_minute = window->to.minute,
  };
  if (schedule.from_hour == schedule.to_hour && schedule.from_minute == schedule.to_minute) {
    if ((schedule.to_minute = (schedule.to_minute + 1) % 60) == 0) {
      schedule.to_hour = (schedule.to_hour + 1) % 24;
    }
  }
  backlight_set_motion_schedule(&schedule);
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
  app_window_stack_remove(&window->window, true);
}

static void prv_motion_schedule_push(SettingsDisplayData *data) {
  BacklightMotionSchedule schedule;
  backlight_get_motion_schedule(&schedule);
  TimeRangeSelectionWindowData *schedule_window = &data->motion_schedule_window;
  time_range_selection_window_init_with_labels(
      schedule_window, shell_prefs_get_theme_highlight_color(), prv_motion_schedule_complete,
      data, pbl_i18n_noop("Night off"), pbl_i18n_noop("From"), pbl_i18n_noop("To"));
  schedule_window->from.hour = schedule.from_hour;
  schedule_window->from.minute = schedule.from_minute;
  schedule_window->to.hour = schedule.to_hour;
  schedule_window->to.minute = schedule.to_minute;
  app_window_stack_push(&schedule_window->window, true);
}

static bool prv_motion_light_item_is_visible(uint16_t item) {
  if (item == SettingsMotionLightEnabled) {
    return true;
  }
  return backlight_is_motion_enabled();
}

static uint16_t prv_motion_light_item_from_row(uint16_t row) {
  uint16_t visible_row = 0;
  for (uint16_t item = 0; item < NumSettingsMotionLightItems; item++) {
    if (!prv_motion_light_item_is_visible(item)) {
      continue;
    }
    if (visible_row == row) {
      return item;
    }
    visible_row++;
  }
  pbl_panic();
}

static void prv_motion_light_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  SettingsDisplayData *data =
      PBL_CONTAINER_OF(context, SettingsDisplayData, motion_light_callbacks);
  switch (prv_motion_light_item_from_row(row)) {
    case SettingsMotionLightEnabled:
      backlight_set_motion_enabled(!backlight_is_motion_enabled());
      break;
    case SettingsMotionLightNightOff:
      backlight_set_motion_schedule_enabled(!backlight_motion_schedule_is_enabled());
      break;
    case SettingsMotionLightTimes:
      prv_motion_schedule_push(data);
      return;
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
}

static void prv_motion_light_draw_row_cb(SettingsCallbacks *context, GContext *ctx,
                                         const Layer *cell_layer, uint16_t row, bool selected) {
  SettingsDisplayData *data =
      PBL_CONTAINER_OF(context, SettingsDisplayData, motion_light_callbacks);
  const char *title = nullptr;
  const char *subtitle = nullptr;
  switch (prv_motion_light_item_from_row(row)) {
    case SettingsMotionLightEnabled:
      title = pbl_i18n_noop("Wake on motion");
      if (!backlight_is_motion_enabled()) {
        subtitle = pbl_i18n_noop("Off");
      } else if (!backlight_is_enabled()) {
        subtitle = pbl_i18n_noop("On · light off");
      } else {
        subtitle = pbl_i18n_noop("On");
      }
      break;
    case SettingsMotionLightNightOff:
      title = pbl_i18n_noop("Night off");
      subtitle = backlight_motion_schedule_is_enabled() ? pbl_i18n_noop("On")
                                                        : pbl_i18n_noop("Off");
      break;
    case SettingsMotionLightTimes: {
      BacklightMotionSchedule schedule;
      backlight_get_motion_schedule(&schedule);
      prv_motion_schedule_format(&schedule, data->motion_schedule_buffer,
                                 sizeof(data->motion_schedule_buffer));
      title = pbl_i18n_noop("Night hours");
      subtitle = data->motion_schedule_buffer;
      break;
    }
    default:
      pbl_panic();
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static uint16_t prv_motion_light_num_rows_cb(SettingsCallbacks *context) {
  uint16_t rows = 0;
  for (uint16_t item = 0; item < NumSettingsMotionLightItems; item++) {
    if (prv_motion_light_item_is_visible(item)) {
      rows++;
    }
  }
  return rows;
}

static void prv_motion_light_submenu_push(SettingsDisplayData *data) {
  Window *window = settings_window_create_with_title(SettingsMenuItemDisplay,
                                                     pbl_i18n_noop("Wake on motion"),
                                                     &data->motion_light_callbacks);
  app_window_stack_push(window, true /* animated */);
}
#endif // CONFIG_BACKLIGHT && CONFIG_SENSOR_ACCEL

// Display top-level menu
//////////////////////////////////////////////////////////////////////////////

enum SettingsDisplayItem {
#ifdef CONFIG_BACKLIGHT
  SettingsDisplayBacklight,
#if defined(CONFIG_BACKLIGHT) && defined(CONFIG_SENSOR_ACCEL)
  SettingsDisplayMotionLight,
#endif
  SettingsDisplayBacklightSettings,
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
  SettingsDisplayBacklightColor,
#endif
#endif
#ifdef CONFIG_ORIENTATION_MANAGER
  SettingsDisplayOrientation,
#endif
  SettingsDisplayTextSize,
  SettingsDisplayLanguage,
  SettingsDisplayWatchfaceSaver,
#ifdef CONFIG_APP_SCALING
  SettingsDisplayLegacyAppMode,
#endif
  SettingsDisplayDarkMode,
  SettingsDisplayDarkModeSchedule,
  SettingsDisplayAccentColor,
  NumSettingsDisplayItems
};

static bool prv_display_item_is_visible(uint16_t item) {
#ifdef CONFIG_BACKLIGHT
  // The full backlight submenu only shows for the Advanced backlight mode;
  // the presets cover everything it contains.
  if (item == SettingsDisplayBacklightSettings) {
    return backlight_get_preset() == BacklightPreset_Advanced;
  }
#endif
  if (item == SettingsDisplayDarkModeSchedule) {
    return shell_prefs_get_dark_mode() == DarkModeScheduled;
  }
  if (item == SettingsDisplayAccentColor) {
    return PBL_IF_COLOR_ELSE(true, false);
  }
  return true;
}

static uint16_t prv_display_item_from_row(uint16_t row) {
  uint16_t visible_row = 0;
  for (uint16_t item = 0; item < NumSettingsDisplayItems; item++) {
    if (!prv_display_item_is_visible(item)) {
      continue;
    }
    if (visible_row == row) {
      return item;
    }
    visible_row++;
  }
  pbl_panic();
}

static void prv_display_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  SettingsDisplayData *data = (SettingsDisplayData *)context;
  switch (prv_display_item_from_row(row)) {
#ifdef CONFIG_BACKLIGHT
    case SettingsDisplayBacklight:
      prv_preset_menu_push(data);
      break;
#if defined(CONFIG_BACKLIGHT) && defined(CONFIG_SENSOR_ACCEL)
    case SettingsDisplayMotionLight:
      prv_motion_light_submenu_push(data);
      break;
#endif
    case SettingsDisplayBacklightSettings:
      prv_backlight_submenu_push();
      break;
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
    case SettingsDisplayBacklightColor:
      settings_backlight_color_push();
      break;
#endif
#endif
#ifdef CONFIG_ORIENTATION_MANAGER
    case SettingsDisplayOrientation:
      prv_display_orientation_menu_push(data);
      break;
#endif
    case SettingsDisplayTextSize:
      prv_text_size_menu_push(data);
      break;
    case SettingsDisplayLanguage:
      prv_language_menu_push(data);
      break;
    case SettingsDisplayWatchfaceSaver:
      if (watchface_saver_has_compatible_watchface()) {
        prv_watchface_saver_submenu_push();
      }
      break;
#ifdef CONFIG_APP_SCALING
    case SettingsDisplayLegacyAppMode:
      prv_legacy_app_mode_menu_push(data);
      break;
#endif
    case SettingsDisplayDarkMode:
      dark_mode_menu_push(&data->dark_mode_menu);
      break;
    case SettingsDisplayDarkModeSchedule:
      dark_mode_menu_schedule_push(&data->dark_mode_menu);
      break;
    case SettingsDisplayAccentColor:
      settings_themes_color_menu_push();
      break;
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemDisplay);
  settings_menu_mark_dirty(SettingsMenuItemDisplay);
}

static void prv_display_draw_row_cb(SettingsCallbacks *context, GContext *ctx,
                                    const Layer *cell_layer, uint16_t row, bool selected) {
  SettingsDisplayData *data = (SettingsDisplayData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;
  char time_buf[32];
  switch (prv_display_item_from_row(row)) {
#ifdef CONFIG_BACKLIGHT
    case SettingsDisplayBacklight:
      title = pbl_i18n_noop("Light preset");
      subtitle = backlight_is_enabled() ? s_backlight_preset_labels[backlight_get_preset()]
                                        : pbl_i18n_ctx_noop("DeviceState", "Off");
      break;
#if defined(CONFIG_BACKLIGHT) && defined(CONFIG_SENSOR_ACCEL)
    case SettingsDisplayMotionLight:
      title = pbl_i18n_noop("Wake on motion");
      subtitle = prv_motion_light_summary(data);
      break;
#endif
    case SettingsDisplayBacklightSettings:
      title = pbl_i18n_noop("Light settings");
      break;
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
    case SettingsDisplayBacklightColor:
      title = pbl_i18n_noop("Backlight Color");
      break;
#endif
#endif
#ifdef CONFIG_ORIENTATION_MANAGER
    case SettingsDisplayOrientation:
      title = pbl_i18n_noop("Orientation");
      subtitle = s_display_orientation_labels[prv_display_orientation_get_selection_index()];
      break;
#endif
    case SettingsDisplayTextSize: {
      /// String within Settings->Display that describes the text font size
      title = pbl_i18n_noop("Text Size");
      const SettingsContentSize index =
          settings_content_size_from_preferred_size(system_theme_get_content_size());
      subtitle = (index < SettingsContentSizeCount) ? s_text_size_names[index] : "";
      break;
    }
    case SettingsDisplayLanguage:
      title = pbl_i18n_noop("Language");
      subtitle = pbl_i18n_get_lang_name();
      break;
    case SettingsDisplayWatchfaceSaver:
      title = pbl_i18n_noop("Watchface Saver");
      subtitle = watchface_saver_has_compatible_watchface()
                     ? nullptr
                     : pbl_i18n_noop("No compatible watchface");
      break;
#ifdef CONFIG_APP_SCALING
    case SettingsDisplayLegacyAppMode:
      title = pbl_i18n_noop("Legacy apps");
      subtitle = s_legacy_app_mode_labels[shell_prefs_get_legacy_app_render_mode()];
      break;
#endif
    case SettingsDisplayDarkMode:
      title = pbl_i18n_noop("Dark Mode");
      subtitle = dark_mode_menu_get_mode_label();
      break;
    case SettingsDisplayDarkModeSchedule:
      title = pbl_i18n_noop("Set times");
      dark_mode_menu_format_schedule(time_buf, sizeof(time_buf));
      subtitle = time_buf;
      break;
    case SettingsDisplayAccentColor:
      title = pbl_i18n_noop("Accent colour");
      subtitle = settings_themes_get_color_label();
      break;
    default:
      pbl_panic();
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static uint16_t prv_display_num_rows_cb(SettingsCallbacks *context) {
  uint16_t rows = 0;
  for (uint16_t item = 0; item < NumSettingsDisplayItems; item++) {
    if (prv_display_item_is_visible(item)) {
      rows++;
    }
  }
  return rows;
}

static void prv_display_deinit_cb(SettingsCallbacks *context) {
  SettingsDisplayData *data = (SettingsDisplayData *)context;
  dark_mode_menu_deinit(&data->dark_mode_menu);
#ifdef CONFIG_BACKLIGHT
  time_range_selection_window_deinit(&data->motion_schedule_window);
#endif
  pbl_i18n_free_all(data);
  app_free(data);
}

static Window *prv_init(void) {
  SettingsDisplayData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsDisplayData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_display_deinit_cb,
    .draw_row = prv_display_draw_row_cb,
    .select_click = prv_display_select_click_cb,
    .num_rows = prv_display_num_rows_cb,
  };
#if defined(CONFIG_BACKLIGHT) && defined(CONFIG_SENSOR_ACCEL)
  data->motion_light_callbacks = (SettingsCallbacks){
    .draw_row = prv_motion_light_draw_row_cb,
    .select_click = prv_motion_light_select_click_cb,
    .num_rows = prv_motion_light_num_rows_cb,
  };
#endif
  dark_mode_menu_init(&data->dark_mode_menu, SettingsMenuItemDisplay,
                      shell_prefs_get_theme_highlight_color);

  return settings_window_create(SettingsMenuItemDisplay, &data->callbacks);
}

const SettingsModuleMetadata *settings_display_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    .name = pbl_i18n_noop("Display"),
    .init = prv_init,
  };

  return &s_module_info;
}
