/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <fake_work.h>
#include <pbl_test.h>
#include <pebble/applib/accel_service_private.h>
#include <pebble/core/event_loop.h>
#include <pebble/core/input_buttons.h>
#include <pebble/services/accel_manager.h>
#include <pebble/services/battery/battery_charger.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/services/runlevel.h>
#include <pebble/services/stationary.h>
#include <pebble/shell/prefs.h>

// ---- fakes -------------------------------------------------------------------

static bool s_prefs_enabled;
static bool s_usb_connected;
static BatteryChargeState s_battery;
static AccelData s_position;
static RunLevel s_runlevel;
static int s_runlevel_sets;

bool shell_prefs_get_stationary_enabled(void) {
  return s_prefs_enabled;
}

void shell_prefs_set_stationary_enabled(bool enabled) {
  s_prefs_enabled = enabled;
}

bool battery_is_usb_connected(void) {
  return s_usb_connected;
}

BatteryChargeState battery_get_charge_state(void) {
  return s_battery;
}

int sys_accel_manager_peek(AccelData *accel_data) {
  *accel_data = s_position;
  return 0;
}

void services_set_runlevel(RunLevel runlevel) {
  s_runlevel = runlevel;
  s_runlevel_sets++;
}

#define MAX_CALLBACKS 8

static struct {
  pbl_work_call_fn_t cb;
  void *data;
} s_callbacks[MAX_CALLBACKS];
static int s_num_callbacks;

void main_work_call(pbl_work_call_fn_t callback, void *data) {
  pbl_test_assert(s_num_callbacks < MAX_CALLBACKS);
  s_callbacks[s_num_callbacks].cb = callback;
  s_callbacks[s_num_callbacks].data = data;
  s_num_callbacks++;
}

static void prv_run_launcher(void) {
  for (int i = 0; i < s_num_callbacks; i++) {
    s_callbacks[i].cb(s_callbacks[i].data);
  }
  s_num_callbacks = 0;
}

struct pbl_wire_channel button_chan;

static struct pbl_wire_subscriber *s_button_info;

void pbl_wire_subscribe(struct pbl_wire_subscriber *subscriber) {
  pbl_test_assert(subscriber->chan == &button_chan);
  s_button_info = subscriber;
}

void pbl_wire_unsubscribe(struct pbl_wire_subscriber *subscriber) {
  if (s_button_info == subscriber) {
    s_button_info = nullptr;
  }
}

static AccelServiceState s_session;
static bool s_session_open;
static AccelTapHandler s_shake_handler;
static bool s_high_sensitivity;

AccelServiceState *accel_session_create(void) {
  pbl_test_assert(!s_session_open);
  s_session_open = true;
  return &s_session;
}

void accel_session_delete(AccelServiceState *session) {
  pbl_test_assert(session == &s_session);
  s_session_open = false;
}

void accel_session_shake_subscribe(AccelServiceState *session, AccelTapHandler handler) {
  s_shake_handler = handler;
}

void accel_session_shake_unsubscribe(AccelServiceState *session) {
  s_shake_handler = nullptr;
}

void accel_enable_high_sensitivity(bool high_sensitivity) {
  s_high_sensitivity = high_sensitivity;
}

// ---- helpers -----------------------------------------------------------------

static struct pbl_wallclock_work *prv_check_timer(void) {
  for (size_t i = 0U; i < PBL_ARRAY_SIZE(s_fake_wallclock_started); i++) {
    if (s_fake_wallclock_started[i] != nullptr) {
      return s_fake_wallclock_started[i];
    }
  }
  return nullptr;
}

// Lets some minutes pass, running the checks that become due
static void prv_minutes(uint32_t n) {
  while (n-- > 0U) {
    fake_wallclock_work_advance(60U, 1U);
    prv_run_launcher();
  }
}

static bool prv_is_stationary(void) {
  return s_session_open && s_shake_handler != nullptr && s_high_sensitivity &&
         s_runlevel == RunLevel_Stationary;
}

static void prv_enable(void) {
  stationary_run_level_enable(true);
  prv_run_launcher();
  pbl_test_assert(prv_check_timer() != nullptr);
}

