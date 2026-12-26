/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/applib/platform.h>
#include <pebble/popups/notifications/notification_strip.h>

void PBL_WEAK notification_strip_init(void) {
}

bool PBL_WEAK notification_strip_try_show(const Uuid *id, NotificationType type) {
  return false;
}

void PBL_WEAK notification_strip_dismiss(void) {
}

void PBL_WEAK notification_strip_handle_removed(const Uuid *id) {
}

void PBL_WEAK notification_strip_handle_privacy_lock(void) {
}

void PBL_WEAK notification_strip_handle_process_kill(void) {
}

bool PBL_WEAK notification_strip_is_visible(void) {
  return false;
}

bool PBL_WEAK notification_strip_handle_button(ButtonId id, bool down) {
  return false;
}

bool PBL_WEAK notification_strip_handle_touch(const TouchEvent *touch) {
  return false;
}

int16_t PBL_WEAK notification_strip_get_obstruction_origin_y(void) {
  return PBL_DISPLAY_HEIGHT;
}
