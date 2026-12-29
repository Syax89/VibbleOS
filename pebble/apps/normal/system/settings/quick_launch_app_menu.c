/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

//! This file generates the menu that lets the user pick a Quick Launch target
//! within one category, either an action or an app.

#include "quick_launch_app_menu.h"

#include <pbl/i18n/i18n.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/apps/system/settings/quick_launch.h>
#include <pebble/apps/system/settings/quick_launch_setup_menu.h>
#include <pebble/apps/system/timeline/timeline.h>
#include <pebble/apps/system/toggle/button_lock_toggle.h>
#include <pebble/apps/system_app_ids.h>
#include <pebble/process_management/app_install_manager.h>
#include <pebble/process_management/app_menu_data_source.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/option_menu_window.h>

typedef struct {
  AppMenuDataSource data_source;
  ButtonId button;
  bool is_tap;
  bool is_touch_hold;
  QuickLaunchMenuCategory category;
  const char *gesture_title;
  OptionMenu *option_menu;
} QuickLaunchAppMenuData;

//! Row 0 of both categories un-assigns the button; the data source starts after it.
#define NUM_CUSTOM_CELLS 1

//! Whether the app menu action is offered in this list, right after row 0.
static bool prv_has_launcher_menu_row(const QuickLaunchAppMenuData *data) {
  return data->is_touch_hold && (data->category == QuickLaunchMenuCategoryActions);
}

static uint16_t prv_custom_cells(const QuickLaunchAppMenuData *data) {
  return NUM_CUSTOM_CELLS + (prv_has_launcher_menu_row(data) ? 1 : 0);
}

static AppInstallId prv_get_app(const QuickLaunchAppMenuData *data) {
  AppInstallId app_id;
  if (data->is_touch_hold) {
    app_id = quick_launch_touch_hold_get_app();
  } else {
    app_id = data->is_tap ? quick_launch_single_click_get_app(data->button)
                          : quick_launch_get_app(data->button);
  }
  // The inert "Nothing" action is no longer offered; an old binding counts as no action.
  return (app_id == APP_ID_QUICK_LAUNCH_NOTHING) ? INSTALL_ID_INVALID : app_id;
}

static void prv_set_app(const QuickLaunchAppMenuData *data, AppInstallId app_id) {
  if (data->is_touch_hold) {
    quick_launch_touch_hold_set_app(app_id);
  } else if (data->is_tap) {
    quick_launch_single_click_set_app(data->button, app_id);
  } else {
    quick_launch_set_app(data->button, app_id);
  }
}

static void prv_set_enabled(const QuickLaunchAppMenuData *data, bool enabled) {
  if (data->is_touch_hold) {
    quick_launch_touch_hold_set_enabled(enabled);
  } else if (data->is_tap) {
    quick_launch_single_click_set_enabled(data->button, enabled);
  } else {
    quick_launch_set_enabled(data->button, enabled);
  }
}

//! Last row, which switches to the other category of targets.
static uint16_t prv_switch_row(QuickLaunchAppMenuData *data) {
  return prv_custom_cells(data) + app_menu_data_source_get_count(&data->data_source);
}

//! Row 0 when nothing is bound, the matching entry when it is in this category, and no
//! selection at all when the button is bound to something in the other category.
static int prv_choice(const QuickLaunchAppMenuData *data, AppInstallId install_id,
                      uint16_t app_index) {
  if (install_id == INSTALL_ID_INVALID) {
    return 0;
  }
  if (prv_has_launcher_menu_row(data) && (install_id == APP_ID_LAUNCHER_MENU)) {
    return NUM_CUSTOM_CELLS;
  }
  if (app_index == MENU_INDEX_NOT_FOUND) {
    return OPTION_MENU_CHOICE_NONE;
  }
  return (int)app_index + prv_custom_cells(data);
}

/* Callback Functions */

static bool prv_app_filter_callback(struct AppMenuDataSource *source, AppInstallEntry *entry) {
  QuickLaunchAppMenuData *data = (QuickLaunchAppMenuData *)source->callback_context;
  const Uuid timeline_future_uuid = TIMELINE_UUID_INIT;
  const Uuid timeline_past_uuid = TIMELINE_PAST_UUID_INIT;
  const Uuid timeline_full_uuid = TIMELINE_FULL_UUID_INIT;

  if (app_install_entry_is_watchface(entry)) {
    return false; // Skip watchfaces
  }
  if (entry->install_id == APP_ID_QUICK_LAUNCH_NOTHING) {
    return false; // Row 0 ("No action") already turns the gesture off.
  }

  // Quick launch visible only entries are the actions, everything else is an app.
  const bool is_action = app_install_entry_is_quick_launch_visible_only(entry);
  if (data->category == QuickLaunchMenuCategoryActions) {
    if (!is_action) {
      return false;
    }
  } else if (is_action || app_install_entry_is_hidden(entry)) {
    return false;
  }

  // For tap buttons, filter Timeline apps based on button
  if (data->is_tap) {
    // A single tap is too easy to trigger by accident to release the lock.
    const Uuid button_lock_uuid = BUTTON_LOCK_TOGGLE_UUID;
    if (uuid_equal(&entry->uuid, &button_lock_uuid)) {
      return false;
    }
    if (data->button == BUTTON_ID_UP) {
      // Tap Up: Only show Timeline Past, hide Timeline Future and Timeline Full
      if (uuid_equal(&entry->uuid, &timeline_future_uuid)) {
        return false;
      }
      if (uuid_equal(&entry->uuid, &timeline_full_uuid)) {
        return false;
      }
    } else if (data->button == BUTTON_ID_DOWN) {
      // Tap Down: Only show Timeline Future, hide Timeline Past and Timeline Full
      if (uuid_equal(&entry->uuid, &timeline_past_uuid)) {
        return false;
      }
      if (uuid_equal(&entry->uuid, &timeline_full_uuid)) {
        return false;
      }
    }
  }

  return true;
}

