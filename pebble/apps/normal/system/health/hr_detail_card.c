/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "hr_detail_card.h"

#include "detail_card.h"
#include "hr_chart.h"

#include <inttypes.h>
#include <stdio.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/size.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/platform.h>
#include <pebble/graphics/draw/gpath.h>
#include <pebble/graphics/fonts/codepoint.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/activity/health_util.h>
#include <pebble/services/clock.h>
#include <pebble/shell/system_theme.h>

typedef enum {
  HrSpo2State_Reading,
  HrSpo2State_NoData,
  HrSpo2State_Off,
} HrSpo2State;

typedef struct HealthHrDetailCard {
  int16_t num_headings;
  HealthDetailHeading headings[MAX_NUM_HEADINGS];

  int16_t num_zones;
  HealthDetailZone zones[MAX_NUM_ZONES];

  HealthHrChart chart;

  HrSpo2State spo2_state;
  char spo2_value[32];
  char spo2_time[32];
  char spo2_line[32];
  char spo2_message[32];
} HealthHrDetailCardData;

#define DEFAULT_MAX_PROGRESS (10 * PBL_SEC_PER_MIN)
#define CHART_HEIGHT         ((PBL_DISPLAY_HEIGHT * 2) / 5)

//! A blood oxygen reading older than this is not shown
#define SPO2_MAX_AGE_SEC     (PBL_SEC_PER_DAY)

// Blood oxygen page, drawn from the approved Salute / Ossigeno v3 layout
#define SPO2_ICON_SIZE 78
#ifdef HEALTH_DETAIL_LARGE
#define SPO2_VALUE_FONT       FONT_KEY_LECO_32_BOLD_NUMBERS
#define SPO2_MESSAGE_FONT     FONT_KEY_GOTHIC_28_BOLD
#define SPO2_LABEL_FONT       FONT_KEY_GOTHIC_18_BOLD
#define SPO2_VALUE_RECT_DY    6
#define SPO2_MESSAGE_RECT_DY  7
#define SPO2_LABEL_RECT_DY    41
#define SPO2_VALUE_RECT_H     32
#define SPO2_LABEL_RECT_H     24
#define SPO2_CONTENT_H        140
#else
#define SPO2_VALUE_FONT       FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM
#define SPO2_MESSAGE_FONT     FONT_KEY_GOTHIC_18_BOLD
#define SPO2_LABEL_FONT       FONT_KEY_GOTHIC_14_BOLD
#define SPO2_VALUE_RECT_DY    4
#define SPO2_MESSAGE_RECT_DY  5
#define SPO2_LABEL_RECT_DY    33
#define SPO2_VALUE_RECT_H     28
#define SPO2_LABEL_RECT_H     18
#define SPO2_CONTENT_H        128
#endif

static GPoint s_spo2_ring_outer[] = {
  {84, 48}, {116, 48}, {139, 71}, {139, 103},
  {116, 126}, {84, 126}, {61, 103}, {61, 71},
};

static GPoint s_spo2_ring_inner[] = {
  {88, 57}, {112, 57}, {130, 75}, {130, 99},
  {112, 117}, {88, 117}, {70, 99}, {70, 75},
};

static GPoint s_spo2_trachea[] = {
  {98, 68}, {102, 68}, {102, 82}, {108, 88}, {105, 91},
  {100, 86}, {95, 91}, {92, 88}, {98, 82},
};

static GPoint s_spo2_lung_left[] = {
  {97, 92}, {97, 99}, {94, 102}, {83, 105}, {80, 102}, {80, 94}, {84, 83},
  {91, 75}, {95, 75}, {95, 82}, {88, 89}, {90, 91}, {95, 86}, {95, 90},
};

static GPoint s_spo2_lung_right[] = {
  {103, 92}, {103, 99}, {106, 102}, {117, 105}, {120, 102}, {120, 94}, {116, 83},
  {109, 75}, {105, 75}, {105, 82}, {112, 89}, {110, 91}, {105, 86}, {105, 90},
};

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

//! Last blood oxygen reading and when it was taken, or why there is none
static void prv_set_spo2(HealthHrDetailCardData *card_data, const HealthData *health_data) {
  const bool enabled = activity_prefs_spo2_is_enabled();
  const time_t last_updated = health_data->spo2_last_updated;
  if (enabled && (health_data->spo2_percent > 0) && (last_updated > 0) &&
      (pbl_realtime() - last_updated < SPO2_MAX_AGE_SEC)) {
    card_data->spo2_state = HrSpo2State_Reading;
    snprintf(card_data->spo2_value, sizeof(card_data->spo2_value), "%" PRId32 "%%",
             health_data->spo2_percent);
    clock_copy_time_string_timestamp(card_data->spo2_time, sizeof(card_data->spo2_time),
                                     last_updated);
    snprintf(card_data->spo2_line, sizeof(card_data->spo2_line),
             pbl_i18n_get("SpO2 · %s", card_data), card_data->spo2_time);
    return;
  }

  if (enabled) {
    card_data->spo2_state = HrSpo2State_NoData;
    strncpy(card_data->spo2_line, pbl_i18n_get("SpO2 · No data", card_data),
            sizeof(card_data->spo2_line) - 1);
  } else {
    card_data->spo2_state = HrSpo2State_Off;
    strncpy(card_data->spo2_message, pbl_i18n_get("SpO2 off", card_data),
            sizeof(card_data->spo2_message) - 1);
    /// Where blood oxygen is turned on, in small text below "SpO2 off"
    strncpy(card_data->spo2_line, pbl_i18n_get("Settings > Health", card_data),
            sizeof(card_data->spo2_line) - 1);
  }
}

