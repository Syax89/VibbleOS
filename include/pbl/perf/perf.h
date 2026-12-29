/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdint.h>

/**
 * @defgroup perf Perf
 * @ingroup subsys
 * @brief Opt-in measurements: boot phases, CPU time and wake-ups.
 *
 * Built with @c CONFIG_VIBBLE_PERF, off by default. Without it every call
 * here compiles to nothing. Values are written to the log as @c VPERF lines
 * and read by tools/perf_report.py.
 * @{
 */

/** @brief Milestones of a boot, in order. */
typedef enum pbl_perf_boot_phase {
  PBL_PERF_BOOT_MAIN = 0,
  PBL_PERF_BOOT_DEVICES,
  PBL_PERF_BOOT_TIME,
  PBL_PERF_BOOT_SPLASH,
  PBL_PERF_BOOT_CLOCK,
  PBL_PERF_BOOT_LOG,
  PBL_PERF_BOOT_DEBUG,
  PBL_PERF_BOOT_EARLY,
  PBL_PERF_BOOT_RESOURCES,
  PBL_PERF_BOOT_DISPLAY,
  PBL_PERF_BOOT_BLUETOOTH,
  PBL_PERF_BOOT_SERVICES,
  PBL_PERF_BOOT_READY,
  PBL_PERF_BOOT_LAUNCHER,
  PBL_PERF_BOOT_FIRST_APP,
  PBL_PERF_BOOT_FIRST_FRAME,
  PBL_PERF_BOOT_PHASE_COUNT,
} pbl_perf_boot_phase_t;

/** @brief Wake-up source buckets: exception number, 0 for unknown, 16 + IRQ for peripherals. */
#define PBL_PERF_WAKE_SLOTS 128U

/** @brief Components with their own opt-in on-time counter. */
typedef enum pbl_perf_component {
  PBL_PERF_COMPONENT_TOUCH = 0,
  PBL_PERF_COMPONENT_COUNT,
} pbl_perf_component_t;

#ifdef CONFIG_VIBBLE_PERF

/** @brief Start timing a boot on the main thread. */
void pbl_perf_boot_start(void);

/** @brief Record a boot milestone; repeated marks of one phase keep the first. */
void pbl_perf_boot_mark(pbl_perf_boot_phase_t phase);

/** @brief Log every recorded boot milestone once, relative to the start. */
void pbl_perf_boot_log(void);

/** @brief Log CPU running time, idle residency, wake-ups and clock rate. */
void pbl_perf_log_cpu(void);

/** @brief Count an idle wake-up caused by ARM exception @p exception (0 if none pending). */
void pbl_perf_note_wake(uint32_t exception);

/** @brief Add active milliseconds to a component counter. */
void pbl_perf_component_add_ms(pbl_perf_component_t component, uint32_t ms);

/** @brief Total active milliseconds of a component since boot. */
uint64_t pbl_perf_component_total_ms(pbl_perf_component_t component);

#else

#define pbl_perf_boot_start()                         ((void)0)
#define pbl_perf_boot_mark(phase)                     ((void)0)
#define pbl_perf_boot_log()                           ((void)0)
#define pbl_perf_log_cpu()                            ((void)0)
#define pbl_perf_note_wake(exception)                 ((void)0)
#define pbl_perf_component_add_ms(component, ms)      ((void)0)
#define pbl_perf_component_total_ms(component)        (0U)

#endif /* CONFIG_VIBBLE_PERF */

/** @} */
