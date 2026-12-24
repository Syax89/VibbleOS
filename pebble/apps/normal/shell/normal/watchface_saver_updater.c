/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "watchface_saver_updater.h"

#include <pbl/wire/wire.h>

#include <pebble/services/battery/battery_state.h>
#include <pebble/shell/prefs.h>
#include <pebble/shell/watchface_saver.h>

//! Last effective state announced on watchface_saver_chan
static bool s_is_active;

static struct pbl_wire_subscriber s_battery_subscriber;

//! The manual switch always wins. At Low Battery only turns the saver on while the battery is
//! at or below the threshold and the watch is not charging.
static bool prv_is_active(void) {
  if (shell_prefs_get_watchface_saver_pause_animations()) {
    return true;
  }
  if (!shell_prefs_get_watchface_saver_at_low_battery()) {
    return false;
  }
  const BatteryChargeState charge_state = battery_get_charge_state();
  return !charge_state.is_charging &&
         charge_state.charge_percent <= WATCHFACE_SAVER_LOW_BATTERY_PERCENT;
}

static void prv_update(void) {
  const bool active = prv_is_active();
  if (active == s_is_active) {
    return;
  }
  s_is_active = active;
  watchface_saver_set_active(active);
  pbl_wire_publish(&watchface_saver_chan, nullptr);
}

static void prv_battery_state_changed(void *data, void *context) {
  prv_update();
}

void watchface_saver_updater_init(void) {
  s_battery_subscriber = (struct pbl_wire_subscriber){
    .chan = &battery_state_chan,
    .fn = prv_battery_state_changed,
  };
  pbl_wire_subscribe(&s_battery_subscriber);
  // Set the current state for apps starting later; no subscriber exists yet at boot.
  s_is_active = prv_is_active();
  watchface_saver_set_active(s_is_active);
}

void watchface_saver_updater_prefs_changed(void) {
  prv_update();
}