static void prv_fill_spo2_polygon(GContext *ctx, const GPoint *points, size_t num_points,
                                  GPoint offset) {
  GPath path;
  GPathInfo info = {
    .num_points = num_points,
    .points = (GPoint *)points,
  };
  gpath_init(&path, &info);
  gpath_move_to(&path, offset);
  gpath_draw_filled(ctx, &path);
}

//! Turquoise octagon with lungs, the last reading or why there is none
static void prv_draw_spo2_page(GContext *ctx, const GRect *page, GColor bg_color, void *context) {
  HealthHrDetailCardData *card_data = context;
  const int16_t y = (page->size.h - SPO2_CONTENT_H) / 2;
  const GRect column = health_detail_card_page_column(page, y, SPO2_CONTENT_H);
  const int16_t icon_top = column.origin.y;
  const int16_t center_x = column.origin.x + (column.size.w / 2);
  const GPoint icon_offset = GPoint(center_x - 100, icon_top - 48);

  const GColor legible = gcolor_legible_over(bg_color);
  const GColor ring_color = PBL_IF_COLOR_ELSE(GColorTiffanyBlue, legible);
  const GColor text_color = PBL_IF_COLOR_ELSE(
      gcolor_equal(legible, GColorBlack) ? GColorMidnightGreen : legible, legible);

  graphics_context_set_fill_color(ctx, ring_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_outer, PBL_ARRAY_SIZE(s_spo2_ring_outer), icon_offset);

  // Cut out the octagon and draw the lungs in the page colour and text colour
  graphics_context_set_fill_color(ctx, bg_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_inner, PBL_ARRAY_SIZE(s_spo2_ring_inner), icon_offset);

  graphics_context_set_fill_color(ctx, legible);
  prv_fill_spo2_polygon(ctx, s_spo2_trachea, PBL_ARRAY_SIZE(s_spo2_trachea), icon_offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_left, PBL_ARRAY_SIZE(s_spo2_lung_left), icon_offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_right, PBL_ARRAY_SIZE(s_spo2_lung_right), icon_offset);

  const int16_t icon_bottom = icon_top + SPO2_ICON_SIZE;
  const GRect value_rect =
      GRect(column.origin.x, icon_bottom + SPO2_VALUE_RECT_DY, column.size.w, SPO2_VALUE_RECT_H);
  const GRect message_rect = GRect(column.origin.x, icon_bottom + SPO2_MESSAGE_RECT_DY,
                                   column.size.w, SPO2_VALUE_RECT_H);
  const GRect label_rect =
      GRect(column.origin.x, icon_bottom + SPO2_LABEL_RECT_DY, column.size.w, SPO2_LABEL_RECT_H);

  graphics_context_set_text_color(ctx, text_color);
  if (card_data->spo2_state == HrSpo2State_Reading) {
    graphics_draw_text(ctx, card_data->spo2_value, fonts_get_system_font(SPO2_VALUE_FONT),
                       value_rect, GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
  } else {
    const char *value = card_data->spo2_state == HrSpo2State_NoData ? EM_DASH
                                                                     : card_data->spo2_message;
    graphics_draw_text(ctx, value, fonts_get_system_font(SPO2_MESSAGE_FONT), message_rect,
                       GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
  }
  // The small line: the reading's time, what is missing, or where to turn it on
  graphics_draw_text(ctx, card_data->spo2_line, fonts_get_system_font(SPO2_LABEL_FONT),
                     label_rect, GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
}

Window *health_hr_detail_card_create(HealthData *health_data, const HealthHrChartData *today) {
  HealthHrDetailCardData *card_data = app_zalloc_check(sizeof(HealthHrDetailCardData));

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

  prv_set_spo2(card_data, health_data);

  const HealthDetailCardConfig config = {
    .num_headings = card_data->num_headings,
    .headings = card_data->headings,
    .weekly_max = max_progress,
    .bg_follows_theme = true,
    .num_zones = card_data->num_zones,
    .zones = card_data->zones,
    .chart = &chart,
    .last_page_draw = prv_draw_spo2_page,
    .data = card_data,
  };

  return (Window *)health_detail_card_create(&config);
}

void health_hr_detail_card_destroy(Window *window) {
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
