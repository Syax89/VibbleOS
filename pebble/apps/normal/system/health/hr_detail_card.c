/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "hr_detail_card.h"

#include "detail_card.h"
#include "hr_chart.h"
#include "hr_measure.h"

#include <stdio.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/platform.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/activity/health_util.h>
#include <pebble/shell/system_theme.h>
#include <resource/resource_ids.auto.h>

typedef struct HealthHrDetailCard {
  int16_t num_headings;
  HealthDetailHeading headings[MAX_NUM_HEADINGS];

  int16_t num_zones;
  HealthDetailZone zones[MAX_NUM_ZONES];

  HealthHrChart chart;

  HealthDetailCard *detail_card;
  const char *action_label;
  const char *action_ready_label;
  const char *action_cancelled_label;
} HealthHrDetailCardData;

#define DEFAULT_MAX_PROGRESS (10 * PBL_SEC_PER_MIN)
#define CHART_HEIGHT         ((PBL_DISPLAY_HEIGHT * 2) / 5)

static void prv_draw_chart(GContext *ctx, const GRect *bounds, void *context) {
  HealthHrDetailCardData *card_data = context;
  health_hr_chart_draw(ctx, bounds, &card_data->chart);
}

//! Says why there is no figure, in place of one
static void prv_set_missing_value(HealthDetailHeading *heading, const size_t buffer_size,
                                  void *i18n_owner) {
  const char *message = activity_prefs_heart_rate_is_enabled()
                            ? pbl_i18n_get("No data available", i18n_owner)
                            : pbl_i18n_get("Tracking off", i18n_owner);
  strncpy(heading->primary_value, message, buffer_size - 1);
  heading->primary_value_is_message = true;
}

static void prv_set_range_value(HealthDetailHeading *heading, const size_t buffer_size,
                                const HealthHrChart *chart, void *i18n_owner) {
  if (chart->latest_minute < 0) {
    prv_set_missing_value(heading, buffer_size, i18n_owner);
    return;
  }
  /// Range of heart rate readings, e.g. "52–104 BPM"
  snprintf(heading->primary_value, buffer_size, pbl_i18n_get("%d–%d BPM", i18n_owner),
           chart->min_bpm, chart->max_bpm);
}

//! Zones are counted in minutes, so no time at all reads "0M" rather than the formatter's "0H"
static void prv_format_zone_time(char *buffer, const size_t buffer_size, const int32_t seconds,
                                 void *i18n_owner) {
  if (seconds == 0) {
    snprintf(buffer, buffer_size, pbl_i18n_get("%dM", i18n_owner), 0);
    return;
  }
  health_util_format_hours_and_minutes(buffer, buffer_size, seconds, i18n_owner);
}

static void prv_set_zone(HealthDetailZone *zone, int32_t minutes, bool measured,
                         int32_t *max_progress, const size_t buffer_size, const char *zone_label,
                         void *i18n_owner) {
  *zone = (HealthDetailZone){
    .label = app_zalloc_check(buffer_size),
    .value = app_zalloc_check(buffer_size),
    .progress = minutes * PBL_SEC_PER_MIN,
    .fill_color = PBL_IF_COLOR_ELSE(GColorSunsetOrange, GColorDarkGray),
  };

  strncpy(zone->label, pbl_i18n_get(zone_label, i18n_owner), buffer_size - 1);
  if (measured) {
    prv_format_zone_time(zone->value, buffer_size, zone->progress, i18n_owner);
  }

  if (zone->progress > *max_progress) {
    *max_progress = zone->progress;
  }
}

static const char *prv_action_get_label(void *context) {
  HealthHrDetailCardData *card_data = context;
  return card_data->action_label;
}

static void prv_measure_notice_changed(void *context, bool cancelled_notice) {
  HealthHrDetailCardData *card_data = context;
  card_data->action_label =
      cancelled_notice ? card_data->action_cancelled_label : card_data->action_ready_label;
  if (card_data->detail_card) {
    health_detail_card_mark_dirty(card_data->detail_card);
  }
}

static void prv_action_activate(void *context) {
  HealthHrDetailCardData *card_data = context;
  hr_measure_start(prv_measure_notice_changed, card_data);
}

