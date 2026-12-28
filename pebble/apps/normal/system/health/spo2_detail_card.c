/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "spo2_detail_card.h"

#include <pebble/apps/system/health/spo2_enable_notice.h>

#include "detail_card.h"
#include "hr_measure.h"
#include "spo2_chart.h"

#include <stdio.h>
#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/time.h>
#include <pbl/util/math.h>
#include <pbl/util/size.h>
#include <pbl/util/time.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/graphics/text.h>
#include <pebble/applib/platform.h>
#include <pebble/graphics/fonts/codepoint.h>
#include <pebble/graphics/text/text.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/clock.h>
#include <pebble/services/time.h>
#include <pebble/shell/system_theme.h>

#ifdef HEALTH_DETAIL_LARGE
#define SPO2_DETAIL_VALUE_FONT FONT_KEY_LECO_32_BOLD_NUMBERS
#define SPO2_DETAIL_TEXT_FONT  FONT_KEY_GOTHIC_18_BOLD
#define SPO2_DETAIL_PAD        PBL_IF_ROUND_ELSE(22, 8)
#define SPO2_DETAIL_GAP        6
#else
#define SPO2_DETAIL_VALUE_FONT FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM
#define SPO2_DETAIL_TEXT_FONT  FONT_KEY_GOTHIC_14_BOLD
#define SPO2_DETAIL_PAD        PBL_IF_ROUND_ELSE(12, 4)
#define SPO2_DETAIL_GAP        4
#endif

typedef enum {
  SpO2DetailState_Off,
  SpO2DetailState_NoData,
  SpO2DetailState_OneReading,
  SpO2DetailState_Chart,
} SpO2DetailState;

typedef struct HealthSpo2DetailCardData {
  HealthData *health_data;
  bool enabled;
  uint16_t count;
  uint8_t min_percent;
  uint8_t max_percent;
  uint8_t last_percent;
  uint32_t last_utc_sec;
  uint16_t num_readings;
  SpO2DetailState state;
  HealthSpo2Chart chart;
  HealthDetailCard *detail_card;
  const char *action_label;
  const char *action_ready_label;
  const char *action_cancelled_label;
  const char *enable_label;
} HealthSpo2DetailCardData;

static GSize prv_measure_text(GContext *ctx, const char *text, GFont font, int16_t width,
                              int16_t max_height) {
  const GRect box = GRect(0, 0, width, max_height);
  return graphics_text_layout_get_max_used_size(ctx, text, font, box, GTextOverflowModeWordWrap,
                                                GTextAlignmentCenter, nullptr);
}

static void prv_draw_centered_text(GContext *ctx, const GRect *page, int16_t y, int16_t h,
                                   const char *text, GFont font, GColor color, int16_t line_h) {
  if (h <= 0) {
    return;
  }
  const GRect column = health_detail_card_page_column(page, y, h);
  const GSize size = prv_measure_text(ctx, text, font, column.size.w, 8 * line_h);
  const int16_t text_h = PBL_MIN(size.h, h);
  const int16_t text_y = column.origin.y + ((column.size.h - text_h) / 2);
  const GRect rect = GRect(column.origin.x, text_y, column.size.w, text_h);
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, text, font, rect, GTextOverflowModeWordWrap, GTextAlignmentCenter,
                     nullptr);
}

static int16_t prv_disclaimer_height(GContext *ctx, const GRect *page, const char *text, GFont font,
                                     int16_t line_h, int16_t pad) {
  int16_t height = line_h;
  for (int i = 0; i < 4; i++) {
    const int16_t y = page->size.h - pad - height;
    const GRect column = health_detail_card_page_column(page, y, height);
    const GSize size = prv_measure_text(ctx, text, font, column.size.w, 4 * line_h);
    height = PBL_MAX(size.h, line_h);
  }
  return height;
}