PBL_TEST_SETUP(stationary_power_experiments) {
  s_prefs_enabled = true;
  s_usb_connected = false;
  s_battery = (BatteryChargeState){.charge_percent = 50};
  s_runlevel = RunLevel_Normal;
  s_runlevel_sets = 0;
  s_num_callbacks = 0;
  s_position = (AccelData){.z = -1000};
  stationary_init();
  // The service keeps the last position it saw: show it this one, in any order of the tests
  stationary_run_level_enable(true);
  prv_run_launcher();
  prv_minutes(5U);
  stationary_run_level_enable(false);
  prv_run_launcher();
}

PBL_TEST_TEARDOWN(stationary_power_experiments) {
  stationary_run_level_enable(false);
  prv_run_launcher();
  pbl_test_assert(s_button_info == nullptr);
  pbl_test_assert(!s_session_open);
  pbl_test_assert(prv_check_timer() == nullptr);
  fake_wallclock_work_cleanup();
}

// ---- tests -------------------------------------------------------------------

PBL_TEST(stationary_power_experiments, good_battery_checks_every_five_minutes) {
  prv_enable();

  pbl_test_assert_eq(prv_check_timer()->unit_ms, 60000U);
  pbl_test_assert_eq(prv_check_timer()->every, 5U);

  // 30 minutes take the countdown to zero; the next check, up to five minutes later, sleeps.
  prv_minutes(30U);
  pbl_test_assert(!s_session_open);
  prv_minutes(4U);
  pbl_test_assert(!s_session_open);
  prv_minutes(1U);
  pbl_test_assert(prv_is_stationary());
}

PBL_TEST(stationary_power_experiments, low_battery_keeps_the_minute_checks) {
  s_battery.charge_percent = VIBBLE_POWER_CHECK_LOW_BATTERY_PERCENT;
  prv_enable();

  pbl_test_assert_eq(prv_check_timer()->every, 1U);

  // The standard timing still holds: 30 minutes of countdown, then sleep on the 31st.
  prv_minutes(30U);
  pbl_test_assert(!s_session_open);
  prv_minutes(1U);
  pbl_test_assert(prv_is_stationary());
}

PBL_TEST(stationary_power_experiments, high_battery_after_the_threshold_is_slow) {
  s_battery.charge_percent = VIBBLE_POWER_CHECK_LOW_BATTERY_PERCENT + 1U;
  prv_enable();

  pbl_test_assert_eq(prv_check_timer()->every, 5U);
}

PBL_TEST(stationary_power_experiments, dropping_to_low_battery_switches_to_one_minute) {
  prv_enable();

  prv_minutes(5U);
  s_battery.charge_percent = VIBBLE_POWER_CHECK_LOW_BATTERY_PERCENT - 1U;
  // The running five-minute period comes around first: its five minutes count, then the
  // checks switch to one minute with 20 minutes still to go.
  prv_minutes(5U);
  pbl_test_assert_eq(prv_check_timer()->every, 1U);

  // 20 one-minute checks take the countdown from 20 to zero, then the next one sleeps.
  prv_minutes(20U);
  pbl_test_assert(!s_session_open);
  prv_minutes(1U);
  pbl_test_assert(prv_is_stationary());
}

PBL_TEST(stationary_power_experiments, motion_restarts_the_five_minute_count) {
  prv_enable();

  prv_minutes(25U);
  s_position.x += 100;
  prv_minutes(5U);
  // Motion resets the countdown to 30 minutes, checked every five.
  prv_minutes(30U);
  pbl_test_assert(!s_session_open);
  prv_minutes(5U);
  pbl_test_assert(prv_is_stationary());
}

PBL_TEST(stationary_power_experiments, charging_disables_standby_as_before) {
  prv_enable();

  s_usb_connected = true;
  stationary_handle_battery_connection_change_event();
  pbl_test_assert(prv_check_timer() == nullptr);
  pbl_test_assert(s_button_info == nullptr);
}

PBL_TEST(stationary_power_experiments, orientation_change_without_tap_wakes_watch) {
  prv_enable();
  prv_minutes(35U);
  pbl_test_assert(prv_is_stationary());
  s_position.x += 100;
  prv_minutes(5U);
  pbl_test_assert(!prv_is_stationary());
  pbl_test_assert_eq(s_runlevel, RunLevel_Normal);
}
