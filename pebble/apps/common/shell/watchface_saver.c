/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pebble/shell/watchface_saver.h>
#include <pbl/kernel/syscall.h>

//! Effective Watchface Saver state, kept up to date by the saver updater
static bool s_active;

PBL_WIRE_USER_CHANNEL_DEFINE(watchface_saver_chan);

void watchface_saver_set_active(bool active) {
  s_active = active;
}

bool watchface_saver_get_active(void) {
  return s_active;
}

PBL_SYSCALL(bool, sys_watchface_saver_is_active) {
  return watchface_saver_get_active();
}
