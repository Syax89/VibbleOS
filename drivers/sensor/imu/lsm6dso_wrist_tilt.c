/* SPDX-FileCopyrightText: 2025 STMicroelectronics */
/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * Register data derived from the STMicroelectronics finite state machine example
 * "Wrist tilt detection with accelerometer only" for the LSM6DSO:
 * https://github.com/STMicroelectronics/st-mems-finite-state-machine
 *   examples/wrist_tilt_detection_xl/lsm6dso/lsm6dso_wrist_tilt_xl.json
 *   examples/wrist_tilt_detection_xl/lsm6dso/lsm6dso_wrist_tilt_xl.h
 * Licensed under the BSD-3-Clause license; see lsm6dso_wrist_tilt.LICENSE in this directory.
 * The downloaded configuration is data only. Defaults: tilt angle 10 degrees (0.174 g),
 * tilt time 230 ms, de-wrist-tilt time 500 ms; 26 Hz accelerometer, gyroscope off.
 */

#include <errno.h>
#include <stddef.h>

#include <pbl/drivers/sensor/imu/lsm6dso_wrist_tilt.h>

struct lsm6dso_reg_op {
  uint8_t reg;
  uint8_t val;
};

// Registers below are in the embedded functions page where FUNC_CFG_ACCESS is 0x80.
// The trailing normal-page writes from the ST example (CTRL1_XL and timing registers,
// FIFO, TAP, etc.) are deliberately left to the driver so its settings stay in effect.
static const struct lsm6dso_reg_op s_wrist_tilt_setup[] = {
  {0x01, 0x80}, // FUNC_CFG_ACCESS: access embedded functions registers
  {0x04, 0x00}, // EMB_FUNC_EN_A
  {0x05, 0x00}, // EMB_FUNC_EN_B
  {0x17, 0x40}, // PAGE_RW: page write
  {0x02, 0x11}, // PAGE_SEL: page 1 (FSM related registers)
  {0x08, 0x7A}, // PAGE_ADDRESS: FSM_LC_TIMEOUT_L
  {0x09, 0x00}, // FSM_LC_TIMEOUT_L
  {0x09, 0x00}, // FSM_LC_TIMEOUT_H
  {0x08, 0x7C}, // PAGE_ADDRESS: FSM_PROGRAMS
  {0x09, 0x01}, // FSM_PROGRAMS
  {0x08, 0x7E}, // PAGE_ADDRESS: FSM_START_ADD_L
  {0x09, 0x00}, // FSM_START_ADD_L
  {0x09, 0x04}, // FSM_START_ADD_H
  {0x02, 0x41}, // PAGE_SEL: page 4 (FSM start address)
  {0x08, 0x00}, // PAGE_ADDRESS: 0
  {0x09, 0x52}, // FSM1 CONFIG_A
  {0x09, 0x00}, // FSM1 CONFIG_B
  {0x09, 0x14}, // FSM1 SIZE
  {0x09, 0x00}, // FSM1 SETTINGS
  {0x09, 0x00}, // FSM1 RESET_POINTER
  {0x09, 0x00}, // FSM1 PROGRAM_POINTER
  {0x09, 0x8E}, // FSM1 THRESH1_LSB
  {0x09, 0x31}, // FSM1 THRESH1_MSB
  {0x09, 0x20}, // FSM1 MASKA
  {0x09, 0x00}, // FSM1 TMASKA
  {0x09, 0x00}, // FSM1 TC_LSB
  {0x09, 0x0D}, // FSM1 TIMER3
  {0x09, 0x06}, // FSM1 TIMER4
  {0x09, 0x23}, // FSM1 SINMUX
  {0x09, 0x00}, // FSM1 SINMUX parameter 1
  {0x09, 0x53}, // FSM1 GNTH1 | TI3
  {0x09, 0x33}, // FSM1 SRP
  {0x09, 0x74}, // FSM1 LNTH1 | TI4
  {0x09, 0x44}, // FSM1 CRP
  {0x09, 0x22}, // FSM1 CONTREL
  {0x17, 0x80}, // PAGE_RW: page write off, latched embedded interrupt mode
  {0x5F, 0x4B}, // EMB_FUNC_ODR_CFG_B: FSM at 26 Hz
  {0x47, 0x00}, // FSM_ENABLE_B
  {0x0C, 0x00}, // FSM_INT1_B
  {0x0F, 0x00}, // FSM_INT2_A
  {0x10, 0x00}, // FSM_INT2_B
  {0x0A, 0x00}, // EMB_FUNC_INT1
  {0x0E, 0x00}, // EMB_FUNC_INT2
  {0x04, 0x00}, // EMB_FUNC_EN_A
  {0x46, 0x00}, // FSM_ENABLE_A: enabled only when requested
  {0x0B, 0x00}, // FSM_INT1_A
  {0x05, 0x00}, // EMB_FUNC_EN_B: FSM enabled only when requested
  {0x01, 0x00}, // FUNC_CFG_ACCESS: normal registers
};

