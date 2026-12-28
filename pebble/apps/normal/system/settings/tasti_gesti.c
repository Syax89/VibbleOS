/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include "tasti_gesti.h"

#include "button_lock_settings.h"
#include "window.h"

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/fatal.h>
#include <pbl/util/size.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>

typedef struct SettingsTastiGestiData {
  SettingsCallbacks callbacks;
} SettingsTastiGestiData;

#ifdef CONFIG_ACCEL_SENSITIVITY
static const uint8_t s_motion_sensitivity_values[] = {10, 25, 40, 55, 70, 85, 100};

static const char *s_motion_sensitivity_labels[] = {
  pbl_i18n_noop("Very Low"), pbl_i18n_noop("Low"),         pbl_i18n_noop("Medium-Low"),
  pbl_i18n_noop("Medium"),   pbl_i18n_noop("Medium-High"), pbl_i18n_noop("High"),
  pbl_i18n_noop("Very High")
};

static int prv_motion_sensitivity_get_selection_index(void) {
  const uint8_t sensitivity = shell_prefs_get_motion_sensitivity();

  // Find closest match
  for (int i = 0; i < (int)PBL_ARRAY_SIZE(s_motion_sensitivity_values); i++) {
    if (sensitivity <= s_motion_sensitivity_values[i]) {
      return i;
    }
  }
  return PBL_ARRAY_SIZE(s_motion_sensitivity_values) - 1;
}

static void prv_motion_sensitivity_menu_select(OptionMenu *option_menu, int selection,
                                               void *context) {
  shell_prefs_set_motion_sensitivity(s_motion_sensitivity_values[selection]);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_motion_sensitivity_menu_push(SettingsTastiGestiData *data) {
  int index = prv_motion_sensitivity_get_selection_index();
  const OptionMenuCallbacks callbacks = {
    .select = prv_motion_sensitivity_menu_select,
  };
  const char *title = pbl_i18n_noop("Shake sensitivity");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_motion_sensitivity_labels), true /* icons_enabled */,
                            s_motion_sensitivity_labels, data);
}
#endif

enum SettingsTastiGestiItem {
  SettingsTastiGestiQuickLaunch = 0,
  SettingsTastiGestiButtonLock,
#ifdef CONFIG_TOUCH
  SettingsTastiGestiTouch,
  SettingsTastiGestiTouchNavMenus,
#ifdef CONFIG_HAPTICS
  SettingsTastiGestiTouchHaptics,
#endif
#endif
#ifdef CONFIG_ACCEL_SENSITIVITY
  SettingsTastiGestiMotionSensitivity,
#endif
  NumSettingsTastiGestiItems,
};

static void prv_reload(void) {
  settings_menu_reload_data(SettingsMenuItemButtonsGestures);
  settings_menu_mark_dirty(SettingsMenuItemButtonsGestures);
}

static void prv_draw_row_cb(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                            uint16_t row, bool selected) {
  SettingsTastiGestiData *data = (SettingsTastiGestiData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;

  switch (row) {
    case SettingsTastiGestiQuickLaunch:
      title = settings_menu_get_submodule_info(SettingsMenuItemQuickLaunch)->name;
      break;
    case SettingsTastiGestiButtonLock:
      title = pbl_i18n_noop("Button lock");
      subtitle = settings_button_lock_get_hold_label();
      break;
#ifdef CONFIG_TOUCH
    case SettingsTastiGestiTouch:
      title = pbl_i18n_noop("Touchscreen");
      subtitle = touch_is_globally_enabled() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      break;
    case SettingsTastiGestiTouchNavMenus:
      title = pbl_i18n_noop("Touch gestures");
      if (!touch_is_globally_enabled()) {
        subtitle = pbl_i18n_noop("Turn touch on first");
      } else {
        subtitle = touch_navigation_menu_is_enabled() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      }
      break;
#ifdef CONFIG_HAPTICS
    case SettingsTastiGestiTouchHaptics:
      title = pbl_i18n_noop("Touch Haptics");
      if (!touch_is_globally_enabled()) {
        subtitle = pbl_i18n_noop("Turn touch on first");
      } else {
        subtitle = touch_haptics_is_enabled() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      }
      break;
#endif
#endif
#ifdef CONFIG_ACCEL_SENSITIVITY
    case SettingsTastiGestiMotionSensitivity:
      title = pbl_i18n_noop("Shake sensitivity");
#ifdef CONFIG_VIBBLE_POWER_EXPERIMENTS
      // With the wrist-tilt detector, the light does not use the shake threshold.
      subtitle = pbl_i18n_noop("Not for the light");
#else
      subtitle = s_motion_sensitivity_labels[prv_motion_sensitivity_get_selection_index()];
#endif
      break;
#endif
    default:
      pbl_panic();
  }

  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static void prv_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  switch (row) {
    case SettingsTastiGestiQuickLaunch:
      settings_menu_push(SettingsMenuItemQuickLaunch);
      break;
    case SettingsTastiGestiButtonLock:
      settings_button_lock_submenu_push();
      break;
#ifdef CONFIG_TOUCH
    case SettingsTastiGestiTouch:
      touch_set_globally_enabled(!touch_is_globally_enabled());
      break;
    case SettingsTastiGestiTouchNavMenus:
      if (!touch_is_globally_enabled()) {
        break;
      }
      touch_set_navigation_menu_enabled(!touch_navigation_menu_is_enabled());
      break;
#ifdef CONFIG_HAPTICS
    case SettingsTastiGestiTouchHaptics:
      if (!touch_is_globally_enabled()) {
        break;
      }
      touch_set_haptics_enabled(!touch_haptics_is_enabled());
      break;
#endif
#endif
#ifdef CONFIG_ACCEL_SENSITIVITY
    case SettingsTastiGestiMotionSensitivity:
      prv_motion_sensitivity_menu_push((SettingsTastiGestiData *)context);
      break;
#endif
    default:
      pbl_panic();
  }
  prv_reload();
}

static uint16_t prv_num_rows_cb(SettingsCallbacks *context) {
  return NumSettingsTastiGestiItems;
}

static void prv_deinit_cb(SettingsCallbacks *context) {
  SettingsTastiGestiData *data = (SettingsTastiGestiData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

static Window *prv_init(void) {
  SettingsTastiGestiData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsTastiGestiData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_draw_row_cb,
    .select_click = prv_select_click_cb,
    .num_rows = prv_num_rows_cb,
  };

  return settings_window_create(SettingsMenuItemButtonsGestures, &data->callbacks);
}

const SettingsModuleMetadata *settings_tasti_gesti_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    .name = pbl_i18n_noop("Buttons & Gestures"),
    .init = prv_init,
  };

  return &s_module_info;
}
