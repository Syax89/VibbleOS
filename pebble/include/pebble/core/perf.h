/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

/**
 * @defgroup core_perf Vibble performance snapshot
 * @ingroup core
 * @brief Log a snapshot of CPU, wake-ups and component on-time.
 *
 * Enabled with @c CONFIG_VIBBLE_PERF; without it the call compiles to nothing.
 * @{
 */

#ifdef CONFIG_VIBBLE_PERF

/** @brief Log CPU time, idle states, wake-ups and component on-time as VPERF lines. */
void vibble_perf_snapshot(void);

#else

#define vibble_perf_snapshot() ((void)0)

#endif /* CONFIG_VIBBLE_PERF */

/** @} */
