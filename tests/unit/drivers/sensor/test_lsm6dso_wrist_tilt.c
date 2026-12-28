/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stddef.h>

#include <pbl/drivers/sensor/imu/lsm6dso_wrist_tilt.h>

#include <pbl_test.h>

#define MAX_WRITES 128

static struct {
  uint8_t reg;
  uint8_t val;
} s_writes[MAX_WRITES];
static size_t s_num_writes;
static int s_fail_at = -1;

static bool prv_write(void *context, uint8_t reg, uint8_t val) {
  (void)context;

  if ((int)s_num_writes == s_fail_at) {
    s_fail_at = -1;
    return false;
  }
  pbl_test_assert(s_num_writes < MAX_WRITES);
  s_writes[s_num_writes].reg = reg;
  s_writes[s_num_writes].val = val;
  s_num_writes++;
  return true;
}

static bool prv_has_write(uint8_t reg, uint8_t val) {
  for (size_t i = 0; i < s_num_writes; i++) {
    if (s_writes[i].reg == reg && s_writes[i].val == val) {
      return true;
    }
  }
  return false;
}

PBL_TEST_SETUP(lsm6dso_wrist_tilt) {
  s_num_writes = 0;
  s_fail_at = -1;
}

PBL_TEST(lsm6dso_wrist_tilt, load_writes_st_program_and_closes_access) {
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_load(NULL, prv_write), 0);
  pbl_test_assert(s_num_writes > 20);
  // Embedded register access is opened and always closed again
  pbl_test_assert_eq(s_writes[0].reg, 0x01);
  pbl_test_assert_eq(s_writes[0].val, 0x80);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].reg, 0x01);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].val, 0x00);
  // FSM settings and program loader from the ST example
  pbl_test_assert(prv_has_write(0x5F, 0x4B));
  pbl_test_assert(prv_has_write(0x17, 0x40));
  // Embedded interrupts stay latched until the status is read, so a slow
  // interrupt handler cannot miss a wrist tilt pulse.
  pbl_test_assert(prv_has_write(0x17, 0x80));
  pbl_test_assert(prv_has_write(0x02, 0x11));
  pbl_test_assert(prv_has_write(0x02, 0x41));
  pbl_test_assert(prv_has_write(0x09, 0x52));
  pbl_test_assert(prv_has_write(0x09, 0x22));
  // The program is loaded but left disabled until requested
  pbl_test_assert(prv_has_write(0x46, 0x00));
  pbl_test_assert(prv_has_write(0x05, 0x00));
}

PBL_TEST(lsm6dso_wrist_tilt, load_failure_still_closes_access) {
  s_fail_at = 5;
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_load(NULL, prv_write), -EIO);
  pbl_test_assert(s_num_writes > 0);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].reg, 0x01);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].val, 0x00);
}

PBL_TEST(lsm6dso_wrist_tilt, enable_sets_fsm_bits_and_closes_access) {
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_enable(NULL, prv_write, true), 0);
  pbl_test_assert(prv_has_write(0x17, 0x80));
  pbl_test_assert(prv_has_write(0x5F, 0x4B));
  pbl_test_assert(prv_has_write(0x46, 0x01));
  pbl_test_assert(prv_has_write(0x0B, 0x01));
  pbl_test_assert(prv_has_write(0x05, 0x01));
  pbl_test_assert_eq(s_writes[0].reg, 0x01);
  pbl_test_assert_eq(s_writes[0].val, 0x80);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].reg, 0x01);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].val, 0x00);
}

PBL_TEST(lsm6dso_wrist_tilt, disable_clears_fsm_bits_and_closes_access) {
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_enable(NULL, prv_write, false), 0);
  pbl_test_assert(prv_has_write(0x17, 0x80));
  pbl_test_assert(prv_has_write(0x46, 0x00));
  pbl_test_assert(prv_has_write(0x0B, 0x00));
  pbl_test_assert(prv_has_write(0x05, 0x00));
  pbl_test_assert_eq(s_writes[0].reg, 0x01);
  pbl_test_assert_eq(s_writes[0].val, 0x80);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].reg, 0x01);
  pbl_test_assert_eq(s_writes[s_num_writes - 1].val, 0x00);
}

PBL_TEST(lsm6dso_wrist_tilt, null_writer_is_rejected) {
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_load(NULL, NULL), -EINVAL);
  pbl_test_assert_eq(pbl_lsm6dso_wrist_tilt_enable(NULL, NULL, true), -EINVAL);
}