Window *health_hr_detail_card_create(HealthData *health_data, const HealthHrChartData *today) {
  HealthHrDetailCardData *card_data = app_zalloc_check(sizeof(HealthHrDetailCardData));
  card_data->action_ready_label = pbl_i18n_get(pbl_i18n_noop("Measure HR now"), card_data);
  card_data->action_cancelled_label =
      pbl_i18n_get(pbl_i18n_noop("Measurement cancelled"), card_data);
  card_data->action_label = card_data->action_ready_label;

  const int32_t zone1_minutes = health_data_hr_get_zone1_minutes(health_data);
  const int32_t zone2_minutes = health_data_hr_get_zone2_minutes(health_data);
  const int32_t zone3_minutes = health_data_hr_get_zone3_minutes(health_data);
  const int32_t zone_time_minutes = zone1_minutes + zone2_minutes + zone3_minutes;

  int32_t max_progress = DEFAULT_MAX_PROGRESS;

  const size_t buffer_size = 32;

  health_hr_chart_init(&card_data->chart, today);

  // With time in a zone or a reading today, a zone without time is a real zero
  const bool measured = (zone_time_minutes > 0) || (card_data->chart.latest_minute >= 0);

  prv_set_zone(&card_data->zones[card_data->num_zones++], zone1_minutes, measured, &max_progress,
               buffer_size, pbl_i18n_noop("Fat Burn"), card_data);

  prv_set_zone(&card_data->zones[card_data->num_zones++], zone2_minutes, measured, &max_progress,
               buffer_size, pbl_i18n_noop("Endurance"), card_data);

  prv_set_zone(&card_data->zones[card_data->num_zones++], zone3_minutes, measured, &max_progress,
               buffer_size, pbl_i18n_noop("Performance"), card_data);

  HealthDetailHeading *range_heading = &card_data->headings[card_data->num_headings++];
  *range_heading = (HealthDetailHeading){
    /// Heading above a chart of today's heart rate and its lowest to highest reading
    .primary_label = (char *)pbl_i18n_get("TODAY'S RANGE", card_data),
    .primary_value = app_zalloc_check(buffer_size),
    // One block with the chart's box
    .fill_color = HEALTH_HR_CHART_BG_COLOR,
    .outline_color = GColorClear,
  };
  prv_set_range_value(range_heading, buffer_size, &card_data->chart, card_data);

  HealthDetailHeading *heading = &card_data->headings[card_data->num_headings++];

  *heading = (HealthDetailHeading){
    /// Heading above the time spent in each heart rate zone today
    .primary_label = (char *)pbl_i18n_get("TIME IN ZONES", card_data),
    .primary_value = app_zalloc_check(buffer_size),
    .fill_color = PBL_IF_COLOR_ELSE(GColorDarkCandyAppleRed, GColorWhite),
    .outline_color = PBL_IF_COLOR_ELSE(GColorClear, GColorBlack),
  };

  if (measured) {
    prv_format_zone_time(heading->primary_value, buffer_size, zone_time_minutes * PBL_SEC_PER_MIN,
                         card_data);
  } else {
    prv_set_missing_value(heading, buffer_size, card_data);
  }

  const HealthDetailChart chart = {
    .height = CHART_HEIGHT,
    .bg_color = HEALTH_HR_CHART_BG_COLOR,
    .draw = prv_draw_chart,
    .context = card_data,
  };

  const HealthDetailCardConfig config = {
    .num_headings = card_data->num_headings,
    .headings = card_data->headings,
    .weekly_max = max_progress,
    .bg_follows_theme = true,
    .num_zones = card_data->num_zones,
    .zones = card_data->zones,
    .chart = &chart,
    .action =
        &(HealthDetailAction){
          .icon = RESOURCE_ID_HEART_TINY,
          .get_label = prv_action_get_label,
          .activate = prv_action_activate,
          .context = card_data,
        },
    .data = card_data,
  };

  HealthDetailCard *detail_card = health_detail_card_create(&config);
  card_data->detail_card = detail_card;
  return (Window *)detail_card;
}

void health_hr_detail_card_destroy(Window *window) {
  hr_measure_detach();
  HealthDetailCard *card = (HealthDetailCard *)window;
  HealthHrDetailCardData *card_data = card->data;
  for (int i = 0; i < card_data->num_headings; i++) {
    app_free(card_data->headings[i].primary_value);
  }
  health_detail_card_free_zones(card_data->zones, card_data->num_zones);
  health_hr_chart_deinit(&card_data->chart);
  pbl_i18n_free_all(card_data);
  app_free(card_data);
  health_detail_card_destroy(card);
}
