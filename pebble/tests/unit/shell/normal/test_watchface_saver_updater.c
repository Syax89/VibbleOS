/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <apps/normal/shell/normal/watchface_saver_updater.h>
#include <pbl/wire/wire.h>
#include <pbl_test.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/shell/prefs.h>
#include <pebble/shell/watchface_saver.h>

// Fakes
////////////////////////////////////////////////////////////////

static bool s_pause_animations;
static bool s_at_low_battery;

bool shell_prefs_get_watchface_saver_pause_animations(void) {
  return s_pause_animations;
}

bool shell_prefs_get_watchface_saver_at_low_battery(void) {
  return s_at_low_battery;
}

static BatteryChargeState s_battery;

BatteryChargeState battery_get_charge_state(void) {
  return s_battery;
}

struct pbl_wire_channel battery_state_chan;

static struct pbl_wire_subscriber *s_battery_subscriber;
static int s_num_events;

void pbl_wire_subscribe(struct pbl_wire_subscriber *subscriber) {
  pbl_test_assert_ptr_eq(subscriber->chan, &battery_state_chan);
  s_battery_subscriber = subscriber;
}

void pbl_wire_publish(struct pbl_wire_channel *chan, void *data) {
  pbl_test_assert_ptr_eq(chan, &watchface_saver_chan);
  s_num_events++;
}

// Helpers
////////////////////////////////////////////////////////////////

static void prv_set_battery(uint8_t percent, bool charging) {
  s_battery = (BatteryChargeState){
    .charge_percent = percent,
    .is_charging = charging,
    .is_plugged = charging,
  };
}

static void prv_battery_event(void) {
  pbl_test_assert(s_battery_subscriber);
  s_battery_subscriber->fn(nullptr, s_battery_subscriber->context);
}

PBL_TEST_SETUP(watchface_saver_updater) {
  s_pause_animations = false;
  s_at_low_battery = false;
  prv_set_battery(100, false);
  s_battery_subscriber = nullptr;
  s_num_events = 0;
  watchface_saver_set_active(false);
}

// Tests
////////////////////////////////////////////////////////////////

PBL_TEST(watchface_saver_updater, defaults_are_off) {
  watchface_saver_updater_init();
  pbl_test_assert(s_battery_subscriber);
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 0);

  // Even a nearly empty battery changes nothing while both switches are off
  prv_set_battery(1, false);
  prv_battery_event();
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 0);
}

PBL_TEST(watchface_saver_updater, manual_switch_turns_it_on) {
  watchface_saver_updater_init();
  s_pause_animations = true;
  watchface_saver_updater_prefs_changed();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 1);

  // No change, no new announcement
  watchface_saver_updater_prefs_changed();
  pbl_test_assert_eq(s_num_events, 1);

  s_pause_animations = false;
  watchface_saver_updater_prefs_changed();
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 2);
}

PBL_TEST(watchface_saver_updater, low_battery_starts_at_20_percent) {
  s_at_low_battery = true;
  watchface_saver_updater_init();
  pbl_test_assert(!watchface_saver_get_active());

  prv_set_battery(21, false);
  prv_battery_event();
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 0);

  prv_set_battery(20, false);
  prv_battery_event();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 1);

  // Still low, no repeated announcement
  prv_set_battery(19, false);
  prv_battery_event();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 1);

  // Charging turns it off
  prv_set_battery(10, true);
  prv_battery_event();
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 2);

  // Unplugged again, still low: back on
  prv_set_battery(10, false);
  prv_battery_event();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 3);

  // Above the threshold turns it off
  prv_set_battery(30, false);
  prv_battery_event();
  pbl_test_assert(!watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 4);
}

PBL_TEST(watchface_saver_updater, low_battery_while_charging_is_off) {
  s_at_low_battery = true;
  prv_set_battery(10, true);
  watchface_saver_updater_init();
  pbl_test_assert(!watchface_saver_get_active());

  s_at_low_battery = false;
  watchface_saver_updater_prefs_changed();
  pbl_test_assert_eq(s_num_events, 0);
}

PBL_TEST(watchface_saver_updater, manual_switch_wins_everywhere) {
  s_at_low_battery = true;
  prv_set_battery(10, true);
  watchface_saver_updater_init();

  s_pause_animations = true;
  watchface_saver_updater_prefs_changed();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 1);

  // Battery and low-battery switch changes don't clear the manual switch
  s_at_low_battery = false;
  watchface_saver_updater_prefs_changed();
  prv_set_battery(100, false);
  prv_battery_event();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 1);
}

PBL_TEST(watchface_saver_updater, init_sets_state_without_announcing) {
  s_pause_animations = true;
  watchface_saver_updater_init();
  pbl_test_assert(watchface_saver_get_active());
  pbl_test_assert_eq(s_num_events, 0);
}
