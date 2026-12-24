/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <pbl/util/units.h>

#include <pebble/applib/graphics/gtypes.h>
#include <pebble/graphics/fonts/fonts.h>
#include <pebble/graphics/text/text.h>

//! Hour labels along the x axis, spaced evenly from midnight
#define HEALTH_SPO2_CHART_NUM_HOUR_LABELS 4

//! A blood oxygen reading plotted on the local day: minute since midnight and percent
typedef struct {
  uint16_t minute;
  uint8_t percent;
} HealthSpo2ChartReading;

typedef struct {
  const HealthSpo2ChartReading *readings;
  uint16_t num_readings;
} HealthSpo2ChartData;

//! A day's readings grouped by hour for drawing
typedef struct {
  //! Lowest and highest percent in each local hour, 0 when the hour has no reading
  uint8_t hour_min[PBL_HOUR_PER_DAY];
  uint8_t hour_max[PBL_HOUR_PER_DAY];
  uint8_t min_percent;
  uint8_t max_percent;
  //! Y axis bounds, rounded to whole percentage steps
  uint8_t lo_axis;
  uint8_t hi_axis;
  //! Local hour and percent of the latest reading, -1 hour when there are none
  int16_t latest_hour;
  uint8_t latest_percent;
  //! Formatted with AM/PM until the first draw finds they don't fit
  char hour_labels[HEALTH_SPO2_CHART_NUM_HOUR_LABELS][16];
  bool labels_checked;
} HealthSpo2Chart;

//! Groups the day's readings by hour. The data isn't needed after this returns.
void health_spo2_chart_init(HealthSpo2Chart *chart, const HealthSpo2ChartData *data);

//! Draws today's readings chart, one range bar per hour, in the given bounds
void health_spo2_chart_draw(GContext *ctx, const GRect *bounds, HealthSpo2Chart *chart);
