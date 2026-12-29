/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <pbl/kernel/idle.h>
#include <pbl/logging/logging.h>
#include <pbl/perf/perf.h>
#include <pbl/util/size.h>

#include <pbl_test.h>

const size_t pbl_soc_num_idle_states = 3;

static uint64_t s_now_us;
static uint64_t s_residency_us[PBL_IDLE_STATES_MAX];
static uint64_t s_idle_entries;
static uint32_t s_cycles_per_sec;
extern void pbl_perf_test_reset_wakes(void);
static char s_lines[16][128];
static int s_num_lines;

uint64_t pbl_uptime_us(void) {
  return s_now_us;
}

uint32_t pbl_cycles_per_sec(void) {
  return s_cycles_per_sec;
}

uint64_t pbl_idle_entry_count(void) {
  return s_idle_entries;
}

uint64_t pbl_idle_residency_us(pbl_idle_state_id_t state) {
  return (state < PBL_IDLE_STATES_MAX) ? s_residency_us[state] : 0U;
}

void pbl_log(uint8_t log_level, const char *src_filename, int src_line_number, const char *fmt,
             ...) {
  pbl_test_assert_eq(log_level, LOG_LEVEL_INFO);
  pbl_test_assert(s_num_lines < (int)PBL_ARRAY_SIZE(s_lines));
  va_list args;
  va_start(args, fmt);
  vsnprintf(s_lines[s_num_lines++], sizeof(s_lines[0]), fmt, args);
  va_end(args);
}

PBL_TEST_SETUP(perf) {
  s_now_us = 0;
  for (size_t i = 0; i < PBL_IDLE_STATES_MAX; i++) {
    s_residency_us[i] = 0;
  }
  s_idle_entries = 0;
  s_cycles_per_sec = 240000000U;
  s_num_lines = 0;
  pbl_perf_test_reset_wakes();
}

PBL_TEST(perf, boot_marks_are_relative_and_kept_once) {
  pbl_perf_boot_start();
  s_now_us = 1200;
  pbl_perf_boot_mark(PBL_PERF_BOOT_DEVICES);
  s_now_us = 2000;
  pbl_perf_boot_mark(PBL_PERF_BOOT_DEVICES);
  s_now_us = 5000;
  pbl_perf_boot_mark(PBL_PERF_BOOT_FIRST_FRAME);

  pbl_perf_boot_log();
  pbl_perf_boot_log();

  pbl_test_assert_eq(s_num_lines, 3);
  pbl_test_assert_str_eq(s_lines[0], "VPERF boot main 0");
  pbl_test_assert_str_eq(s_lines[1], "VPERF boot devices 1200");
  pbl_test_assert_str_eq(s_lines[2], "VPERF boot first_frame 5000");
}

PBL_TEST(perf, boot_log_ignores_calls_before_start) {
  pbl_perf_boot_mark(PBL_PERF_BOOT_DEVICES);
  pbl_perf_boot_log();
  pbl_test_assert_eq(s_num_lines, 0);
}

PBL_TEST(perf, component_totals_add_up) {
  pbl_perf_component_add_ms(PBL_PERF_COMPONENT_TOUCH, 12);
  pbl_perf_component_add_ms(PBL_PERF_COMPONENT_TOUCH, 30);
  pbl_perf_component_add_ms(PBL_PERF_COMPONENT_COUNT, 99);

  pbl_test_assert_eq(pbl_perf_component_total_ms(PBL_PERF_COMPONENT_TOUCH), 42);
  pbl_test_assert_eq(pbl_perf_component_total_ms(PBL_PERF_COMPONENT_COUNT), 0);
}

PBL_TEST(perf, cpu_log_reports_running_idle_and_wakeups) {
  s_now_us = 60000000U;
  s_residency_us[0] = 55000000U;
  s_residency_us[1] = 1000000U;
  s_residency_us[2] = 500000U;
  s_residency_us[3] = 999000U; // past the three states of this test
  s_idle_entries = 12345;

  pbl_perf_log_cpu();

  pbl_test_assert_eq(s_num_lines, 4);
  pbl_test_assert_str_eq(s_lines[0], "VPERF stat 60000 3500 12345 240000000");
  pbl_test_assert_str_eq(s_lines[1], "VPERF idle 0 55000");
  pbl_test_assert_str_eq(s_lines[2], "VPERF idle 1 1000");
  pbl_test_assert_str_eq(s_lines[3], "VPERF idle 2 500");
}

PBL_TEST(perf, wake_sources_are_counted_and_logged_highest_first) {
  s_now_us = 60000000U;
  s_idle_entries = 12345;

  pbl_perf_note_wake(15);
  pbl_perf_note_wake(15);
  pbl_perf_note_wake(15);
  pbl_perf_note_wake(80);
  pbl_perf_note_wake(80);
  pbl_perf_note_wake(999); // past the table: counted as unknown (0)

  pbl_perf_log_cpu();

  pbl_test_assert_eq(s_num_lines, 7);
  pbl_test_assert_str_eq(s_lines[0], "VPERF stat 60000 60000 12345 240000000");
  pbl_test_assert_str_eq(s_lines[4], "VPERF wake 15 3");
  pbl_test_assert_str_eq(s_lines[5], "VPERF wake 80 2");
  pbl_test_assert_str_eq(s_lines[6], "VPERF wake 0 1");
}

PBL_TEST(perf, wake_sources_log_at_most_eight) {
  s_now_us = 60000000U;
  s_idle_entries = 100;

  for (uint32_t i = 0U; i < 12U; i++) {
    pbl_perf_note_wake(20U + i);
  }
  pbl_perf_log_cpu();

  // stat + three idle states + eight wake sources
  pbl_test_assert_eq(s_num_lines, 12);
  pbl_test_assert_str_eq(s_lines[4], "VPERF wake 20 1");
  pbl_test_assert_str_eq(s_lines[11], "VPERF wake 27 1");
}
