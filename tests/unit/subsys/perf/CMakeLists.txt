# SPDX-FileCopyrightText: 2026 VibbleOS
# SPDX-License-Identifier: Apache-2.0

pbl_unit_test(test_perf
  SOURCES
    subsys/perf/perf.c
  DEFINES
    CONFIG_CPU_IDLE=1
    CONFIG_VIBBLE_PERF=1
    CONFIG_VIBBLE_PERF_LOG_LEVEL=LOG_LEVEL_INFO
)
