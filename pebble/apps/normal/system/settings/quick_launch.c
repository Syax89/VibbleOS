/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

//! This file displays the main Quick Launch menu that is found in our settings menu
//! It allows the feature to be enabled or for an action or app to be set
//! The list of targets that the user can choose from is found in quick_launch_app_menu.c
//! This file is also responsible for saving / storing the uuid of each quicklaunch app as well as
//! whether or not the quicklaunch app is enabled.

#include "quick_launch_app_menu.h"
#include "window.h"

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/assert.h>

#include <pebble/applib/app_launch_button.h>
#include <pebble/applib/app_launch_reason.h>
#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/quick_launch.h>
#include <pebble/apps/system/settings/quick_launch_setup_menu.h>
#include <pebble/apps/system_app_ids.h>
#include <pebble/graphics/ui/window_stack.h>
#include <pebble/process_management/app_install_manager.h>
#include <pebble/process_management/app_menu_data_source.h>
#include <pebble/shell/normal/quick_launch.h>
#include <pebble/shell/prefs.h>
#include <resource/resource_ids.auto.h>

#define NUM_ROWS (NUM_BUTTONS + 3) // 4 hold buttons + 2 tap buttons + touch hold

typedef enum {
  ROW_TAP_UP = 0,
  ROW_TAP_DOWN,
  ROW_HOLD_UP,
  ROW_HOLD_SELECT,
  ROW_HOLD_DOWN,
  ROW_HOLD_BACK,
  ROW_TOUCH_HOLD,
} QuickLaunchRow;

typedef struct QuickLaunchData {
  SettingsCallbacks callbacks;
  char app_names[NUM_ROWS][APP_NAME_SIZE_BYTES];
  //! Gesture whose target list was just opened; its row is selected again on return.
  QuickLaunchRow opened_gesture;
  bool has_opened_gesture;
} QuickLaunchData;

static const char *s_row_titles[NUM_ROWS] = {
  /// Shown in Quick Launch Settings as the title of the tap up button option.
  [ROW_TAP_UP] = pbl_i18n_noop("Tap Up"),
  /// Shown in Quick Launch Settings as the title of the tap down button option.
  [ROW_TAP_DOWN] = pbl_i18n_noop("Tap Down"),
  /// Shown in Quick Launch Settings as the title of the hold up button quick launch option.
  [ROW_HOLD_UP] = pbl_i18n_noop("Hold Up"),
  /// Shown in Quick Launch Settings as the title of the hold center button quick launch option.
  [ROW_HOLD_SELECT] = pbl_i18n_noop("Hold Center"),
  /// Shown in Quick Launch Settings as the title of the hold down button quick launch option.
  [ROW_HOLD_DOWN] = pbl_i18n_noop("Hold Down"),
  /// Shown in Quick Launch Settings as the title of the hold back button quick launch option.
  [ROW_HOLD_BACK] = pbl_i18n_noop("Hold Back"),
  /// Shown in Quick Launch Settings as the title of the hold on watchface option.
  [ROW_TOUCH_HOLD] = pbl_i18n_noop("Long touch"),
};

//! App bound to a gesture, or INSTALL_ID_INVALID when it has none.
static AppInstallId prv_get_gesture_app(QuickLaunchRow gesture) {
  switch (gesture) {
    case ROW_TAP_UP:
      return quick_launch_single_click_get_app(BUTTON_ID_UP);
    case ROW_TAP_DOWN:
      return quick_launch_single_click_get_app(BUTTON_ID_DOWN);
    case ROW_HOLD_UP:
      return quick_launch_get_app(BUTTON_ID_UP);
    case ROW_HOLD_SELECT:
      return quick_launch_get_app(BUTTON_ID_SELECT);
    case ROW_HOLD_DOWN:
      return quick_launch_get_app(BUTTON_ID_DOWN);
    case ROW_HOLD_BACK:
      return quick_launch_get_app(BUTTON_ID_BACK);
    case ROW_TOUCH_HOLD:
      return quick_launch_touch_hold_get_app();
  }
  return INSTALL_ID_INVALID;
}

static bool prv_gesture_has_action(QuickLaunchRow gesture) {
  const AppInstallId app_id = prv_get_gesture_app(gesture);
  return (app_id != INSTALL_ID_INVALID) && (app_id != APP_ID_QUICK_LAUNCH_NOTHING);
}