static void prv_draw_page(GContext *ctx, const GRect *page, void *context) {
  HealthSpo2DetailCardData *card_data = context;
  const GFont value_font = fonts_get_system_font(SPO2_DETAIL_VALUE_FONT);
  const GFont text_font = fonts_get_system_font(SPO2_DETAIL_TEXT_FONT);
  const int16_t value_h = fonts_get_font_height(value_font);
  const int16_t line_h = fonts_get_font_height(text_font);

  const GColor bg_color = system_theme_get_bg_color();
  const GColor legible = gcolor_legible_over(bg_color);
  const GColor text_color = PBL_IF_COLOR_ELSE(
      gcolor_equal(legible, GColorBlack) ? GColorMidnightGreen : legible, legible);

  const bool enabled = card_data->state != SpO2DetailState_Off;
  const bool has_today =
      (card_data->count > 0) && (card_data->last_percent > 0) && (card_data->last_utc_sec != 0);
  // Before today's first reading, show the one the summary card shows
  const bool has_earlier =
      !has_today && health_data_spo2_has_recent_reading(card_data->health_data);
  const bool has_reading = health_spo2_detail_shows_reading(enabled, has_today, has_earlier);

  // Top: last reading with its time, or a dash and why it is missing
  const int16_t top_y = SPO2_DETAIL_PAD;
  int16_t top_h = has_reading ? value_h : (value_h + 2 + line_h);
  const GRect top_column = health_detail_card_page_column(page, top_y, top_h);
  if (has_reading) {
    const unsigned percent =
        has_today ? card_data->last_percent : (unsigned)card_data->health_data->spo2_percent;
    const time_t last_time = has_today
                                 ? pbl_time_from_low32(card_data->last_utc_sec, pbl_realtime())
                                 : card_data->health_data->spo2_last_updated;
    char value[8];
    snprintf(value, sizeof(value), "%u%%", percent);
    char time_text[16];
    clock_copy_time_string_timestamp(time_text, sizeof(time_text), last_time);
    const char *day_text = health_data_spo2_is_from_yesterday(last_time)
                               ? pbl_i18n_get("Yesterday", card_data)
                               : nullptr;

    const int16_t value_w = prv_measure_text(ctx, value, value_font, top_column.size.w, value_h).w;
    int16_t side_w = prv_measure_text(ctx, time_text, text_font, top_column.size.w, line_h).w;
    if (day_text) {
      side_w =
          PBL_MAX(side_w, prv_measure_text(ctx, day_text, text_font, top_column.size.w, line_h).w);
    }

    graphics_context_set_text_color(ctx, text_color);
    if (value_w + SPO2_DETAIL_GAP + side_w <= top_column.size.w) {
      // Value on the left, time on the right, with the day on the line above it
      graphics_draw_text(ctx, value, value_font,
                         GRect(top_column.origin.x, top_y, top_column.size.w, value_h),
                         GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
      if (day_text) {
        graphics_draw_text(
            ctx, day_text, text_font,
            GRect(top_column.origin.x, top_y + value_h - 2 * line_h, top_column.size.w, line_h),
            GTextOverflowModeFill, GTextAlignmentRight, nullptr);
      }
      graphics_draw_text(
          ctx, time_text, text_font,
          GRect(top_column.origin.x, top_y + value_h - line_h, top_column.size.w, line_h),
          GTextOverflowModeFill, GTextAlignmentRight, nullptr);
    } else {
      // Too narrow for both side by side: the time goes under the value
      graphics_draw_text(ctx, value, value_font,
                         GRect(top_column.origin.x, top_y, top_column.size.w, value_h),
                         GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
      char below[48];
      if (day_text) {
        snprintf(below, sizeof(below), "%s %s", day_text, time_text);
      } else {
        snprintf(below, sizeof(below), "%s", time_text);
      }
      const GRect below_column = health_detail_card_page_column(page, top_y + value_h, line_h);
      graphics_draw_text(ctx, below, text_font,
                         GRect(below_column.origin.x, top_y + value_h, below_column.size.w, line_h),
                         GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
      top_h += line_h;
    }
  } else {
    graphics_context_set_text_color(ctx, text_color);
    graphics_draw_text(ctx, "--", value_font,
                       GRect(top_column.origin.x, top_y, top_column.size.w, value_h),
                       GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
    const char *empty_label = enabled ? pbl_i18n_get("No readings today", card_data)
                                      : pbl_i18n_get("Oxygen off", card_data);
    graphics_draw_text(ctx, empty_label, text_font,
                       GRect(top_column.origin.x, top_y + value_h + 2, top_column.size.w, line_h),
                       GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
  }

  // Bottom: short disclaimer, wrapped to fit the column, above the button that measures now
  const int16_t bottom_pad =
      card_data->detail_card
          ? PBL_MAX(health_detail_card_header_action_space(card_data->detail_card), SPO2_DETAIL_PAD)
          : SPO2_DETAIL_PAD;
  const char *disclaimer = pbl_i18n_get("Not a medical device", card_data);
  const int16_t disclaimer_h =
      prv_disclaimer_height(ctx, page, disclaimer, text_font, line_h, bottom_pad);
  const int16_t disclaimer_y = page->size.h - bottom_pad - disclaimer_h;
  const GRect disclaimer_column = health_detail_card_page_column(page, disclaimer_y, disclaimer_h);
  graphics_context_set_text_color(ctx, text_color);
  graphics_draw_text(ctx, disclaimer, text_font, disclaimer_column, GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, nullptr);

  const int16_t body_y = top_y + top_h + SPO2_DETAIL_GAP;
  const int16_t body_bottom = disclaimer_y - SPO2_DETAIL_GAP;
  const int16_t body_h = body_bottom - body_y;
  if (body_h <= 0) {
    return;
  }

  switch (card_data->state) {
    case SpO2DetailState_Off: {
      prv_draw_centered_text(ctx, page, body_y, body_h,
                             pbl_i18n_get("Turn it on to measure.", card_data), text_font,
                             text_color, line_h);
      break;
    }
    case SpO2DetailState_NoData: {
      const char *text =
          has_earlier ? pbl_i18n_get("No readings today", card_data)
                      : pbl_i18n_get("Readings appear after a measurement with the wrist still.",
                                     card_data);
      prv_draw_centered_text(ctx, page, body_y, body_h, text, text_font, text_color, line_h);
      break;
    }
    case SpO2DetailState_OneReading: {
      char text[128];
      snprintf(text, sizeof(text), "%s\n%s", pbl_i18n_get("One reading today", card_data),
               pbl_i18n_get("The chart appears with more readings.", card_data));
      prv_draw_centered_text(ctx, page, body_y, body_h, text, text_font, text_color, line_h);
      break;
    }
    case SpO2DetailState_Chart: {
      const int16_t stats_h = line_h;
      const int16_t stats_gap = 2;
      const int16_t chart_h = body_h - stats_h - stats_gap;
      if (chart_h <= 0) {
        break;
      }
      const GRect chart_column = health_detail_card_page_column(page, body_y, chart_h);
      health_spo2_chart_draw(ctx, &chart_column, &card_data->chart);

      char range[16];
      snprintf(range, sizeof(range), "%u–%u%%", (unsigned)card_data->min_percent,
               (unsigned)card_data->max_percent);
      char count[32];
      snprintf(count, sizeof(count), pbl_i18n_get("%u readings", card_data),
               (unsigned)card_data->count);
      const int16_t stats_y = body_y + chart_h + stats_gap;
      const GRect stats_column = health_detail_card_page_column(page, stats_y, stats_h);
      graphics_context_set_text_color(ctx, text_color);
      graphics_draw_text(ctx, range, text_font,
                         GRect(stats_column.origin.x, stats_y, stats_column.size.w, stats_h),
                         GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
      graphics_draw_text(ctx, count, text_font,
                         GRect(stats_column.origin.x, stats_y, stats_column.size.w, stats_h),
                         GTextOverflowModeFill, GTextAlignmentRight, nullptr);
      break;
    }
  }
}

// Take in today's readings and pick what the page shows
static void prv_load(HealthSpo2DetailCardData *card_data, const ActivitySpO2History *today) {
  if (today) {
    card_data->count = today->count;
    card_data->min_percent = today->min_percent;
    card_data->max_percent = today->max_percent;
    card_data->last_percent = today->last_percent;
    card_data->last_utc_sec = today->last_utc_sec;
    card_data->num_readings =
        PBL_MIN(today->num_readings, (uint16_t)ACTIVITY_SPO2_HISTORY_MAX_READINGS);
    if ((card_data->last_percent == 0) && (card_data->num_readings > 0)) {
      const ActivitySpO2Reading *last = &today->readings[card_data->num_readings - 1];
      card_data->last_percent = last->percent;
      card_data->last_utc_sec = last->utc_sec;
    }
    if ((card_data->num_readings > 0) && (today->count > 0)) {
      HealthSpo2ChartReading *points = app_malloc_check(card_data->num_readings * sizeof(*points));
      for (uint16_t i = 0; i < card_data->num_readings; i++) {
        const time_t utc = pbl_time_from_low32(today->readings[i].utc_sec, pbl_realtime());
        points[i] = (HealthSpo2ChartReading){
          .minute = (uint16_t)time_util_get_minute_of_day(utc),
          .percent = today->readings[i].percent,
        };
      }
      const HealthSpo2ChartData chart_data = {
        .readings = points,
        .num_readings = card_data->num_readings,
      };
      health_spo2_chart_init(&card_data->chart, &chart_data);
      app_free(points);
    }
  }

  if (!card_data->enabled) {
    card_data->state = SpO2DetailState_Off;
  } else if ((card_data->count == 0) || (card_data->last_percent == 0)) {
    card_data->state = SpO2DetailState_NoData;
  } else if ((card_data->count <= 1) || (card_data->num_readings <= 1)) {
    card_data->state = SpO2DetailState_OneReading;
  } else {
    card_data->state = SpO2DetailState_Chart;
  }
}

static const char *prv_action_get_label(void *context) {
  HealthSpo2DetailCardData *card_data = context;
  // With oxygen off the same button turns it on, to measure right away
  return (card_data->state == SpO2DetailState_Off) ? card_data->enable_label : card_data->action_label;
}

// The measurement screen calls this when it closes: show the reading that came in
static void prv_measure_notice_changed(void *context, bool cancelled_notice) {
  HealthSpo2DetailCardData *card_data = context;
  card_data->action_label =
      cancelled_notice ? card_data->action_cancelled_label : card_data->action_ready_label;

  health_data_update_spo2(card_data->health_data);
  ActivitySpO2History *today = app_malloc_check(sizeof(*today));
  health_data_spo2_get_today(today);
  prv_load(card_data, today);
  app_free(today);

  if (card_data->detail_card) {
    health_detail_card_mark_dirty(card_data->detail_card);
  }
}

static void prv_action_activate(void *context) {
  HealthSpo2DetailCardData *card_data = context;
  if (card_data->state == SpO2DetailState_Off) {
#ifdef CONFIG_SERVICE_HRM
    activity_prefs_set_spo2_enabled(true);
#endif
    health_spo2_enable_notice_show();
    card_data->enabled = true;
    ActivitySpO2History *today = app_malloc_check(sizeof(*today));
    health_data_spo2_get_today(today);
    prv_load(card_data, today);
    app_free(today);
    if (card_data->detail_card) {
      health_detail_card_mark_dirty(card_data->detail_card);
    }
    return;
  }
  health_spo2_measure_start(prv_measure_notice_changed, context);
}

Window *health_spo2_detail_card_create(HealthData *health_data, const ActivitySpO2History *today) {
  HealthSpo2DetailCardData *card_data = app_zalloc_check(sizeof(HealthSpo2DetailCardData));
  card_data->health_data = health_data;
  card_data->enabled = activity_prefs_spo2_is_enabled();
  card_data->action_ready_label = pbl_i18n_get(pbl_i18n_noop("Measure oxygen"), card_data);
  card_data->action_cancelled_label =
      pbl_i18n_get(pbl_i18n_noop("Measurement cancelled"), card_data);
  card_data->enable_label = pbl_i18n_get(pbl_i18n_noop("Turn on oxygen"), card_data);
  card_data->action_label = card_data->action_ready_label;
  prv_load(card_data, today);

  const HealthDetailCardConfig config = {
    .bg_follows_theme = true,
    .header =
        &(HealthDetailHeader){
          .height = PBL_DISPLAY_HEIGHT,
          .draw = prv_draw_page,
          .context = card_data,
        },
    .action =
        &(HealthDetailAction){
          .fill = PBL_IF_COLOR_ELSE(GColorTiffanyBlue, GColorClear),
          .get_label = prv_action_get_label,
          .activate = prv_action_activate,
          .context = card_data,
        },
    .data = card_data,
  };
  card_data->detail_card = health_detail_card_create(&config);
  return (Window *)card_data->detail_card;
}

void health_spo2_detail_card_destroy(Window *window) {
  hr_measure_detach();
  HealthDetailCard *card = (HealthDetailCard *)window;
  HealthSpo2DetailCardData *card_data = card->data;
  pbl_i18n_free_all(card_data);
  app_free(card_data);
  health_detail_card_destroy(card);
}
