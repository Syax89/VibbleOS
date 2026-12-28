/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <time.h>

#include <pebble/services/activity/activity.h>

//! Record a valid SpO2 reading in today's watch-only history.
//! Readings from the same measurement window update the window's single entry instead of filling
//! the archive with duplicates; a new window always adds an entry, even if it follows closely.
//! @param percent Saturation, in percent (1-100)
//! @param utc_sec Time of the reading, UTC
//! @param window_start_utc Time the measurement window opened, UTC
//! @return true if stored
bool activity_spo2_history_record(uint8_t percent, time_t utc_sec, time_t window_start_utc);

//! Read today's SpO2 readings. A stored day other than the local day of @p now_utc
//! is ignored, leaving an empty history.
//! @param[out] history Filled with today's readings
//! @param now_utc Current time, UTC
//! @return true if the history could be read (empty if there are no readings today)
bool activity_spo2_history_get(ActivitySpO2History *history, time_t now_utc);

//! Read the most recent stored reading, whatever day it was taken. Today's history
//! restarts at local midnight; this still returns the last reading of the day before.
//! @param[out] last The most recent reading
//! @return true if a reading is stored
bool activity_spo2_history_get_last(ActivitySpO2Reading *last);
