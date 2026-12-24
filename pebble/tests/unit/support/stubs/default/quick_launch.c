/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/shell/normal/quick_launch.h>

void PBL_WEAK quick_launch_remove_app(const Uuid *uuid) {
}

AppInstallId PBL_WEAK quick_launch_get_app(ButtonId button) {
  return 0;
}

AppInstallId PBL_WEAK quick_launch_single_click_get_app(ButtonId button) {
  return 0;
}

AppInstallId PBL_WEAK quick_launch_combo_back_up_get_app(void) {
  return 0;
}

AppInstallId PBL_WEAK quick_launch_combo_up_down_get_app(void) {
  return 0;
}

bool PBL_WEAK quick_launch_touch_hold_is_enabled(void) {
  return false;
}

AppInstallId PBL_WEAK quick_launch_touch_hold_get_app(void) {
  return INSTALL_ID_INVALID;
}

void PBL_WEAK quick_launch_touch_hold_set_app(AppInstallId app_id) {
}

void PBL_WEAK quick_launch_touch_hold_set_enabled(bool enabled) {
}

bool PBL_WEAK quick_launch_touch_hold_notice_was_shown(void) {
  return true;
}

void PBL_WEAK quick_launch_touch_hold_set_notice_shown(bool shown) {
}
