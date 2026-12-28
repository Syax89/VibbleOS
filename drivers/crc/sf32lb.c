/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <inttypes.h>
#include <string.h>

#include <pbl/devicetree.h>
#include <pbl/drivers/crc/driver.h>
#include <pbl/drivers/crc/sf32lb.h>
#include <pbl/kernel/compiler.h>
#include <pbl/kernel/delay.h>
#include <pbl/kernel/irq.h>
#include <pbl/kernel/mmio.h>
#include <pbl/logging/logging.h>
#include <pbl/util/bitops.h>
#include <pbl/util/misc.h>

#include <hardware/sf32lb52_crc.h>

PBL_LOG_MODULE_DECLARE(driver_crc, CONFIG_DRIVER_CRC_LOG_LEVEL);

#define CRC32_POLY 0x04C11DB7U

#define CR_CRC32_LEGACY                                       \
  (PBL_FIELD_PREP(CRC_CR_POLYSIZE_MASK, CRC_CR_POLYSIZE_32) | \
   PBL_FIELD_PREP(CRC_CR_DATASIZE_MASK, CRC_CR_DATASIZE_32))
#define CR_CRC32 \
  (CR_CRC32_LEGACY | PBL_FIELD_PREP(CRC_CR_REV_IN_MASK, CRC_CR_REV_IN_BYTE) | CRC_CR_REV_OUT)

// Longest run fed to the unit with interrupts locked
#define BURST_LEN 256U

// A word takes well under a microsecond; wait generously before giving up on the unit
#define DONE_TIMEOUT_US 1000U

enum algo {
  ALGO_CRC32,
  ALGO_CRC32_LEGACY,
};

static inline uint32_t prv_getreg(const struct pbl_crc_sf32lb *unit, uint32_t offset) {
  return pbl_readl(unit->base + offset);
}

static inline void prv_putreg(const struct pbl_crc_sf32lb *unit, uint32_t offset, uint32_t value) {
  pbl_writel(value, unit->base + offset);
}

// The unit is usually done within a few reads, while building a deadline costs a 64-bit division:
// only build one when it is not.
#define DONE_FAST_READS 8

static inline int prv_wait_done(const struct pbl_crc_sf32lb *unit) {
  for (int i = 0; i < DONE_FAST_READS; i++) {
    if ((prv_getreg(unit, SF32LB52_CRC_SR_OFFSET) & CRC_SR_DONE) != 0U) {
      return 0;
    }
  }

  return PBL_POLL_BUSY_US((prv_getreg(unit, SF32LB52_CRC_SR_OFFSET) & CRC_SR_DONE) != 0U, 1U,
                          DONE_TIMEOUT_US);
}

// Processes a whole burst or nothing: on timeout the unit may have consumed part of the burst,
// so the caller keeps the previous value and the whole burst is left to software.
static int prv_burst(const struct pbl_crc_sf32lb *unit, enum algo algo, uint32_t value,
                     const uint8_t *data, size_t len, uint32_t *result) {
  // The unit keeps its register unreflected: a reflected CRC-32 resumes from the bit-reversed
  // complement of its output.
  const uint32_t cr = (algo == ALGO_CRC32) ? CR_CRC32 : CR_CRC32_LEGACY;

  prv_putreg(unit, SF32LB52_CRC_POL_OFFSET, CRC32_POLY);
  prv_putreg(unit, SF32LB52_CRC_INIT_OFFSET, (algo == ALGO_CRC32) ? pbl_bitrev32(~value) : value);
  prv_putreg(unit, SF32LB52_CRC_CR_OFFSET, cr);
  prv_putreg(unit, SF32LB52_CRC_CR_OFFSET, cr | CRC_CR_RESET);

  for (size_t i = 0; i < len; i += 4) {
    uint32_t word;
    memcpy(&word, &data[i], sizeof(word));
    // The unit consumes words in memory order; the legacy checksum takes each one MSB first.
    prv_putreg(unit, SF32LB52_CRC_DR_OFFSET, (algo == ALGO_CRC32) ? word : PBL_BSWAP32(word));
    const int ret = prv_wait_done(unit);
    if (ret != 0) {
      return ret;
    }
  }

  value = prv_getreg(unit, SF32LB52_CRC_DR_OFFSET);
  *result = (algo == ALGO_CRC32) ? ~value : value;

  return 0;
}

static size_t prv_compute(const struct pbl_crc_sf32lb *unit, enum algo algo, uint32_t *value,
                          const void *data, size_t len) {
  const uint8_t *bytes = data;
  const size_t total = len & ~(size_t)3;
  size_t done = 0;

  // The gate is shared and counted: it stays open across the bursts of a call
  if (total == 0U || pbl_clk_enable(&unit->clk) != 0) {
    return 0;
  }

  while (done < total) {
    const size_t burst = (total - done < BURST_LEN) ? (total - done) : BURST_LEN;
    uint32_t next = *value;

    pbl_irq_lock();
    const int ret = prv_burst(unit, algo, *value, &bytes[done], burst, &next);
    pbl_irq_unlock();
    if (ret != 0) {
      break;
    }
    *value = next;
    done += burst;
  }

  pbl_clk_disable(&unit->clk);

  return done;
}

static int prv_check(const struct pbl_crc_sf32lb *unit, enum algo algo, uint32_t init,
                     uint32_t expected) {
  static const char vector[] = "0123456789abcdef";
  const size_t len = sizeof(vector) - 1;

  uint32_t whole = init;
  prv_compute(unit, algo, &whole, vector, len);

  uint32_t resumed = init;
  prv_compute(unit, algo, &resumed, vector, len / 2);
  prv_compute(unit, algo, &resumed, &vector[len / 2], len / 2);

  if ((whole != expected) || (resumed != expected)) {
    PBL_LOG_ERR("CRC unit self-test failed (algo %d): 0x%08" PRIx32 "/0x%08" PRIx32
                ", expected 0x%08" PRIx32,
                algo, whole, resumed, expected);
    return -EIO;
  }

  return 0;
}

static int prv_init(const struct pbl_crc *crc) {
  const struct pbl_crc_sf32lb *unit = PBL_CONTAINER_OF(crc, const struct pbl_crc_sf32lb, crc);
  int ret;

  ret = prv_check(unit, ALGO_CRC32, 0, 0x68c4f033U);
  if (ret != 0) {
    return ret;
  }

  return prv_check(unit, ALGO_CRC32_LEGACY, 0xffffffffU, 0x50b663c0U);
}

static size_t prv_crc32(const struct pbl_crc *crc, uint32_t *value, const void *data, size_t len) {
  return prv_compute(PBL_CONTAINER_OF(crc, const struct pbl_crc_sf32lb, crc), ALGO_CRC32, value,
                     data, len);
}

static size_t prv_crc32_legacy(const struct pbl_crc *crc, uint32_t *reg, const void *data,
                               size_t len) {
  return prv_compute(PBL_CONTAINER_OF(crc, const struct pbl_crc_sf32lb, crc), ALGO_CRC32_LEGACY,
                     reg, data, len);
}

const struct pbl_crc_ops pbl_crc_sf32lb_ops = {
  .init = prv_init,
  .crc32 = prv_crc32,
  .crc32_legacy = prv_crc32_legacy,
};

#include PBL_DT_INSTANCES(sifli_sf32lb52_crc)