static const struct lsm6dso_reg_op s_wrist_tilt_enable[] = {
  {0x01, 0x80}, // FUNC_CFG_ACCESS: access embedded functions registers
  {0x17, 0x80}, // PAGE_RW: page write off, latched embedded interrupt mode
  {0x5F, 0x4B}, // EMB_FUNC_ODR_CFG_B: FSM at 26 Hz
  {0x46, 0x01}, // FSM_ENABLE_A: FSM1
  {0x47, 0x00}, // FSM_ENABLE_B
  {0x0B, 0x01}, // FSM_INT1_A: FSM1 on INT1
  {0x0C, 0x00}, // FSM_INT1_B
  {0x0F, 0x00}, // FSM_INT2_A
  {0x10, 0x00}, // FSM_INT2_B
  {0x0A, 0x00}, // EMB_FUNC_INT1
  {0x0E, 0x00}, // EMB_FUNC_INT2
  {0x04, 0x00}, // EMB_FUNC_EN_A
  {0x05, 0x01}, // EMB_FUNC_EN_B: enable FSM
  {0x01, 0x00}, // FUNC_CFG_ACCESS: normal registers
};

static const struct lsm6dso_reg_op s_wrist_tilt_disable[] = {
  {0x01, 0x80}, // FUNC_CFG_ACCESS: access embedded functions registers
  {0x17, 0x80}, // PAGE_RW: page write off, latched embedded interrupt mode
  {0x05, 0x00}, // EMB_FUNC_EN_B: disable FSM
  {0x46, 0x00}, // FSM_ENABLE_A
  {0x47, 0x00}, // FSM_ENABLE_B
  {0x0B, 0x00}, // FSM_INT1_A
  {0x0C, 0x00}, // FSM_INT1_B
  {0x0F, 0x00}, // FSM_INT2_A
  {0x10, 0x00}, // FSM_INT2_B
  {0x0A, 0x00}, // EMB_FUNC_INT1
  {0x0E, 0x00}, // EMB_FUNC_INT2
  {0x04, 0x00}, // EMB_FUNC_EN_A
  {0x01, 0x00}, // FUNC_CFG_ACCESS: normal registers
};

static int prv_write_sequence(void *context, pbl_lsm6dso_reg_write_fn write,
                              const struct lsm6dso_reg_op *ops, size_t num_ops) {
  bool ok = true;

  for (size_t i = 0; i < num_ops; i++) {
    if (!write(context, ops[i].reg, ops[i].val)) {
      ok = false;
      break;
    }
  }

  if (!ok) {
    // Never leave embedded register access open on a partial write.
    (void)write(context, 0x01, 0x00);
    return -EIO;
  }

  return 0;
}

int pbl_lsm6dso_wrist_tilt_load(void *context, pbl_lsm6dso_reg_write_fn write) {
  if (write == NULL) {
    return -EINVAL;
  }

  return prv_write_sequence(context, write, s_wrist_tilt_setup,
                            sizeof(s_wrist_tilt_setup) / sizeof(s_wrist_tilt_setup[0]));
}

int pbl_lsm6dso_wrist_tilt_enable(void *context, pbl_lsm6dso_reg_write_fn write, bool enable) {
  if (write == NULL) {
    return -EINVAL;
  }

  if (enable) {
    return prv_write_sequence(context, write, s_wrist_tilt_enable,
                              sizeof(s_wrist_tilt_enable) / sizeof(s_wrist_tilt_enable[0]));
  }

  return prv_write_sequence(context, write, s_wrist_tilt_disable,
                            sizeof(s_wrist_tilt_disable) / sizeof(s_wrist_tilt_disable[0]));
}
