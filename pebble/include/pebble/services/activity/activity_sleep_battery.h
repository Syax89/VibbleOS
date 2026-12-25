/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

//! Battery readings taken at the start and end of a completed sleep night.
typedef struct ActivitySleepBattery {
  bool has_start;
  uint8_t start_percent;
  bool has_end;
  uint8_t end_percent;
} ActivitySleepBattery;

//! Note that a regular sleep night started at @p start_utc, saving the battery level now.
//! A continuation of the same night keeps the first start and start level.
void activity_sleep_battery_start(time_t start_utc);

//! Note the end of the current regular sleep night at @p end_utc, saving the battery level now.
void activity_sleep_battery_end(time_t end_utc);

//! The charger was plugged in: the final level of the night in progress cannot be trusted.
void activity_sleep_battery_charger_plugged(void);

//! Read the battery readings of the completed night matching @p day and the session bounds.
//! @return true if a matching stored night exists
bool activity_sleep_battery_get(uint32_t day, time_t night_start_utc, time_t night_end_utc,
                                ActivitySleepBattery *out);
