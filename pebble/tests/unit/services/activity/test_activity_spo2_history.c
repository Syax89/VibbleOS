/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/fs/fs.h>
#include <pbl/kernel/time.h>
#include <pbl/settings/settings.h>
#include <pbl/util/units.h>

#include <fake_pfs.h>
#include <fake_rtc.h>
#include <fake_spi_flash.h>
#include <pbl_test.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/activity/activity_spo2_history.h>
#include <pebble/services/time.h>

// Setup and Teardown
////////////////////////////////////

static const time_t s_day_start = 1735689600; // 2025-01-01 00:00 UTC

//! The archive as version 1 laid it out in the settings file, before it grew past 192 readings
typedef struct PBL_PACKED {
  uint16_t version;
  uint32_t day;
  uint16_t count;
  uint8_t min_percent;
  uint8_t max_percent;
  uint16_t num_readings;
  uint32_t last_utc_sec;
  uint8_t last_percent;
  ActivitySpO2Reading readings[192];
} OldHistoryRecord;

static const uint32_t s_history_key = 0x53504f32U;

PBL_TEST_SETUP(activity_spo2_history) {
  TimezoneInfo tz_info = {
    .tm_zone = "UTC",
    .tm_gmtoff = 0,
  };
  time_util_update_timezone(&tz_info, 0, 0);
  fake_rtc_init(0, s_day_start);
  fake_spi_flash_init(0, 0x1000000);
  fake_pfs_mount();
  pbl_fs_format("/");
}

PBL_TEST_TEARDOWN(activity_spo2_history) {
}

// Helpers
////////////////////////////////////

static void prv_expect_today(ActivitySpO2History *history) {
  ActivitySpO2History loaded;
  pbl_test_assert(activity_spo2_history_get(&loaded, pbl_realtime()));
  *history = loaded;
}

// Tests
////////////////////////////////////

PBL_TEST(activity_spo2_history, empty) {
  ActivitySpO2History history;
  pbl_test_assert(activity_spo2_history_get(&history, pbl_realtime()));
  pbl_test_assert_eq(history.count, 0);
  pbl_test_assert_eq(history.num_readings, 0);
  pbl_test_assert_eq(history.last_utc_sec, 0);
  pbl_test_assert_eq(history.last_percent, 0);
}

PBL_TEST(activity_spo2_history, record_and_persist) {
  const time_t t = s_day_start + 8 * PBL_SEC_PER_HOUR + 5 * PBL_SEC_PER_MIN;
  pbl_test_assert(activity_spo2_history_record(97, t, t));

  // Reading the file again is what a reboot does: the module keeps no cached copy
  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 1);
  pbl_test_assert_eq(history.num_readings, 1);
  pbl_test_assert_eq(history.min_percent, 97);
  pbl_test_assert_eq(history.max_percent, 97);
  pbl_test_assert_eq(history.last_percent, 97);
  pbl_test_assert_eq(history.last_utc_sec, (uint32_t)t);
  pbl_test_assert_eq(history.readings[0].utc_sec, (uint32_t)t);
  pbl_test_assert_eq(history.readings[0].percent, 97);
}

PBL_TEST(activity_spo2_history, ignores_invalid) {
  pbl_test_assert(!activity_spo2_history_record(0, pbl_realtime(), pbl_realtime()));
  pbl_test_assert(!activity_spo2_history_record(101, pbl_realtime(), pbl_realtime()));
  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 0);
}

PBL_TEST(activity_spo2_history, same_window_updates_entry) {
  const time_t t = s_day_start + 9 * PBL_SEC_PER_HOUR;
  pbl_test_assert(activity_spo2_history_record(95, t, t));
  pbl_test_assert(activity_spo2_history_record(97, t + 15, t));

  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 1);
  pbl_test_assert_eq(history.num_readings, 1);
  pbl_test_assert_eq(history.min_percent, 97);
  pbl_test_assert_eq(history.max_percent, 97);
  pbl_test_assert_eq(history.last_percent, 97);
  pbl_test_assert_eq(history.last_utc_sec, (uint32_t)(t + 15));
  pbl_test_assert_eq(history.readings[0].percent, 97);
}

