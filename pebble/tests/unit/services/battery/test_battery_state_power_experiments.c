/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "fake_charger.h"

#include <errno.h>
#include <string.h>

#include <pbl/analytics/analytics.h>
#include <pbl/drivers/power/battery.h>
#include <pbl/fuel_gauge/fuel_gauge.h>
#include <pbl/kernel/time.h>
#include <pbl/util/size.h>

#include <fake_rtc.h>
#include <fake_sys_work.h>
#include <fake_work.h>
#include <pbl_test.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/syscalls.h>

// ---- battery state channel --------------------------------------------------

static unsigned int s_num_state_changes;
static PreciseBatteryChargeState s_last_state;

void pbl_wire_publish(struct pbl_wire_channel *chan, void *data) {
  if (chan == &battery_state_chan) {
    s_num_state_changes++;
    s_last_state = battery_get_precise_charge_state();
  }
}

// ---- battery -----------------------------------------------------------------

static const struct pbl_battery_ocv_point s_ocv[] = {
  {3300000, 0},  {3600000, 5},  {3680000, 10}, {3740000, 20}, {3780000, 30}, {3810000, 40},
  {3850000, 50}, {3910000, 60}, {3980000, 70}, {4060000, 80}, {4160000, 90}, {4300000, 100},
};

static struct pbl_battery s_battery = {
  .charge_full_design_uah = 190000,
  .internal_resistance_uohm = 300000,
  .constant_charge_current_ua = 190000,
  .charge_term_current_ua = 19000,
  .constant_charge_voltage_uv = 4350000,
  .ocv = s_ocv,
  .ocv_count = PBL_ARRAY_SIZE(s_ocv),
};

const struct pbl_battery *const BATTERY = &s_battery;

// ---- analytics ---------------------------------------------------------------

static uint32_t s_metric_u[PBL_ANALYTICS_KEY_COUNT];
static int32_t s_metric_s[PBL_ANALYTICS_KEY_COUNT];

void sys_pbl_analytics_set_unsigned(enum pbl_analytics_key key, uint32_t value) {
  if (key < PBL_ARRAY_SIZE(s_metric_u)) {
    s_metric_u[key] = value;
  }
}

void sys_pbl_analytics_set_signed(enum pbl_analytics_key key, int32_t value) {
  if (key < PBL_ARRAY_SIZE(s_metric_s)) {
    s_metric_s[key] = value;
  }
}

// ---- helpers -----------------------------------------------------------------

static void prv_set(int32_t mv, int32_t ua) {
  s_charger.meas.voltage_mv = mv;
  s_charger.meas.current_ua = ua;
}

// The periodic timer fires and the update runs
static void prv_force_update(void) {
  struct pbl_delayed_work *timer = battery_state_get_periodic_timer();

  pbl_test_assert(fake_work_is_scheduled(timer));
  fake_work_fire(timer);
  fake_sys_work_callbacks_invoke_pending();
}

static struct pbl_wallclock_work *prv_sample_timer(void) {
  for (size_t i = 0U; i < PBL_ARRAY_SIZE(s_fake_wallclock_started); i++) {
    if (s_fake_wallclock_started[i] != nullptr) {
      return s_fake_wallclock_started[i];
    }
  }
  return nullptr;
}

// Lets some minutes pass, running the periodic sample when its boundary comes
static void prv_minutes(uint32_t n) {
  for (uint32_t i = 0U; i < n; i++) {
    fake_rtc_increment_ticks(PBL_TICK_HZ * 60U);
    fake_wallclock_work_advance(60U, 1U);
    fake_sys_work_callbacks_invoke_pending();
  }
}

static void prv_init(void) {
  battery_state_init();
  prv_force_update();
}

static PreciseBatteryChargeState prv_last_event_state(void) {
  pbl_test_assert(s_num_state_changes > 0U);
  return s_last_state;
}

static void prv_set_charger(bool online, enum pbl_charger_status status) {
  s_charger.online = online;
  s_charger.status = status;
}

