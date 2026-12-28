/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/fs/fs.h>
#include <pbl/kernel/time.h>
#include <pbl/kernel/types.h>
#include <pbl/util/units.h>

#include <fake_pfs.h>
#include <fake_rtc.h>
#include <fake_spi_flash.h>
#include <pbl_test.h>
#include <pebble/services/activity/activity_sleep_battery.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/services/time.h>

static const time_t s_day_start = 1735689600; // 2025-01-01 00:00 UTC

static PreciseBatteryChargeState s_battery = {};
static time_t s_now = 0;

PreciseBatteryChargeState battery_get_precise_charge_state(void) {
  return s_battery;
}

PBL_TEST_SETUP(activity_sleep_battery) {
  TimezoneInfo tz_info = {
    .tm_zone = "UTC",
    .tm_gmtoff = 0,
  };
  time_util_update_timezone(&tz_info, 0, 0);
  // Uptime one hour so sleep that starts in the last hour is a fresh observation.
  fake_rtc_init(3600 * (uint64_t)PBL_TICK_HZ, s_day_start);
  fake_spi_flash_init(0, 0x1000000);
  fake_pfs_mount();
  pbl_fs_format("/");
  s_battery = (PreciseBatteryChargeState){.pct = 84};
  s_now = s_day_start + (23 * PBL_SEC_PER_HOUR);
  pbl_realtime_set(s_now);
}

PBL_TEST_TEARDOWN(activity_sleep_battery) {
}

static void prv_battery(uint8_t pct, bool plugged) {
  s_battery = (PreciseBatteryChargeState){
    .pct = pct,
    .is_plugged = plugged,
  };
}

static void prv_set_time(time_t now) {
  s_now = now;
  pbl_realtime_set(now);
}

PBL_TEST(activity_sleep_battery, empty) {
  ActivitySleepBattery battery;
  pbl_test_assert(
      !activity_sleep_battery_get(time_util_get_day(s_now), s_now, s_now + 1, &battery));
}

PBL_TEST(activity_sleep_battery, start_end_and_persist) {
  const time_t start = s_now;
  const time_t end = start + (7 * PBL_SEC_PER_HOUR) + (12 * PBL_SEC_PER_MIN);
  prv_battery(84, false);
  activity_sleep_battery_start(start);
  prv_set_time(end);
  prv_battery(80, false);
  activity_sleep_battery_end(end);

  // No cached record: reading it again is what a reboot does.
  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 84);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 80);
}

PBL_TEST(activity_sleep_battery, missing_start_is_independent) {
  const time_t start = s_now;
  const time_t end = start + 6 * PBL_SEC_PER_HOUR;
  prv_battery(0, false);
  activity_sleep_battery_start(start);
  prv_set_time(end);
  prv_battery(72, false);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(!battery.has_start);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 72);
}

PBL_TEST(activity_sleep_battery, end_missing_when_plugged_at_end) {
  const time_t start = s_now;
  const time_t end = start + 5 * PBL_SEC_PER_HOUR;
  prv_battery(84, false);
  activity_sleep_battery_start(start);
  prv_set_time(end);
  prv_battery(90, true);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 84);
  pbl_test_assert(!battery.has_end);
}

PBL_TEST(activity_sleep_battery, charger_during_night_discards_end) {
  const time_t start = s_now;
  activity_sleep_battery_start(start);
  activity_sleep_battery_charger_plugged();
  const time_t end = start + 6 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(96, false);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 84);
  pbl_test_assert(!battery.has_end);
}

PBL_TEST(activity_sleep_battery, same_night_continuation_keeps_first_start) {
  const time_t start = s_now;
  prv_battery(84, false);
  activity_sleep_battery_start(start);
  const time_t resume = start + 2 * PBL_SEC_PER_HOUR;
  prv_set_time(resume);
  prv_battery(83, false);
  activity_sleep_battery_start(resume);
  const time_t end = start + 8 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(79, false);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 84);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 79);
}

PBL_TEST(activity_sleep_battery, resume_after_wake_same_night) {
  const time_t start = s_now;
  activity_sleep_battery_start(start);
  const time_t first_end = start + 3 * PBL_SEC_PER_HOUR;
  prv_set_time(first_end);
  prv_battery(80, false);
  activity_sleep_battery_end(first_end);

  const time_t resume = first_end + 10 * PBL_SEC_PER_MIN;
  prv_set_time(resume);
  prv_battery(79, false);
  activity_sleep_battery_start(resume);
  const time_t end = start + 7 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(75, false);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 84);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 75);
}

