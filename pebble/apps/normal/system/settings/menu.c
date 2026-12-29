/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "battery.h"
#include "bluetooth.h"
#include "display.h"
#include "health.h"
#include "notifications.h"
#include "quiet_time.h"
#include "system.h"
#include "tasti_gesti.h"
#include "time.h"
#include "timeline.h"
#include "vibe_patterns.h"

#include <pbl/kernel/assert.h>
#include <pbl/util/size.h>

#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/quick_launch.h>
#include <pebble/ui/app_window_stack.h>

static const SettingsModuleGetMetadata s_submodule_registry[] = {
  [SettingsMenuItemBluetooth] = settings_bluetooth_get_info,
  [SettingsMenuItemNotifications] = settings_notifications_get_info,
#if defined(CONFIG_HAPTICS) || defined(CONFIG_SPEAKER)
  [SettingsMenuItemVibrations] = settings_vibe_patterns_get_info,
#endif
  [SettingsMenuItemQuietTime] = settings_quiet_time_get_info,
  [SettingsMenuItemButtonsGestures] = settings_tasti_gesti_get_info,
  [SettingsMenuItemDisplay] = settings_display_get_info,
  [SettingsMenuItemHealth] = settings_health_get_info,
  [SettingsMenuItemTimeline] = settings_timeline_get_info,
  [SettingsMenuItemDateTime] = settings_time_get_info,
  [SettingsMenuItemBattery] = settings_battery_get_info,
  [SettingsMenuItemSystem] = settings_system_get_info,
  [SettingsMenuItemQuickLaunch] = settings_quick_launch_get_info,
};

static const SettingsMenuItem s_top_level_items[] = {
  SettingsMenuItemButtonsGestures, SettingsMenuItemQuickLaunch, SettingsMenuItemDisplay,
  SettingsMenuItemNotifications,   SettingsMenuItemQuietTime,  SettingsMenuItemHealth,
#if defined(CONFIG_HAPTICS) || defined(CONFIG_SPEAKER)
  SettingsMenuItemVibrations,
#endif
  SettingsMenuItemTimeline,        SettingsMenuItemDateTime,    SettingsMenuItemBluetooth,
  SettingsMenuItemBattery,         SettingsMenuItemSystem,
};

uint16_t settings_menu_get_top_level_count(void) {
  return PBL_ARRAY_SIZE(s_top_level_items);
}

SettingsMenuItem settings_menu_get_top_level_item(uint16_t row) {
  PBL_ASSERTN(row < PBL_ARRAY_SIZE(s_top_level_items));
  return s_top_level_items[row];
}

const SettingsModuleMetadata *settings_menu_get_submodule_info(SettingsMenuItem category) {
  PBL_ASSERTN(category < SettingsMenuItem_Count);
  return s_submodule_registry[category]();
}

void settings_menu_push(SettingsMenuItem category) {
  Window *window = settings_menu_get_submodule_info(category)->init();
  app_window_stack_push(window, true /* animated */);
}
