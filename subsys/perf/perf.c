/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <pbl/kernel/idle.h>
#include <pbl/kernel/time.h>
#include <pbl/logging/logging.h>
#include <pbl/perf/perf.h>

PBL_LOG_MODULE_DEFINE(vibble_perf, CONFIG_VIBBLE_PERF_LOG_LEVEL);

static const char *const s_boot_phase_names[PBL_PERF_BOOT_PHASE_COUNT] = {
  [PBL_PERF_BOOT_MAIN] = "main",
  [PBL_PERF_BOOT_DEVICES] = "devices",
  [PBL_PERF_BOOT_TIME] = "time",
  [PBL_PERF_BOOT_SPLASH] = "splash",
  [PBL_PERF_BOOT_CLOCK] = "clock",
  [PBL_PERF_BOOT_LOG] = "log",
  [PBL_PERF_BOOT_DEBUG] = "debug",
  [PBL_PERF_BOOT_EARLY] = "early",
  [PBL_PERF_BOOT_RESOURCES] = "resources",
  [PBL_PERF_BOOT_DISPLAY] = "display",
  [PBL_PERF_BOOT_BLUETOOTH] = "bluetooth",
  [PBL_PERF_BOOT_SERVICES] = "services",
  [PBL_PERF_BOOT_READY] = "ready",
  [PBL_PERF_BOOT_LAUNCHER] = "launcher",
  [PBL_PERF_BOOT_FIRST_APP] = "first_app",
  [PBL_PERF_BOOT_FIRST_FRAME] = "first_frame",
};

static uint64_t s_boot_start_us;
static uint32_t s_boot_phase_us[PBL_PERF_BOOT_PHASE_COUNT];
static bool s_boot_phase_set[PBL_PERF_BOOT_PHASE_COUNT];
static bool s_boot_started;
static bool s_boot_logged;
static uint64_t s_component_ms[PBL_PERF_COMPONENT_COUNT];
// Top wake-up sources written per snapshot: enough to see the main few, not flood the log.
#define PBL_PERF_WAKE_LOG_TOP 8U
static uint32_t s_wake_counts[PBL_PERF_WAKE_SLOTS];

static void prv_log_wake_sources(void);

void pbl_perf_boot_start(void) {
  s_boot_start_us = pbl_uptime_us();
  s_boot_started = true;
  s_boot_phase_set[PBL_PERF_BOOT_MAIN] = true;
  s_boot_phase_us[PBL_PERF_BOOT_MAIN] = 0;
}

void pbl_perf_boot_mark(pbl_perf_boot_phase_t phase) {
  if (!s_boot_started || phase >= PBL_PERF_BOOT_PHASE_COUNT || s_boot_phase_set[phase]) {
    return;
  }

  uint64_t elapsed_us = pbl_uptime_us() - s_boot_start_us;
  s_boot_phase_us[phase] = (elapsed_us > UINT32_MAX) ? UINT32_MAX : (uint32_t)elapsed_us;
  s_boot_phase_set[phase] = true;
}

void pbl_perf_boot_log(void) {
  if (!s_boot_started || s_boot_logged) {
    return;
  }
  s_boot_logged = true;

  for (size_t i = 0; i < PBL_PERF_BOOT_PHASE_COUNT; i++) {
    if (s_boot_phase_set[i]) {
      PBL_LOG_INFO("VPERF boot %s %" PRIu32, s_boot_phase_names[i], s_boot_phase_us[i]);
    }
  }
}

void pbl_perf_log_cpu(void) {
  const uint64_t uptime_us = pbl_uptime_us();
#ifdef CONFIG_CPU_IDLE
  uint64_t idle_us = 0U;
  const size_t states = (pbl_soc_num_idle_states < PBL_IDLE_STATES_MAX) ? pbl_soc_num_idle_states
                                                                        : PBL_IDLE_STATES_MAX;

  for (size_t i = 0; i < states; i++) {
    idle_us += pbl_idle_residency_us((pbl_idle_state_id_t)i);
  }
  const uint64_t run_us = (uptime_us > idle_us) ? uptime_us - idle_us : 0U;
#else
  const uint64_t run_us = uptime_us;
#endif

  // One day of wake-ups fits in 32 bits; the log takes no 64 bit values.
  PBL_LOG_INFO("VPERF stat %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32,
               (uint32_t)(uptime_us / 1000U), (uint32_t)(run_us / 1000U),
               (uint32_t)pbl_idle_entry_count(), pbl_cycles_per_sec());
#ifdef CONFIG_CPU_IDLE
  for (size_t i = 0; i < states; i++) {
    PBL_LOG_INFO("VPERF idle %" PRIu32 " %" PRIu32, (uint32_t)i,
                 (uint32_t)(pbl_idle_residency_us((pbl_idle_state_id_t)i) / 1000U));
  }
#endif
  prv_log_wake_sources();
}

void pbl_perf_note_wake(uint32_t exception) {
  const uint32_t slot = (exception < PBL_PERF_WAKE_SLOTS) ? exception : 0U;
  s_wake_counts[slot]++;
}

#if UNITTEST
void pbl_perf_test_reset_wakes(void) {
  for (size_t i = 0U; i < PBL_PERF_WAKE_SLOTS; i++) {
    s_wake_counts[i] = 0U;
  }
}
#endif

static void prv_log_wake_sources(void) {
  uint32_t prev_count = UINT32_MAX;
  uint32_t prev_index = 0U;
  bool first = true;

  for (uint32_t n = 0U; n < PBL_PERF_WAKE_LOG_TOP; n++) {
    uint32_t best_index = PBL_PERF_WAKE_SLOTS;
    uint32_t best_count = 0U;
    for (uint32_t i = 0U; i < PBL_PERF_WAKE_SLOTS; i++) {
      const uint32_t count = s_wake_counts[i];
      if (count == 0U) {
        continue;
      }
      if (!first && (count > prev_count || (count == prev_count && i <= prev_index))) {
        continue;
      }
      if (count > best_count || (count == best_count && best_index != PBL_PERF_WAKE_SLOTS &&
                                 i < best_index)) {
        best_count = count;
        best_index = i;
      }
    }
    if (best_index == PBL_PERF_WAKE_SLOTS) {
      break;
    }
    PBL_LOG_INFO("VPERF wake %" PRIu32 " %" PRIu32, best_index, best_count);
    prev_count = best_count;
    prev_index = best_index;
    first = false;
  }
}

void pbl_perf_component_add_ms(pbl_perf_component_t component, uint32_t ms) {
  if (component < PBL_PERF_COMPONENT_COUNT) {
    s_component_ms[component] += ms;
  }
}

uint64_t pbl_perf_component_total_ms(pbl_perf_component_t component) {
  return (component < PBL_PERF_COMPONENT_COUNT) ? s_component_ms[component] : 0U;
}
