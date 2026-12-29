/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <apps/normal/system/health/hr_measure_logic.h>
#include <pbl_test.h>

PBL_TEST(hr_measure_logic, start_gating) {
  pbl_test_assert_eq(hr_measure_check_start(false, true), HrMeasureBlock_None);
  // The charger alert takes precedence when both apply.
  pbl_test_assert_eq(hr_measure_check_start(true, true), HrMeasureBlock_Charger);
  pbl_test_assert_eq(hr_measure_check_start(true, false), HrMeasureBlock_Charger);
  pbl_test_assert_eq(hr_measure_check_start(false, false), HrMeasureBlock_HrOff);
}

PBL_TEST(hr_measure_logic, good_reading_bounds) {
  pbl_test_assert(!hr_measure_reading_is_good(39, 100));
  pbl_test_assert(hr_measure_reading_is_good(40, 80));
  pbl_test_assert(hr_measure_reading_is_good(72, 95));
  pbl_test_assert(hr_measure_reading_is_good(200, 80));
  pbl_test_assert(!hr_measure_reading_is_good(201, 100));
  pbl_test_assert(!hr_measure_reading_is_good(72, 79));
  pbl_test_assert(!hr_measure_reading_is_good(0, 0));
}

PBL_TEST(hr_measure_logic, reading_must_be_taken_after_measurement_start) {
  pbl_test_assert(!hr_measure_sample_is_fresh(0, 1000));
  pbl_test_assert(!hr_measure_sample_is_fresh(999, 1000));
  pbl_test_assert(!hr_measure_sample_is_fresh(1000, 1000));
  pbl_test_assert(hr_measure_sample_is_fresh(1001, 1000));
}

PBL_TEST(hr_measure_logic, spo2_uncertain_reading_threshold) {
  pbl_test_assert(!hr_measure_spo2_reading_is_uncertain(0, 0));
  pbl_test_assert(!hr_measure_spo2_reading_is_uncertain(0, 60));
  pbl_test_assert(hr_measure_spo2_reading_is_uncertain(93, 0));
  pbl_test_assert(hr_measure_spo2_reading_is_uncertain(93, 79));
  pbl_test_assert(!hr_measure_spo2_reading_is_uncertain(93, 80));
  pbl_test_assert(!hr_measure_spo2_reading_is_uncertain(97, 100));
}

PBL_TEST(hr_measure_logic, spo2_progress_fills_until_timeout) {
  pbl_test_assert_eq(SPO2_MEASURE_TIMEOUT_MS, 125000);
  pbl_test_assert_eq(SPO2_MEASURE_DURATION_MS, 120000);
  pbl_test_assert(SPO2_MEASURE_DURATION_MS < SPO2_MEASURE_TIMEOUT_MS);
  pbl_test_assert_eq(hr_measure_spo2_progress_permille(0), 0);
  pbl_test_assert_eq(hr_measure_spo2_progress_permille(60000), 500);
  pbl_test_assert_eq(hr_measure_spo2_progress_permille(120000), 1000);
  pbl_test_assert_eq(hr_measure_spo2_progress_permille(125000), 1000);
  pbl_test_assert_eq(hr_measure_spo2_progress_permille(130000), 1000);
  // Never negative or over full while the bar is drawn
  pbl_test_assert(hr_measure_spo2_progress_permille(1) >= 0);
  pbl_test_assert(hr_measure_spo2_progress_permille(119999) <= 1000);
}