static uint16_t prv_menu_get_num_rows(OptionMenu *option_menu, void *context) {
  QuickLaunchAppMenuData *data = context;
  return app_menu_data_source_get_count(&data->data_source) + prv_custom_cells(data) +
         1 /* switch-category row */;
}

static void prv_menu_draw_row(OptionMenu *option_menu, GContext *ctx, const Layer *cell_layer,
                              const GRect *text_frame, uint32_t row, bool selected, void *context) {
  QuickLaunchAppMenuData *data = context;
  const char *text;
  if (row == 0) {
    if (data->is_touch_hold) {
      /// Shown in Quick Actions for the touch hold gesture when no action is bound.
      text = pbl_i18n_get(pbl_i18n_noop("No action"), data);
    } else {
      /// Shown in Quick Launch Settings when no action or app is bound to the button.
      text = pbl_i18n_get(pbl_i18n_noop("No action"), data);
    }
  } else if (prv_has_launcher_menu_row(data) && (row == NUM_CUSTOM_CELLS)) {
    /// Shown in Quick Launch Settings for the app menu action.
    text = pbl_i18n_get(pbl_i18n_noop("App list"), data);
  } else if (row == prv_switch_row(data)) {
    if (data->category == QuickLaunchMenuCategoryActions) {
      /// Last row in the Quick Actions action list, opening the app list instead.
      text = pbl_i18n_get(pbl_i18n_noop("Choose an app…"), data);
    } else {
      /// Last row in the Quick Actions app list, opening the action list instead.
      text = pbl_i18n_get(pbl_i18n_noop("Choose an action…"), data);
    }
  } else {
    AppMenuNode *node =
        app_menu_data_source_get_node_at_index(&data->data_source, row - prv_custom_cells(data));
    text = node->name;
  }
  option_menu_system_draw_row(option_menu, ctx, cell_layer, text_frame, text, selected, context);
}

static void prv_menu_select(OptionMenu *option_menu, int selection, void *context) {
  window_set_click_config_provider(&option_menu->window, nullptr);

  QuickLaunchAppMenuData *data = context;
  if (selection == (int)prv_switch_row(data)) {
    const ButtonId button = data->button;
    const bool is_tap = data->is_tap;
    const bool is_touch_hold = data->is_touch_hold;
    const QuickLaunchMenuCategory category =
        (data->category == QuickLaunchMenuCategoryActions) ? QuickLaunchMenuCategoryApps
                                                           : QuickLaunchMenuCategoryActions;
    const char *gesture_title = data->gesture_title;
    app_window_stack_remove(&option_menu->window, false /* animated */);
    quick_launch_app_menu_window_push(button, is_tap, is_touch_hold, category, gesture_title);
    return;
  }
  if (selection == 0) {
    prv_set_app(data, INSTALL_ID_INVALID);
    prv_set_enabled(data, false);
  } else if (prv_has_launcher_menu_row(data) && (selection == NUM_CUSTOM_CELLS)) {
    prv_set_app(data, APP_ID_LAUNCHER_MENU);
  } else {
    AppMenuNode *app_menu_node = app_menu_data_source_get_node_at_index(
        &data->data_source, selection - prv_custom_cells(data));
    prv_set_app(data, app_menu_node->install_id);
  }
  // Return to the Quick Actions gesture list.
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_menu_reload_data(void *context) {
  QuickLaunchAppMenuData *data = context;
  option_menu_reload_data(data->option_menu);
}

static void prv_menu_unload(OptionMenu *option_menu, void *context) {
  QuickLaunchAppMenuData *data = context;

  option_menu_destroy(option_menu);
  app_menu_data_source_deinit(&data->data_source);
  pbl_i18n_free_all(data);
  app_free(data);
}

void quick_launch_app_menu_window_push(ButtonId button, bool is_tap, bool is_touch_hold,
                                       QuickLaunchMenuCategory category,
                                       const char *gesture_title_i18n) {
  QuickLaunchAppMenuData *data = app_zalloc_check(sizeof(*data));
  data->button = button;
  data->is_tap = is_tap;
  data->is_touch_hold = is_touch_hold;
  data->category = category;
  data->gesture_title = gesture_title_i18n;

  OptionMenu *option_menu = option_menu_create();
  data->option_menu = option_menu;

  app_menu_data_source_init(&data->data_source,
                            &(AppMenuDataSourceCallbacks){
                              .changed = prv_menu_reload_data,
                              .filter = prv_app_filter_callback,
                            },
                            data);

  const AppInstallId install_id = prv_get_app(data);
  const uint16_t app_index =
      app_menu_data_source_get_index_of_app_with_install_id(&data->data_source, install_id);

  GColor highlight_bg = shell_prefs_get_theme_highlight_color();
  const OptionMenuConfig config = {
    .title = pbl_i18n_get(data->gesture_title, data),
    .choice = prv_choice(data, install_id, app_index),
    .status_colors =
        {
          GColorWhite,
          GColorBlack,
        },
    .highlight_colors = {highlight_bg, gcolor_legible_over(highlight_bg)},
    .icons_enabled = true,
  };
  option_menu_configure(option_menu, &config);
  option_menu_set_colors_follow_theme(option_menu);
  option_menu_set_callbacks(option_menu,
                            &(OptionMenuCallbacks){
                              .select = prv_menu_select,
                              .get_num_rows = prv_menu_get_num_rows,
                              .draw_row = prv_menu_draw_row,
                              .unload = prv_menu_unload,
                            },
                            data);

  const bool animated = true;
  app_window_stack_push(&option_menu->window, animated);
}
