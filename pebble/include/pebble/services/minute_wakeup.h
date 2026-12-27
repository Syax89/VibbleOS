/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

/**
 * @defgroup services_minute_wakeup Shared minute wake-up
 * @ingroup services
 * @brief One wall-clock timer for the work that runs every minute.
 *
 * When CONFIG_VIBBLE_MINUTE_WAKEUPS is on, services that need a wake-up at
 * every minute boundary subscribe here instead of starting their own timers.
 * The first subscriber starts one wall-clock timer and the last one to leave
 * stops it. Callbacks run on pbl_sys_workq_high, in subscription order.
 * @{
 */

/** @brief Minute callback. It receives the data passed to subscribe. */
typedef void (*MinuteWakeupCallback)(void *data);

/**
 * @brief Call @p callback at every minute boundary.
 *
 * Subscribing the same callback and data again has no effect.
 *
 * @return true if subscribed (or already was), false if the table is full.
 */
bool minute_wakeup_subscribe(MinuteWakeupCallback callback, void *data);

/**
 * @brief Stop calling @p callback.
 *
 * @return true if it was subscribed.
 */
bool minute_wakeup_unsubscribe(MinuteWakeupCallback callback, void *data);

#if UNITTEST
/** @brief Run one minute callback without waiting for the timer. */
void minute_wakeup_test_fire(void);
#endif

/** @} */
