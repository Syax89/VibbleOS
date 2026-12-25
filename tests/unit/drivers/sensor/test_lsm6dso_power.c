/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/drivers/sensor/imu/lsm6dso.h>

#include <pbl_test.h>

PBL_TEST(lsm6dso_power, shake_watchdog_period) {
#ifdef CONFIG_VIBBLE_POWER_EXPERIMENTS
  pbl_test_assert_eq(LSM6DSO_SHAKE_WDT_PERIOD_S, 15U);
#else
  pbl_test_assert_eq(LSM6DSO_SHAKE_WDT_PERIOD_S, 5U);
#endif
}
