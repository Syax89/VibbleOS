/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/util/size.h>

#include <pbl_test.h>
#include <pebble/apps/system/settings/menu.h>

// The modules referenced by menu.c's registry; only the order table is under test.
static const SettingsModuleMetadata s_stub_metadata = {
  .name = "Stub",
  .init = nullptr,
};

const SettingsModuleMetadata *settings_bluetooth_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_notifications_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_vibe_patterns_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_quiet_time_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_tasti_gesti_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_display_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_health_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_timeline_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_time_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_battery_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_system_get_info(void) {
  return &s_stub_metadata;
}
const SettingsModuleMetadata *settings_quick_launch_get_info(void) {
  return &s_stub_metadata;
}

void app_window_stack_push(Window *window, bool animated) {
  (void)window;
  (void)animated;
}

PBL_TEST(settings_menu_order, top_level_entries_follow_the_requested_order) {
  static const SettingsMenuItem expected[] = {
    SettingsMenuItemButtonsGestures, SettingsMenuItemQuickLaunch, SettingsMenuItemDisplay,
    SettingsMenuItemNotifications,   SettingsMenuItemQuietTime,  SettingsMenuItemHealth,
#if defined(CONFIG_HAPTICS) || defined(CONFIG_SPEAKER)
    SettingsMenuItemVibrations,
#endif
    SettingsMenuItemTimeline,        SettingsMenuItemDateTime,    SettingsMenuItemBluetooth,
    SettingsMenuItemBattery,         SettingsMenuItemSystem,
  };
  pbl_test_assert_eq(settings_menu_get_top_level_count(), PBL_ARRAY_SIZE(expected));
  for (uint16_t i = 0; i < PBL_ARRAY_SIZE(expected); i++) {
    pbl_test_assert_eq((int)settings_menu_get_top_level_item(i), (int)expected[i]);
  }
}

PBL_TEST(settings_menu_order, quick_launch_follows_buttons_and_gestures) {
  pbl_test_assert_eq(settings_menu_get_top_level_item(0), SettingsMenuItemButtonsGestures);
  pbl_test_assert_eq(settings_menu_get_top_level_item(1), SettingsMenuItemQuickLaunch);
}
