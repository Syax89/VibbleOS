/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pbl/util/units.h>

/**
 * @defgroup services_activity_kraepelin Kraepelin glue
 * @ingroup services_activity
 * @brief Runs the @ref kraepelin library as the activity algorithm.
 * @{
 */

/** @brief Divisor applied to the raw light sensor reading stored in minute records. */
#define ALG_RAW_LIGHT_SENSOR_DIVIDE_BY 16

/**
 * @brief Sleep sessions ending after this minute of the day (9pm) are primary sleep, not naps.
 */
#define ALG_PRIMARY_EVENING_MINUTE (21 * PBL_MIN_PER_HOUR)
/**
 * @brief Sleep sessions starting before this minute of the day (12pm) are primary sleep, not
 * naps.
 */
#define ALG_PRIMARY_MORNING_MINUTE (12 * PBL_MIN_PER_HOUR)

/**
 * @brief Maximum length of a nap, in minutes.
 *
 * Longer sleep sessions outside the primary range are primary sleep.
 */
#define ALG_MAX_NAP_MINUTES (3 * PBL_MIN_PER_HOUR)

/**
 * @brief Minimum nap cycle length, in minutes, when heart-rate evidence supports it.
 *
 * Counts the opening awake minutes like the normal minimum, so this keeps about 20 minutes of
 * sleep. Used only with @c CONFIG_VIBBLE_NAP_HEART_RATE.
 */
#define ALG_NAP_MIN_CYCLE_LEN_MINUTES (30)

/**
 * @brief Heart rate must be this many beats below resting to count as nap evidence.
 */
#define ALG_NAP_HR_MARGIN_BPM (5)

/**
 * @brief Hours of past minute data processed to compute today's sleep.
 *
 * A sleep session ending after midnight counts as today's, so it may have started more than 24
 * hours ago.
 */
#define ALG_SLEEP_HISTORY_HOURS_FOR_TODAY 36

/** @} */