PBL_TEST_SETUP(battery_state_power_experiments) {
  fake_charger_reset();
  s_num_state_changes = 0U;
  s_last_state = (PreciseBatteryChargeState){};
  fake_rtc_init(1000U, 0);
  s_battery.ocv = s_ocv;
}

PBL_TEST_TEARDOWN(battery_state_power_experiments) {
  fake_sys_work_callbacks_invoke_pending();
  fake_sys_work_callbacks_cleanup();
  fake_work_cleanup();
  fake_wallclock_work_cleanup();
}

// ---- tests -------------------------------------------------------------------

PBL_TEST(battery_state_power_experiments, good_battery_samples_every_five_minutes) {
  prv_set(3850, 0);
  prv_init();

  pbl_test_assert_near(battery_get_charge_state().charge_percent, 50, 1);
  pbl_test_assert(prv_sample_timer() != nullptr);
  pbl_test_assert_eq(prv_sample_timer()->unit_ms, 60000U);
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_test_assert_eq(prv_sample_timer()->every, 5U);
#endif

  const int calls = s_charger.meas_calls;
  prv_minutes(4U);
  pbl_test_assert_eq(s_charger.meas_calls, calls);

  prv_minutes(1U);
  pbl_test_assert_eq(s_charger.meas_calls, calls + 1);
}

PBL_TEST(battery_state_power_experiments, low_battery_samples_every_minute) {
  // Around 7% on the curve, well below the fast cadence threshold
  prv_set(3620, 0);
  prv_init();

  pbl_test_assert(battery_get_charge_state().charge_percent <=
                  VIBBLE_POWER_CHECK_LOW_BATTERY_PERCENT);
  pbl_test_assert(prv_sample_timer() != nullptr);
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_test_assert_eq(prv_sample_timer()->every, 1U);
#endif

  const int calls = s_charger.meas_calls;
  prv_minutes(1U);
  pbl_test_assert_eq(s_charger.meas_calls, calls + 1);
}

PBL_TEST(battery_state_power_experiments, charging_samples_every_minute_then_slows_down) {
  prv_set(3850, 0);
  prv_init();
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_test_assert_eq(prv_sample_timer()->every, 5U);
#else
  pbl_test_assert(prv_sample_timer() != nullptr);
#endif

  // Plug in and charge: the first sample reacts within the update, not the next five minutes
  prv_set_charger(true, PBL_CHARGER_STATUS_CONSTANT_CURRENT);
  prv_set(4000, -190000);
  battery_state_handle_connection_event(true);
  prv_force_update();

  pbl_test_assert(battery_get_charge_state().is_plugged);
  pbl_test_assert(battery_get_charge_state().is_charging);
  pbl_test_assert(prv_last_event_state().is_charging);
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_test_assert_eq(prv_sample_timer()->every, 1U);
#else
  // A period change makes the next minute sample due.
  const int charging_calls = s_charger.meas_calls;
  prv_minutes(1U);
  pbl_test_assert_eq(s_charger.meas_calls, charging_calls + 1);
#endif

  // Unplug with a good battery: back to a sample every five minutes
  prv_set_charger(false, PBL_CHARGER_STATUS_UNKNOWN);
  prv_set(4000, 0);
  battery_state_handle_connection_event(false);
  prv_force_update();

  pbl_test_assert(!battery_get_charge_state().is_plugged);
  pbl_test_assert(battery_get_charge_state().charge_percent > VIBBLE_POWER_CHECK_LOW_BATTERY_PERCENT);
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_test_assert_eq(prv_sample_timer()->every, 5U);
#else
  // Back to a sample every five minutes, counted from the change.
  const int unplugged_calls = s_charger.meas_calls;
  prv_minutes(4U);
  pbl_test_assert_eq(s_charger.meas_calls, unplugged_calls);
  prv_minutes(1U);
  pbl_test_assert_eq(s_charger.meas_calls, unplugged_calls + 1);
#endif
}