//! Gestures with an action first, in their usual order, then the empty ones.
static void prv_ordered_gestures(QuickLaunchRow *order) {
  size_t next = 0;
  for (uint16_t i = 0; i < NUM_ROWS; i++) {
    if (prv_gesture_has_action((QuickLaunchRow)i)) {
      order[next++] = (QuickLaunchRow)i;
    }
  }
  for (uint16_t i = 0; i < NUM_ROWS; i++) {
    if (!prv_gesture_has_action((QuickLaunchRow)i)) {
      order[next++] = (QuickLaunchRow)i;
    }
  }
}

static QuickLaunchRow prv_gesture_at_row(uint16_t row) {
  QuickLaunchRow order[NUM_ROWS];
  prv_ordered_gestures(order);
  PBL_ASSERTN(row < NUM_ROWS);
  return order[row];
}

static uint16_t prv_row_of_gesture(QuickLaunchRow gesture) {
  QuickLaunchRow order[NUM_ROWS];
  prv_ordered_gestures(order);
  for (uint16_t row = 0; row < NUM_ROWS; row++) {
    if (order[row] == gesture) {
      return row;
    }
  }
  return 0;
}

//! The list to open straight away: the app list if the gesture opens an app, actions otherwise.
static QuickLaunchMenuCategory prv_category_for_gesture(QuickLaunchRow gesture) {
  const AppInstallId app_id = prv_get_gesture_app(gesture);
  if ((app_id == INSTALL_ID_INVALID) || (app_id == APP_ID_QUICK_LAUNCH_NOTHING) ||
      (app_id == APP_ID_LAUNCHER_MENU)) {
    return QuickLaunchMenuCategoryActions;
  }
  AppInstallEntry entry;
  if (!app_install_get_entry_for_install_id(app_id, &entry) ||
      app_install_entry_is_quick_launch_visible_only(&entry)) {
    return QuickLaunchMenuCategoryActions;
  }
  return QuickLaunchMenuCategoryApps;
}

static void prv_get_subtitle_string(AppInstallId app_id, QuickLaunchData *data, char *buffer,
                                    uint8_t buf_len) {
  if ((app_id == INSTALL_ID_INVALID) || (app_id == APP_ID_QUICK_LAUNCH_NOTHING)) {
    /// Shown in Quick Launch Settings when no action or app is bound to the button.
    pbl_i18n_get_with_buffer(pbl_i18n_noop("No action"), buffer, buf_len);
    return;
  } else if (app_id == APP_ID_LAUNCHER_MENU) {
    /// Shown in Quick Launch Settings for the app menu action.
    pbl_i18n_get_with_buffer(pbl_i18n_noop("App list"), buffer, buf_len);
    return;
  } else {
    AppInstallEntry entry;
    if (app_install_get_entry_for_install_id(app_id, &entry)) {
      strncpy(buffer, entry.name, buf_len);
      buffer[buf_len - 1] = '\0';
      return;
    }
  }
  // if failed both, set as empty string
  buffer[0] = '\0';
}

// Filter List Callbacks
////////////////////////
static void prv_deinit_cb(SettingsCallbacks *context) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

static void prv_update_app_names(QuickLaunchData *data) {
  // Tap buttons
  prv_get_subtitle_string(quick_launch_single_click_get_app(BUTTON_ID_UP), data,
                          data->app_names[ROW_TAP_UP], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_single_click_get_app(BUTTON_ID_DOWN), data,
                          data->app_names[ROW_TAP_DOWN], APP_NAME_SIZE_BYTES);

  // Hold buttons
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_UP), data, data->app_names[ROW_HOLD_UP],
                          APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_SELECT), data,
                          data->app_names[ROW_HOLD_SELECT], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_DOWN), data,
                          data->app_names[ROW_HOLD_DOWN], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_BACK), data,
                          data->app_names[ROW_HOLD_BACK], APP_NAME_SIZE_BYTES);

  // Touch hold
  prv_get_subtitle_string(quick_launch_touch_hold_get_app(), data, data->app_names[ROW_TOUCH_HOLD],
                          APP_NAME_SIZE_BYTES);
}

