/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

//! Battery percentage at or below which "At Low Battery" turns the saver on, when not charging.
#define WATCHFACE_SAVER_LOW_BATTERY_PERCENT (20)

//! Starts tracking the Watchface Saver state from the user's preferences and the battery.
//! Call after the shell prefs and battery state are initialized.
void watchface_saver_updater_init(void);

//! Re-evaluates the saver state after either Watchface Saver preference changed. Publishes on
//! watchface_saver_chan when the effective state flips.
void watchface_saver_updater_prefs_changed(void);
