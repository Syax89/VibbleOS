/* SPDX-FileCopyrightText: 2025 STMicroelectronics */
/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: BSD-3-Clause */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @defgroup drivers_sensor_lsm6dso_wrist_tilt LSM6DSO wrist tilt
 * @ingroup drivers_sensor_lsm6dso
 * @brief Register data for the LSM6DSO wrist tilt finite state machine.
 *
 * The finite state machine program and its configuration come from STMicroelectronics'
 * st-mems-finite-state-machine example `wrist_tilt_detection_xl/lsm6dso`, used under the
 * BSD-3-Clause license (see `lsm6dso_wrist_tilt.LICENSE` in the driver directory). It uses
 * only the accelerometer, in ultra-low-power mode at 26 Hz, with the gyroscope off.
 *
 * @{
 */

/** @brief Write one sensor register. Returns true on success. */
typedef bool (*pbl_lsm6dso_reg_write_fn)(void *context, uint8_t reg, uint8_t val);

/**
 * @brief Load the wrist tilt program into the sensor.
 *
 * The program is stored with the finite state machine left disabled. Embedded register access
 * is always closed again, including when a write fails.
 *
 * @param context Passed to @p write.
 * @param write Register writer.
 * @return 0 on success, -EINVAL for a null argument, or -EIO if a write fails.
 */
int pbl_lsm6dso_wrist_tilt_load(void *context, pbl_lsm6dso_reg_write_fn write);

/**
 * @brief Enable or disable the loaded wrist tilt program and its INT1 routing.
 *
 * The caller is responsible for keeping the accelerometer at 26 Hz or faster while enabled and
 * for routing embedded function interrupts to INT1 (MD1_CFG.INT1_EMB_FUNC).
 *
 * @param context Passed to @p write.
 * @param write Register writer.
 * @param enable true to enable, false to disable.
 * @return 0 on success, -EINVAL for a null argument, or -EIO if a write fails.
 */
int pbl_lsm6dso_wrist_tilt_enable(void *context, pbl_lsm6dso_reg_write_fn write, bool enable);

/** @} */
