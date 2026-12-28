/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include <pebble/services/activity/activity.h>
#include <pebble/services/hrm/hrm_manager.h>

#define HR_MEASURE_TIMEOUT_MS       45000
#define HR_MEASURE_CANCEL_NOTICE_MS 2000
//! The activity service ends a blood oxygen measurement on its own; this is only the backstop,
//! past the two-minute wearer limit.
#define SPO2_MEASURE_TIMEOUT_MS 125000
//! The filling bar spans the same time as the backstop, so it never sits full before the end.
#define SPO2_MEASURE_DURATION_MS SPO2_MEASURE_TIMEOUT_MS

typedef enum HrMeasureBlock {
  HrMeasureBlock_None,
  HrMeasureBlock_Charger,
  HrMeasureBlock_HrOff,
} HrMeasureBlock;

//! Why a manual measurement cannot start, if anything. The charger wins over HR being off.
static inline HrMeasureBlock hr_measure_check_start(bool charger_plugged, bool hr_enabled) {
  if (charger_plugged) {
    return HrMeasureBlock_Charger;
  }
  if (!hr_enabled) {
    return HrMeasureBlock_HrOff;
  }
  return HrMeasureBlock_None;
}

//! Same good-reading rule as the sleep heart-rate check: 40-200 BPM and confidence at least 80.
static inline bool hr_measure_reading_is_good(int32_t bpm, int32_t confidence) {
  return (bpm >= ACTIVITY_DEFAULT_MIN_HR) && (bpm <= ACTIVITY_DEFAULT_MAX_HR) &&
         (confidence >= HRM_CONFIDENCE_HIGH);
}

//! A heart-rate sample counts for the current measurement only if it was taken after its start;
//! an older cached value from a previous reading must not complete it at once.
static inline bool hr_measure_sample_is_fresh(time_t sample_utc, time_t measure_started_utc) {
  return (sample_utc != 0) && (sample_utc > measure_started_utc);
}

//! An accepted SpO2 reading below the confidence used for a good reading is shown as uncertain.
static inline bool hr_measure_spo2_reading_is_uncertain(uint8_t percent, uint8_t confidence) {
  return (percent > 0) && (confidence < HRM_CONFIDENCE_HIGH);
}

//! How far the on-demand oxygen measurement has got, from 0 to 1000 (full at the timeout).
static inline int16_t hr_measure_spo2_progress_permille(uint32_t elapsed_ms) {
  if (elapsed_ms >= SPO2_MEASURE_DURATION_MS) {
    return 1000;
  }
  return (int16_t)(((uint64_t)elapsed_ms * 1000U) / SPO2_MEASURE_DURATION_MS);
}