static void prv_draw_row_cb(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                            uint16_t row, bool selected) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  const QuickLaunchRow gesture = prv_gesture_at_row(row);
  const char *title = pbl_i18n_get(s_row_titles[gesture], data);
  const char *subtitle = data->app_names[gesture];
  if ((gesture == ROW_TOUCH_HOLD) && !touch_is_globally_enabled()) {
    subtitle = pbl_i18n_get(pbl_i18n_noop("Turn touch on first"), data);
  }
  menu_cell_basic_draw(ctx, cell_layer, title, subtitle, nullptr);
}

static uint16_t prv_get_initial_selection_cb(SettingsCallbacks *context) {
  // If launched by quick launch, select the row of the button pressed, otherwise default to 0
  if (app_launch_reason() == APP_LAUNCH_QUICK_LAUNCH) {
    ButtonId button = app_launch_button();
    // Map button to hold gesture (quick launch is always hold/long press)
    QuickLaunchRow gesture;
    switch (button) {
      case BUTTON_ID_UP:
        gesture = ROW_HOLD_UP;
        break;
      case BUTTON_ID_SELECT:
        gesture = ROW_HOLD_SELECT;
        break;
      case BUTTON_ID_DOWN:
        gesture = ROW_HOLD_DOWN;
        break;
      case BUTTON_ID_BACK:
        gesture = ROW_HOLD_BACK;
        break;
      default:
        return 0;
    }
    return prv_row_of_gesture(gesture);
  }
  return 0;
}

static void prv_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  PBL_ASSERTN(row < NUM_ROWS);
  const QuickLaunchRow gesture = prv_gesture_at_row(row);

  ButtonId button;
  bool is_tap;
  bool is_touch_hold = false;

  switch (gesture) {
    case ROW_TAP_UP:
      button = BUTTON_ID_UP;
      is_tap = true;
      break;
    case ROW_TAP_DOWN:
      button = BUTTON_ID_DOWN;
      is_tap = true;
      break;
    case ROW_HOLD_UP:
      button = BUTTON_ID_UP;
      is_tap = false;
      break;
    case ROW_HOLD_SELECT:
      button = BUTTON_ID_SELECT;
      is_tap = false;
      break;
    case ROW_HOLD_DOWN:
      button = BUTTON_ID_DOWN;
      is_tap = false;
      break;
    case ROW_HOLD_BACK:
      button = BUTTON_ID_BACK;
      is_tap = false;
      break;
    case ROW_TOUCH_HOLD:
      if (!touch_is_globally_enabled()) {
        return;
      }
      button = BUTTON_ID_SELECT;
      is_tap = false;
      is_touch_hold = true;
      break;
    default:
      return;
  }

  QuickLaunchData *data = (QuickLaunchData *)context;
  data->opened_gesture = gesture;
  data->has_opened_gesture = true;

  quick_launch_app_menu_window_push(button, is_tap, is_touch_hold,
                                    prv_category_for_gesture(gesture), s_row_titles[gesture]);
}

static uint16_t prv_num_rows_cb(SettingsCallbacks *context) {
  return NUM_ROWS;
}

static void prv_appear(SettingsCallbacks *context) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  prv_update_app_names(data);
  // Coming back from the target list, the gesture may have moved between the
  // assigned and empty groups: keep the selection on the gesture just edited.
  if (data->has_opened_gesture) {
    data->has_opened_gesture = false;
    settings_menu_set_selected_row(SettingsMenuItemQuickLaunch,
                                   prv_row_of_gesture(data->opened_gesture));
    settings_menu_mark_dirty(SettingsMenuItemQuickLaunch);
  }
}

static Window *prv_init(void) {
  QuickLaunchData *data = app_malloc_check(sizeof(*data));
  *data = (QuickLaunchData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_draw_row_cb,
    .get_initial_selection = prv_get_initial_selection_cb,
    .select_click = prv_select_click_cb,
    .num_rows = prv_num_rows_cb,
    .appear = prv_appear,
  };

  return settings_window_create(SettingsMenuItemQuickLaunch, &data->callbacks);
}

const SettingsModuleMetadata *settings_quick_launch_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    /// Title of the Quick Actions Settings submenu in Settings
    .name = pbl_i18n_noop("Quick Actions"),
    .init = prv_init,
  };

  return &s_module_info;
}
