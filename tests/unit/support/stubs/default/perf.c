/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>
#include <pbl/perf/perf.h>

#ifdef CONFIG_VIBBLE_PERF

PBL_WEAK void pbl_perf_boot_start(void) {
}

PBL_WEAK void pbl_perf_boot_mark(pbl_perf_boot_phase_t phase) {
  (void)phase;
}

PBL_WEAK void pbl_perf_boot_log(void) {
}

PBL_WEAK void pbl_perf_log_cpu(void) {
}

PBL_WEAK void pbl_perf_note_wake(uint32_t exception) {
  (void)exception;
}

PBL_WEAK void pbl_perf_component_add_ms(pbl_perf_component_t component, uint32_t ms) {
  (void)component;
  (void)ms;
}

PBL_WEAK uint64_t pbl_perf_component_total_ms(pbl_perf_component_t component) {
  (void)component;
  return 0U;
}

#endif /* CONFIG_VIBBLE_PERF */