PBL_TEST(activity_spo2_history, new_window_right_after_old_one_is_kept) {
  const time_t t = s_day_start + 9 * PBL_SEC_PER_HOUR;
  pbl_test_assert(activity_spo2_history_record(95, t, t - 30));
  // A second measurement starts 30 seconds after the first reading ended
  pbl_test_assert(activity_spo2_history_record(97, t + 30, t + 20));

  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 2);
  pbl_test_assert_eq(history.num_readings, 2);
  pbl_test_assert_eq(history.readings[0].percent, 95);
  pbl_test_assert_eq(history.readings[1].percent, 97);
  pbl_test_assert_eq(history.min_percent, 95);
  pbl_test_assert_eq(history.max_percent, 97);
  pbl_test_assert_eq(history.last_percent, 97);
}

PBL_TEST(activity_spo2_history, separate_windows_keep_range) {
  const time_t t = s_day_start + 10 * PBL_SEC_PER_HOUR;
  pbl_test_assert(activity_spo2_history_record(95, t, t));
  pbl_test_assert(
      activity_spo2_history_record(99, t + 10 * PBL_SEC_PER_MIN, t + 10 * PBL_SEC_PER_MIN - 30));
  pbl_test_assert(
      activity_spo2_history_record(97, t + 20 * PBL_SEC_PER_MIN, t + 20 * PBL_SEC_PER_MIN - 30));

  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 3);
  pbl_test_assert_eq(history.num_readings, 3);
  pbl_test_assert_eq(history.min_percent, 95);
  pbl_test_assert_eq(history.max_percent, 99);
  pbl_test_assert_eq(history.last_percent, 97);
  pbl_test_assert_eq(history.readings[0].percent, 95);
  pbl_test_assert_eq(history.readings[1].percent, 99);
  pbl_test_assert_eq(history.readings[2].percent, 97);
}

PBL_TEST(activity_spo2_history, new_day_ignores_old_readings) {
  const time_t t = s_day_start + 23 * PBL_SEC_PER_HOUR;
  pbl_test_assert(activity_spo2_history_record(96, t, t));

  const time_t next_day = s_day_start + PBL_SEC_PER_DAY;
  pbl_realtime_set(next_day);
  ActivitySpO2History history;
  pbl_test_assert(activity_spo2_history_get(&history, next_day));
  pbl_test_assert_eq(history.count, 0);
  pbl_test_assert_eq(history.num_readings, 0);

  pbl_test_assert(
      activity_spo2_history_record(98, next_day + PBL_SEC_PER_HOUR, next_day + PBL_SEC_PER_HOUR));
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 1);
  pbl_test_assert_eq(history.min_percent, 98);
  pbl_test_assert_eq(history.max_percent, 98);
  pbl_test_assert_eq(history.readings[0].utc_sec, (uint32_t)(next_day + PBL_SEC_PER_HOUR));
}

PBL_TEST(activity_spo2_history, full_archive_keeps_count_and_range) {
  const uint32_t total = ACTIVITY_SPO2_HISTORY_MAX_READINGS + 8;
  const time_t step = 3 * PBL_SEC_PER_MIN; // strictly more than the same-window gap
  const time_t start = s_day_start + PBL_SEC_PER_HOUR;
  for (uint32_t i = 0; i < total; i++) {
    const uint8_t percent = 90 + (i % 9);
    pbl_test_assert(activity_spo2_history_record(percent, start + i * step, start + i * step - 10));
  }

  ActivitySpO2History history;
  pbl_test_assert(activity_spo2_history_get(&history, start + total * step));
  pbl_test_assert_eq(history.count, total);
  pbl_test_assert_eq(history.num_readings, ACTIVITY_SPO2_HISTORY_MAX_READINGS);
  pbl_test_assert_eq(history.min_percent, 90);
  pbl_test_assert_eq(history.max_percent, 98);
  // The oldest stored readings were not overwritten
  pbl_test_assert_eq(history.readings[0].percent, 90);
  pbl_test_assert_eq(history.readings[ACTIVITY_SPO2_HISTORY_MAX_READINGS - 1].percent,
                     90 + ((ACTIVITY_SPO2_HISTORY_MAX_READINGS - 1) % 9));
  // The latest reading is still reported even though the array is full
  pbl_test_assert_eq(history.last_percent, 90 + ((total - 1) % 9));
  pbl_test_assert_eq(history.last_utc_sec, (uint32_t)(start + (total - 1) * step));
}

