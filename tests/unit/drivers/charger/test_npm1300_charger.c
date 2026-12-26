/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>

#include <pbl/drivers/intc.h>
#include <pbl/drivers/mfd/npm1300.h>
#include <pbl/drivers/power/charger/npm1300.h>
#include <pbl/kernel/work.h>

#include <pbl_test.h>

#define REG_DISCHG_MSB 0x030AU
#define REG_DISCHG_LSB 0x030BU

static struct pbl_mfd_npm1300 s_pmic;
static struct pbl_charger_npm1300_data s_data;
static struct pbl_charger_npm1300 s_chg;

static int s_fail_reg;
static int s_write_count;
static int s_last_msb;
static int s_last_lsb;

// Stubs for the PMIC core and the rest of the charger class.

void pbl_mfd_npm1300_lock(const struct pbl_mfd_npm1300 *pmic) {
  pbl_test_assert(pmic == &s_pmic);
}

void pbl_mfd_npm1300_unlock(const struct pbl_mfd_npm1300 *pmic) {
  pbl_test_assert(pmic == &s_pmic);
}

int pbl_mfd_npm1300_read(const struct pbl_mfd_npm1300 *pmic, uint16_t reg, uint8_t *val) {
  (void)pmic;
  (void)reg;
  *val = 0U;
  return -ENOTSUP;
}

int pbl_mfd_npm1300_write(const struct pbl_mfd_npm1300 *pmic, uint16_t reg, uint8_t val) {
  pbl_test_assert(pmic == &s_pmic);
  s_write_count++;
  if (reg == s_fail_reg) {
    return -EIO;
  }
  if (reg == REG_DISCHG_MSB) {
    s_last_msb = val;
  } else if (reg == REG_DISCHG_LSB) {
    s_last_lsb = val;
  }
  return 0;
}

int pbl_intc_request(const struct pbl_irq_spec *spec, pbl_intc_handler_t handler, void *arg) {
  (void)spec;
  (void)handler;
  (void)arg;
  return 0;
}

int pbl_intc_enable(const struct pbl_irq_spec *spec) {
  (void)spec;
  return 0;
}

int pbl_intc_free(const struct pbl_irq_spec *spec) {
  (void)spec;
  return 0;
}

bool pbl_sys_work_call_from_isr(pbl_work_call_fn_t fn, void *data) {
  (void)fn;
  (void)data;
  return true;
}

void pbl_charger_report_online_changed(const struct pbl_charger *charger) {
  (void)charger;
}

PBL_TEST_SETUP(npm1300_charger) {
  s_pmic = (struct pbl_mfd_npm1300){};
  s_data = (struct pbl_charger_npm1300_data){.chg = &s_chg, .dischg_limit_ma = 200U};
  s_chg = (struct pbl_charger_npm1300){
    .charger = {.dev = {.parent = &s_pmic.dev}},
    .cfg = {.dischg_limit_ma = 200U},
    .data = &s_data,
  };
  s_fail_reg = 0;
  s_write_count = 0;
  s_last_msb = -1;
  s_last_lsb = -1;
}

PBL_TEST(npm1300_charger, same_limit_is_not_rewritten) {
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, false), 0);
  pbl_test_assert_eq(s_write_count, 0);
}

PBL_TEST(npm1300_charger, partial_write_is_written_again) {
  /* The low byte fails after the high byte went out: the limit is not known to be set. */
  s_fail_reg = REG_DISCHG_LSB;
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, true), -EIO);
  pbl_test_assert_eq(s_write_count, 2);
  pbl_test_assert_eq(s_data.dischg_limit_ma, 0U);

  /* Going back to the old limit must write both registers, not skip it. */
  s_fail_reg = 0;
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, false), 0);
  pbl_test_assert_eq(s_write_count, 4);
  pbl_test_assert_eq(s_last_msb, 42);
  pbl_test_assert_eq(s_last_lsb, 0);
  pbl_test_assert_eq(s_data.dischg_limit_ma, 200U);
}

PBL_TEST(npm1300_charger, high_load_retries_after_failure) {
  s_fail_reg = REG_DISCHG_MSB;
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, true), -EIO);
  pbl_test_assert_eq(s_data.dischg_limit_ma, 0U);

  s_fail_reg = 0;
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, true), 0);
  pbl_test_assert_eq(s_last_msb, 207);
  pbl_test_assert_eq(s_last_lsb, 1);
  pbl_test_assert_eq(s_data.dischg_limit_ma, 1000U);

  /* Once set, asking again does not write. */
  const int writes = s_write_count;
  pbl_test_assert_eq(pbl_charger_npm1300_ops.set_high_load(&s_chg.charger, true), 0);
  pbl_test_assert_eq(s_write_count, writes);
}
