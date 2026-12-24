/* SPDX-FileCopyrightText: 2026 Shashvat Prabhu */
/* SPDX-License-Identifier: Apache-2.0 */

#include <fake_work.h>
#include <pbl/kernel/reboot.h>
#include <pbl_test.h>
#include <pebble/services/battery/battery_charge_limit.h>

// Stubs
////////////////////////////////////

extern bool s_limit_active;

static uint8_t s_pref_pct;
static bool s_charge_enabled;
static int s_force_update_count;

uint8_t shell_prefs_get_charge_limit_pct(void) {
  return s_pref_pct;
}

void battery_charger_set_charge_enable(bool enable) {
  s_charge_enabled = enable;
}

void battery_state_force_update(void) {
  s_force_update_count++;
}

static PreciseBatteryChargeState prv_state(uint8_t pct, bool plugged) {
  return (PreciseBatteryChargeState){
    .pct = pct,
    .is_plugged = plugged,
    .is_charging = plugged,
  };
}

PBL_ITERABLE_SECTION_DECLARE(const struct pbl_sys_off_handler, sys_off);

static void prv_sys_off(enum pbl_sys_off_mode mode) {
  PBL_ITERABLE_SECTION_FOREACH(const struct pbl_sys_off_handler, sys_off, h) {
    if (h->mode == mode) {
      h->handler(mode, h->user_data);
    }
  }
}

// Tests
////////////////////////////////////

PBL_TEST_SETUP(battery_charge_limit) {
  s_limit_active = false;
  s_pref_pct = 80;
  s_charge_enabled = true;
  s_force_update_count = 0;
  fake_work_cleanup();
}

PBL_TEST_TEARDOWN(battery_charge_limit) {
  fake_work_cleanup();
}

PBL_TEST(battery_charge_limit, disabled_pref_never_limits) {
  s_pref_pct = CHARGE_LIMIT_PCT_OFF;
  battery_charge_limit_evaluate(prv_state(95, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);
}

PBL_TEST(battery_charge_limit, stops_at_limit) {
  battery_charge_limit_evaluate(prv_state(79, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);

  battery_charge_limit_evaluate(prv_state(80, true));
  pbl_test_assert(battery_charge_limit_is_active());
  pbl_test_assert(!s_charge_enabled);
}

PBL_TEST(battery_charge_limit, resumes_below_limit) {
  battery_charge_limit_evaluate(prv_state(80, true));
  pbl_test_assert(!s_charge_enabled);

  battery_charge_limit_evaluate(prv_state(79, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);
}

PBL_TEST(battery_charge_limit, unplug_reenables_charging) {
  battery_charge_limit_evaluate(prv_state(85, true));
  pbl_test_assert(!s_charge_enabled);

  battery_charge_limit_evaluate(prv_state(85, false));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);

  // Plugging back in below the limit must charge normally.
  battery_charge_limit_evaluate(prv_state(50, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);
}

PBL_TEST(battery_charge_limit, disabling_pref_reenables_charging) {
  battery_charge_limit_evaluate(prv_state(90, true));
  pbl_test_assert(!s_charge_enabled);

  s_pref_pct = CHARGE_LIMIT_PCT_OFF;
  battery_charge_limit_evaluate(prv_state(90, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);
}

PBL_TEST(battery_charge_limit, uses_configured_limit) {
  s_pref_pct = 60;
  battery_charge_limit_evaluate(prv_state(59, true));
  pbl_test_assert(s_charge_enabled);

  battery_charge_limit_evaluate(prv_state(60, true));
  pbl_test_assert(!s_charge_enabled);

  // Raising the limit above the current level resumes charging.
  s_pref_pct = 90;
  battery_charge_limit_evaluate(prv_state(60, true));
  pbl_test_assert(!battery_charge_limit_is_active());
  pbl_test_assert(s_charge_enabled);
}

PBL_TEST(battery_charge_limit, recheck_only_while_active) {
  battery_charge_limit_evaluate(prv_state(50, true));
  pbl_test_assert_ptr_eq(fake_work_get_next(), NULL);

  battery_charge_limit_evaluate(prv_state(80, true));
  struct pbl_delayed_work *work = fake_work_get_next();
  pbl_test_assert(work != NULL);
  pbl_test_assert_eq(fake_work_timeout_ms(work), 60 * 1000);

  fake_work_fire(work);
  pbl_test_assert_eq(s_force_update_count, 1);

  battery_charge_limit_evaluate(prv_state(80, false));
  pbl_test_assert(!fake_work_is_scheduled(work));
}

PBL_TEST(battery_charge_limit, reasserts_while_active) {
  battery_charge_limit_evaluate(prv_state(80, true));
  pbl_test_assert(!s_charge_enabled);

  // The fuel gauge enables the charger behind the limit's back at boot.
  s_charge_enabled = true;
  battery_charge_limit_evaluate(prv_state(80, true));
  pbl_test_assert(!s_charge_enabled);
}

PBL_TEST(battery_charge_limit, restart_and_power_off_leave_the_charger_on) {
  const enum pbl_sys_off_mode modes[] = {PBL_SYS_OFF_RESTART_PREPARE,
                                         PBL_SYS_OFF_POWER_OFF_PREPARE};
  for (int i = 0; i < 2; i++) {
    battery_charge_limit_evaluate(prv_state(80, true));
    pbl_test_assert(!s_charge_enabled);

    prv_sys_off(modes[i]);
    pbl_test_assert(s_charge_enabled);
    pbl_test_assert(!battery_charge_limit_is_active());
  }
}