PBL_TEST(activity_spo2_history, upgrades_v1_record_and_keeps_todays_readings) {
  const time_t t = s_day_start + 8 * PBL_SEC_PER_HOUR;
  OldHistoryRecord old = {
    .version = 1,
    .day = (uint32_t)time_util_get_day(t),
    .count = 2,
    .min_percent = 94,
    .max_percent = 97,
    .num_readings = 2,
    .last_utc_sec = (uint32_t)(t + 10 * PBL_SEC_PER_MIN),
    .last_percent = 97,
    .readings = {
      {.utc_sec = (uint32_t)t, .percent = 94},
      {.utc_sec = (uint32_t)(t + 10 * PBL_SEC_PER_MIN), .percent = 97},
    },
  };
  struct pbl_settings_file file;
  pbl_test_assert_eq(pbl_settings_open(&file, "/spo2_history", 2048), 0);
  pbl_test_assert_eq(
      pbl_settings_set(&file, &s_history_key, sizeof(s_history_key), &old, sizeof(old)), 0);
  pbl_settings_close(&file);

  ActivitySpO2History history;
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 2);
  pbl_test_assert_eq(history.num_readings, 2);
  pbl_test_assert_eq(history.min_percent, 94);
  pbl_test_assert_eq(history.max_percent, 97);
  pbl_test_assert_eq(history.last_percent, 97);
  pbl_test_assert_eq(history.readings[0].percent, 94);
  pbl_test_assert_eq(history.readings[1].percent, 97);

  // The next reading saves the enlarged layout and keeps the readings upgraded above
  const time_t next = t + 20 * PBL_SEC_PER_MIN;
  pbl_test_assert(activity_spo2_history_record(98, next, next - 10));
  prv_expect_today(&history);
  pbl_test_assert_eq(history.count, 3);
  pbl_test_assert_eq(history.num_readings, 3);
  pbl_test_assert_eq(history.min_percent, 94);
  pbl_test_assert_eq(history.max_percent, 98);
  pbl_test_assert_eq(history.readings[2].percent, 98);
}

PBL_TEST(activity_spo2_history, last_reading_empty) {
  ActivitySpO2Reading last;
  pbl_test_assert(!activity_spo2_history_get_last(&last));
  pbl_test_assert_eq(last.percent, 0);
}

//! The last reading is read from the file (as after a reboot) and outlives midnight, while
//! today's history starts empty
PBL_TEST(activity_spo2_history, last_reading_outlives_the_day) {
  const time_t t = s_day_start + 23 * PBL_SEC_PER_HOUR + 40 * PBL_SEC_PER_MIN;
  pbl_test_assert(activity_spo2_history_record(96, t, t));

  const time_t next_day = s_day_start + PBL_SEC_PER_DAY + 10 * PBL_SEC_PER_MIN;
  pbl_realtime_set(next_day);
  ActivitySpO2History history;
  pbl_test_assert(activity_spo2_history_get(&history, next_day));
  pbl_test_assert_eq(history.count, 0);

  ActivitySpO2Reading last;
  pbl_test_assert(activity_spo2_history_get_last(&last));
  pbl_test_assert_eq(last.percent, 96);
  pbl_test_assert_eq(last.utc_sec, (uint32_t)t);

  pbl_test_assert(activity_spo2_history_record(98, next_day, next_day));
  pbl_test_assert(activity_spo2_history_get_last(&last));
  pbl_test_assert_eq(last.percent, 98);
  pbl_test_assert_eq(last.utc_sec, (uint32_t)next_day);
}
