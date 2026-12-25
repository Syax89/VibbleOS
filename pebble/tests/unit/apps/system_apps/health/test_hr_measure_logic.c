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
