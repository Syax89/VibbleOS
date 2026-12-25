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

PBL_TEST(lsm6dso_power, fifo_capacity_matches_the_batch) {
  // A ten-second batch of 25 Hz samples is 250 frames; it needs a 256-word watermark.
  const uint32_t ten_seconds = 10U * 1000U * 1000U;
  const uint32_t frame_us = 1000000U / 25U;

#ifdef CONFIG_VIBBLE_POWER_EXPERIMENTS
  pbl_test_assert_eq(LSM6DSO_FIFO_THRESHOLD, 256U);
  pbl_test_assert_eq(LSM6DSO_FIFO_SIZE, 256U);
  pbl_test_assert_eq(pbl_sensor_latency_to_frames(ten_seconds, frame_us, LSM6DSO_FIFO_SIZE), 250U);
#else
  pbl_test_assert_eq(LSM6DSO_FIFO_THRESHOLD, 128U);
  pbl_test_assert_eq(LSM6DSO_FIFO_SIZE, 128U);
  pbl_test_assert_eq(pbl_sensor_latency_to_frames(ten_seconds, frame_us, LSM6DSO_FIFO_SIZE), 128U);
#endif
}