PBL_TEST(activity_sleep_battery, daytime_sleep_keeps_previous_night_and_new_night_slot) {
  const time_t night1_start = s_now; // 23:00
  activity_sleep_battery_start(night1_start);
  const time_t night1_end = s_day_start + (30 * PBL_SEC_PER_HOUR); // 06:00 next day
  prv_set_time(night1_end);
  prv_battery(80, false);
  activity_sleep_battery_end(night1_end);

  // An afternoon nap starts at 14:00 and is later relabeled as a nap: its battery slot must not
  // merge into the night, nor replace the night's stored slot.
  const time_t nap_start = s_day_start + (38 * PBL_SEC_PER_HOUR); // 14:00
  prv_set_time(nap_start);
  prv_battery(70, false);
  activity_sleep_battery_start(nap_start);
  // Repeated start calls while the nap is ongoing must not create new slots.
  prv_set_time(nap_start + (5 * PBL_SEC_PER_MIN));
  activity_sleep_battery_start(nap_start);

  ActivitySleepBattery night1;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(night1_end), night1_start, night1_end,
                                             &night1));
  pbl_test_assert(night1.has_start);
  pbl_test_assert_eq(night1.start_percent, 84);
  pbl_test_assert(night1.has_end);
  pbl_test_assert_eq(night1.end_percent, 80);

  // The next real night starts at 23:00 and replaces the daytime slot, not the previous night.
  const time_t night2_start = s_day_start + (47 * PBL_SEC_PER_HOUR); // 23:00
  prv_set_time(night2_start);
  prv_battery(65, false);
  activity_sleep_battery_start(night2_start);
  const time_t night2_end = s_day_start + (54 * PBL_SEC_PER_HOUR); // 06:00 next day
  prv_set_time(night2_end);
  prv_battery(60, false);
  activity_sleep_battery_end(night2_end);

  ActivitySleepBattery night2;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(night2_end), night2_start, night2_end,
                                             &night2));
  pbl_test_assert(night2.has_start);
  pbl_test_assert_eq(night2.start_percent, 65);
  pbl_test_assert(night2.has_end);
  pbl_test_assert_eq(night2.end_percent, 60);
}

PBL_TEST(activity_sleep_battery, daytime_slot_end_without_start_keeps_previous_night) {
  const time_t night1_start = s_now; // 23:00
  activity_sleep_battery_start(night1_start);
  const time_t night1_end = s_day_start + (30 * PBL_SEC_PER_HOUR); // 06:00 next day
  prv_set_time(night1_end);
  prv_battery(80, false);
  activity_sleep_battery_end(night1_end);

  const time_t nap_start = s_day_start + (38 * PBL_SEC_PER_HOUR); // 14:00
  prv_set_time(nap_start);
  prv_battery(70, false);
  activity_sleep_battery_start(nap_start);
  const time_t nap_end = nap_start + PBL_SEC_PER_HOUR;
  prv_set_time(nap_end);
  prv_battery(69, false);
  activity_sleep_battery_end(nap_end);

  // An end without an active start (for example after a reboot) while the daytime slot is
  // current must not move the nap into previous and overwrite the night.
  const time_t lost_start_end = s_day_start + (44 * PBL_SEC_PER_HOUR); // 20:00
  prv_set_time(lost_start_end);
  prv_battery(68, false);
  activity_sleep_battery_end(lost_start_end);

  ActivitySleepBattery night1;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(night1_end), night1_start, night1_end,
                                             &night1));
  pbl_test_assert(night1.has_start);
  pbl_test_assert_eq(night1.start_percent, 84);
  pbl_test_assert(night1.has_end);
  pbl_test_assert_eq(night1.end_percent, 80);
}

