/* SPDX-FileCopyrightText: 2025 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stdint.h>

#include <pbl/devicetree.h>
#include <pbl/drivers/syscon.h>
#include <pbl/drivers/watchdog/driver.h>
#include <pbl/drivers/watchdog/sf32lb.h>
#include <pbl/kernel/delay.h>
#include <pbl/kernel/mmio.h>
#include <pbl/util/misc.h>

#ifdef CONFIG_SOC_SF32LB57
#include <hardware/sf32lb57_pmuc.h>
#include <hardware/sf32lb57_wdt.h>

#define WDT(reg)  SF32LB57_WDT_##reg##_OFFSET
#define PMUC(reg) SF32LB57_PMUC_##reg##_OFFSET
#else
#include <hardware/sf32lb52_hpsys_cfg.h>
#include <hardware/sf32lb52_pmuc.h>
#include <hardware/sf32lb52_wdt.h>

#define WDT(reg)  SF32LB52_WDT_##reg##_OFFSET
#define PMUC(reg) SF32LB52_PMUC_##reg##_OFFSET
#endif

#define WDT_CMD_TIMEOUT_US 48000U

static inline const struct pbl_watchdog_sf32lb *prv_sf32lb(const struct pbl_watchdog *wdt) {
  return PBL_CONTAINER_OF(wdt, const struct pbl_watchdog_sf32lb, wdt);
}

static int prv_command(const struct pbl_watchdog_sf32lb *sf32lb, uint32_t cmd, bool active) {
  pbl_writel(cmd, sf32lb->base + WDT(CCR));

  return PBL_POLL_BUSY_US(((pbl_readl(sf32lb->base + WDT(SR)) & WDT_SR_WDT_ACTIVE) != 0U) == active,
                          1U, WDT_CMD_TIMEOUT_US);
}

static bool prv_is_running(const struct pbl_watchdog *wdt) {
  const struct pbl_watchdog_sf32lb *sf32lb = prv_sf32lb(wdt);

  return (pbl_readl(sf32lb->base + WDT(SR)) & WDT_SR_WDT_ACTIVE) != 0U;
}

static int prv_start(const struct pbl_watchdog *wdt) {
  return prv_command(prv_sf32lb(wdt), WDT_CCR_START, true);
}

static int prv_feed(const struct pbl_watchdog *wdt) {
  // Feeding must not restart a watchdog that was stopped on purpose, such as for a debugger
  if (!prv_is_running(wdt)) {
    return 0;
  }

  return prv_start(wdt);
}

static int prv_stop(const struct pbl_watchdog *wdt) {
  int ret;

  pbl_busy_wait_us(1000U);
  ret = prv_command(prv_sf32lb(wdt), WDT_CCR_STOP, false);
  pbl_busy_wait_us(1000U);

  return ret;
}

static int prv_init(const struct pbl_watchdog *wdt) {
  const struct pbl_watchdog_sf32lb *sf32lb = prv_sf32lb(wdt);
  uint64_t rate_mhz;
  uint32_t val;
  int ret;

  ret = pbl_clk_enable(&sf32lb->clk);
  if (ret != 0) {
    return ret;
  }

  ret = pbl_clk_get_rate(&sf32lb->clk, &rate_mhz);
  if (ret != 0) {
    pbl_clk_disable(&sf32lb->clk);
    return ret;
  }

  sf32lb->state->reload = (uint32_t)((rate_mhz * CONFIG_WATCHDOG_TIMEOUT_MS) / 1000000U);
  if (sf32lb->state->reload == 0U) {
    pbl_clk_disable(&sf32lb->clk);
    return -EINVAL;
  }

  ret = prv_stop(wdt);
  if (ret != 0) {
    return ret;
  }

  // Reset only, no interrupt
  val = pbl_readl(sf32lb->base + WDT(CR));
  pbl_writel(val & ~WDT_CR_RESPONSE_MODE, sf32lb->base + WDT(CR));

  pbl_writel(sf32lb->state->reload, sf32lb->base + WDT(CVR0));

#ifdef CONFIG_SOC_SF32LB57
  // Only the IWDT resets the system
  ret = pbl_syscon_update_bits(sf32lb->pmuc, PMUC(WER), PMUC_WER_IWDT, PMUC_WER_IWDT);
  if (ret != 0) {
    (void)prv_start(wdt);
    return ret;
  }
#else
  ret = pbl_syscon_update_bits(sf32lb->pmuc, PMUC(WER), PMUC_WER_WDT1, PMUC_WER_WDT1);
  if (ret != 0) {
    (void)prv_start(wdt);
    return ret;
  }

  ret = pbl_syscon_update_bits(sf32lb->cfg, SF32LB52_HPSYS_CFG_SYSCR_OFFSET,
                               HPSYS_CFG_SYSCR_WDT1_REBOOT, HPSYS_CFG_SYSCR_WDT1_REBOOT);
  if (ret != 0) {
    (void)prv_start(wdt);
    return ret;
  }
#endif

  return prv_start(wdt);
}

const struct pbl_watchdog_ops pbl_watchdog_sf32lb_ops = {
  .init = prv_init,
  .feed = prv_feed,
  .is_running = prv_is_running,
  .start = prv_start,
  .stop = prv_stop,
};

#include PBL_DT_INSTANCES(sifli_sf32lb52_wdt)
#include PBL_DT_INSTANCES(sifli_sf32lb57_iwdt)