PBL_TEST(activity_sleep_battery, previous_night_survives_new_night) {
  const time_t start1 = s_now;
  activity_sleep_battery_start(start1);
  const time_t end1 = start1 + 7 * PBL_SEC_PER_HOUR;
  prv_set_time(end1);
  prv_battery(80, false);
  activity_sleep_battery_end(end1);

  const time_t start2 = end1 + 16 * PBL_SEC_PER_HOUR;
  prv_set_time(start2);
  prv_battery(79, false);
  activity_sleep_battery_start(start2);
  const time_t end2 = start2 + 7 * PBL_SEC_PER_HOUR;
  prv_set_time(end2);
  prv_battery(74, false);
  activity_sleep_battery_end(end2);

  ActivitySleepBattery night1;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end1), start1, end1, &night1));
  pbl_test_assert(night1.has_start);
  pbl_test_assert_eq(night1.start_percent, 84);
  pbl_test_assert(night1.has_end);
  pbl_test_assert_eq(night1.end_percent, 80);

  ActivitySleepBattery night2;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end2), start2, end2, &night2));
  pbl_test_assert(night2.has_start);
  pbl_test_assert_eq(night2.start_percent, 79);
  pbl_test_assert(night2.has_end);
  pbl_test_assert_eq(night2.end_percent, 74);
}

PBL_TEST(activity_sleep_battery, reboot_during_sleep_loses_start_not_end) {
  const time_t start = s_now;
  const time_t reboot = start + 3 * PBL_SEC_PER_HOUR;
  // Storage lost and the watch booted mid-sleep: no fresh start reading may be taken.
  pbl_fs_format("/");
  fake_rtc_init(0, reboot);
  pbl_realtime_set(reboot);
  prv_battery(70, false);
  activity_sleep_battery_start(start);
  const time_t end = start + 7 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(78, false);
  activity_sleep_battery_end(end);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(!battery.has_start);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 78);
}

PBL_TEST(activity_sleep_battery, end_without_start_is_kept) {
  const time_t end = s_now + 4 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(66, false);
  activity_sleep_battery_end(end);

  const time_t night_start = end - 6 * PBL_SEC_PER_HOUR;
  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), night_start, end, &battery));
  pbl_test_assert(!battery.has_start);
  pbl_test_assert(battery.has_end);
  pbl_test_assert_eq(battery.end_percent, 66);
}

PBL_TEST(activity_sleep_battery, charger_event_reads_file_once_per_active_slot) {
  const time_t start = s_now;
  activity_sleep_battery_start(start);
  activity_sleep_battery_charger_plugged();
  const uint32_t reads = fake_flash_read_count();
  const uint32_t writes = fake_flash_write_count();

  activity_sleep_battery_charger_plugged();
  activity_sleep_battery_charger_plugged();
  pbl_test_assert_eq(fake_flash_read_count(), reads);
  pbl_test_assert_eq(fake_flash_write_count(), writes);

  // The charger is still recorded for the night: the end level is discarded.
  const time_t end = start + 6 * PBL_SEC_PER_HOUR;
  prv_set_time(end);
  prv_battery(96, false);
  activity_sleep_battery_end(end);
  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end), start, end, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert(!battery.has_end);
}

PBL_TEST(activity_sleep_battery, charger_event_without_active_slot_reads_file_once) {
  activity_sleep_battery_charger_plugged();
  const uint32_t reads = fake_flash_read_count();
  activity_sleep_battery_charger_plugged();
  activity_sleep_battery_charger_plugged();
  pbl_test_assert_eq(fake_flash_read_count(), reads);
}

PBL_TEST(activity_sleep_battery, charger_seen_resets_for_next_night) {
  const time_t start1 = s_now;
  prv_battery(84, false);
  activity_sleep_battery_start(start1);
  activity_sleep_battery_charger_plugged();
  const time_t end1 = start1 + 6 * PBL_SEC_PER_HOUR;
  prv_set_time(end1);
  prv_battery(90, false);
  activity_sleep_battery_end(end1);

  const time_t start2 = end1 + 16 * PBL_SEC_PER_HOUR;
  prv_set_time(start2);
  prv_battery(80, false);
  activity_sleep_battery_start(start2);
  activity_sleep_battery_charger_plugged();
  const time_t end2 = start2 + 5 * PBL_SEC_PER_HOUR;
  prv_set_time(end2);
  prv_battery(70, false);
  activity_sleep_battery_end(end2);

  ActivitySleepBattery battery;
  pbl_test_assert(activity_sleep_battery_get(time_util_get_day(end2), start2, end2, &battery));
  pbl_test_assert(battery.has_start);
  pbl_test_assert_eq(battery.start_percent, 80);
  pbl_test_assert(!battery.has_end);
}
