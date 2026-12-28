/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "sleep_detail_card.h"

#include "detail_card.h"

#include <stdio.h>
#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/time.h>
#include <pbl/kernel/timezone.h>
#include <pbl/util/math.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/graphics/graphics.h>
#include <pebble/applib/graphics/text.h>
#include <pebble/applib/pbl_std/pbl_std.h>
#include <pebble/applib/preferred_content_size.h>
#include <pebble/graphics/draw/bitmap.h>
#include <pebble/resource/resource.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/activity/activity_sleep_battery.h>
#include <pebble/services/activity/health_util.h>
#include <pebble/services/clock.h>
#include <pebble/services/time.h>
#include <resource/resource_ids.auto.h>

typedef struct HealthSleepDetailCard {
  HealthData *health_data;
  int32_t daily_avg;
  int32_t weekly_max;

  int16_t num_zones;
  HealthDetailZone zones[MAX_NUM_ZONES];

  GBitmap *moon;

  //! Last night's battery levels are read from flash once per night, not on every redraw
  time_t cached_battery_start;
  time_t cached_battery_end;
  ActivitySleepBattery cached_battery;
  bool has_cached_battery;
} HealthSleepDetailCardData;

#define BG_COLOR PBL_IF_COLOR_ELSE(GColorOxfordBlue, GColorWhite)

// Stage colors, shared by the hypnogram and the deep sleep block
#define AWAKE_COLOR PBL_IF_COLOR_ELSE(GColorSunsetOrange, GColorWhite)
#define LIGHT_COLOR PBL_IF_COLOR_ELSE(GColorVividCerulean, GColorDarkGray)
#define DEEP_COLOR  PBL_IF_COLOR_ELSE(GColorBlueMoon, GColorBlack)

#define CORNER_RADIUS (3)

#ifdef HEALTH_DETAIL_LARGE
#define CAPTION_FONT FONT_KEY_GOTHIC_18_BOLD
#define CAPTION_H    (20)
#define TIME_DY      (4)
#define TIME_H       (34)
//! Shorter on round displays, keeping the blocks below it clear of the narrowing circle
#define HYPNOGRAM_H      PBL_IF_ROUND_ELSE(60, 76)
#define LANE_LABEL_W     (42)
#define BLOCK_H          (56)
#define BLOCK_LABEL_DY   (5)
#define BLOCK_VALUE_DY   (22)
#define BLOCK_VALUE_FONT FONT_KEY_GOTHIC_24_BOLD
#define HERO_GAP         (8)
#define HERO_BLOCK_GAP   (8)
#else
#define CAPTION_FONT     FONT_KEY_GOTHIC_14_BOLD
#define CAPTION_H        (16)
#define TIME_DY          (3)
#define TIME_H           (22)
#define HYPNOGRAM_H      (54)
#define LANE_LABEL_W     (40)
#define BLOCK_H          (40)
#define BLOCK_LABEL_DY   (1)
#define BLOCK_VALUE_DY   (14)
#define BLOCK_VALUE_FONT FONT_KEY_GOTHIC_18_BOLD
#define HERO_GAP         (4)
#define HERO_BLOCK_GAP   (6)
#endif

#ifdef HEALTH_DETAIL_LARGE
#define DEEP_SLEEP_LABEL "DEEP SLEEP"
#else
//! The block is too narrow for "DEEP SLEEP"; its color matches the deep lane
#define DEEP_SLEEP_LABEL "DEEP"
#endif

typedef enum SleepStage {
  SleepStage_Awake,
  SleepStage_Light,
  SleepStage_Deep,
  SleepStageCount,
} SleepStage;

//! Last night: from falling asleep in the first sleep session to waking from the last one
typedef struct SleepNight {
  time_t start;
  time_t end;
} SleepNight;

static bool prv_get_night(HealthData *health_data, SleepNight *night) {
  const int num_sessions = health_data_sleep_get_num_sessions(health_data);
  const ActivitySession *sessions = health_data_sleep_get_sessions(health_data);
  *night = (SleepNight){};
  for (int i = 0; i < num_sessions; i++) {
    const ActivitySession *session = &sessions[i];
    if (session->type != ActivitySessionType_Sleep || session->length_min == 0) {
      continue;
    }
    const time_t end = session->start_utc + (session->length_min * PBL_SEC_PER_MIN);
    if (night->end == 0 || session->start_utc < night->start) {
      night->start = session->start_utc;
    }
    night->end = PBL_MAX(night->end, end);
  }
  return night->end > night->start;
}

//! LECO number fonts have no letters, so a 12h time with AM/PM falls back to Gothic
static GFont prv_time_font(const char *text) {
#ifdef HEALTH_DETAIL_LARGE
  for (const char *c = text; *c; c++) {
    const char ch = *c;
    if (!((ch >= '0' && ch <= '9') || ch == ':' || ch == '-')) {
      return fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
    }
  }
  return fonts_get_system_font(FONT_KEY_LECO_32_BOLD_NUMBERS);
#else
  return fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
#endif
}

static bool prv_format_session(char *buffer, size_t buffer_size, int32_t sleep_start,
                               int32_t sleep_end) {
  // There's no session when either time is unset; a night without sleep can also come back as
  // the same start and end time
  if (sleep_start <= 0 || sleep_end <= 0 || sleep_start == sleep_end) {
    return false;
  }
  int pos = clock_format_time(buffer, buffer_size, sleep_start / PBL_SEC_PER_HOUR,
                              (sleep_start % PBL_SEC_PER_HOUR) / PBL_SEC_PER_MIN, false);
  pos += snprintf(buffer + pos, buffer_size - pos, "-");
  clock_format_time(buffer + pos, buffer_size - pos, sleep_end / PBL_SEC_PER_HOUR,
                    (sleep_end % PBL_SEC_PER_HOUR) / PBL_SEC_PER_MIN, false);
  return true;
}

// Hypnogram
//////////////

typedef struct Hypnogram {
  GRect plot;
  int16_t lane_h;
  SleepNight night;
} Hypnogram;

static int16_t prv_time_to_x(const Hypnogram *hypnogram, time_t time) {
  const time_t clamped = PBL_CLAMP(time, hypnogram->night.start, hypnogram->night.end);
  const int32_t span = hypnogram->night.end - hypnogram->night.start;
  return hypnogram->plot.origin.x +
         (int16_t)((int64_t)(clamped - hypnogram->night.start) * hypnogram->plot.size.w / span);
}

static void prv_fill_stage(GContext *ctx, const Hypnogram *hypnogram, SleepStage stage,
                           time_t start, time_t end, GColor color) {
  const int16_t x0 = prv_time_to_x(hypnogram, start);
  const int16_t x1 = PBL_MAX(prv_time_to_x(hypnogram, end), x0 + 1);
  const GRect rect = GRect(x0, hypnogram->plot.origin.y + (stage * hypnogram->lane_h) + 1, x1 - x0,
                           hypnogram->lane_h - 2);
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, &rect);
#if PBL_BW
  if (stage == SleepStage_Awake) {
    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_draw_rect(ctx, &rect);
  }
#endif
}

//! A dotted guide along the middle of a lane
static void prv_draw_guide(GContext *ctx, const Hypnogram *hypnogram, SleepStage stage, int16_t x0,
                           int16_t x1) {
  const int16_t y =
      hypnogram->plot.origin.y + (stage * hypnogram->lane_h) + (hypnogram->lane_h / 2);
  graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorDarkGray, GColorBlack));
  // Aligned to the plot, so redrawn stretches line up with the rest
  const int16_t first_x = x0 + ((3 - ((x0 - hypnogram->plot.origin.x) % 3)) % 3);
  for (int16_t x = first_x; x < x1; x += 3) {
    graphics_draw_pixel(ctx, GPoint(x, y));
  }
}

//! The stages of the night over time, a lane per stage: light while in a sleep session, deep
//! while restful within it, awake in the gaps between sessions
static void prv_draw_hypnogram(GContext *ctx, const GRect *rect, HealthData *health_data,
                               void *i18n_owner) {
  const GColor fg = gcolor_legible_over(BG_COLOR);
  Hypnogram hypnogram = {
    .plot = GRect(rect->origin.x + LANE_LABEL_W, rect->origin.y, rect->size.w - LANE_LABEL_W,
                  rect->size.h),
    .lane_h = rect->size.h / SleepStageCount,
  };

  const char *labels[SleepStageCount] = {
    [SleepStage_Awake] = pbl_i18n_get("Awake", i18n_owner),
    [SleepStage_Light] = pbl_i18n_get("Light", i18n_owner),
    [SleepStage_Deep] = pbl_i18n_get("Deep", i18n_owner),
  };
  GFont label_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  graphics_context_set_text_color(ctx, fg);
  for (int stage = 0; stage < SleepStageCount; stage++) {
    const int16_t lane_y = rect->origin.y + (stage * hypnogram.lane_h);
    const GRect label_rect =
        GRect(rect->origin.x, lane_y + ((hypnogram.lane_h - 18) / 2), LANE_LABEL_W - 4, 18);
    graphics_draw_text(ctx, labels[stage], label_font, label_rect, GTextOverflowModeFill,
                       GTextAlignmentLeft, nullptr);

    prv_draw_guide(ctx, &hypnogram, stage, hypnogram.plot.origin.x,
                   grect_get_max_x(&hypnogram.plot));
  }

  if (!prv_get_night(health_data, &hypnogram.night)) {
    return;
  }

  const int num_sessions = health_data_sleep_get_num_sessions(health_data);
  const ActivitySession *sessions = health_data_sleep_get_sessions(health_data);

  // Light through each sleep session, awake in the gaps between them
  time_t previous_end = 0;
  for (int i = 0; i < num_sessions; i++) {
    const ActivitySession *session = &sessions[i];
    if (session->type != ActivitySessionType_Sleep || session->length_min == 0) {
      continue;
    }
    const time_t end = session->start_utc + (session->length_min * PBL_SEC_PER_MIN);
    if (previous_end && session->start_utc > previous_end) {
      prv_fill_stage(ctx, &hypnogram, SleepStage_Awake, previous_end, session->start_utc,
                     AWAKE_COLOR);
    }
    prv_fill_stage(ctx, &hypnogram, SleepStage_Light, session->start_utc, end, LIGHT_COLOR);
    previous_end = PBL_MAX(previous_end, end);
  }

  // Deep while restful, taking that stretch out of the light lane
  for (int i = 0; i < num_sessions; i++) {
    const ActivitySession *session = &sessions[i];
    if (session->type != ActivitySessionType_RestfulSleep || session->length_min == 0) {
      continue;
    }
    const time_t end = session->start_utc + (session->length_min * PBL_SEC_PER_MIN);
    prv_fill_stage(ctx, &hypnogram, SleepStage_Light, session->start_utc, end, BG_COLOR);
    prv_draw_guide(
        ctx, &hypnogram, SleepStage_Light, prv_time_to_x(&hypnogram, session->start_utc),
        PBL_MAX(prv_time_to_x(&hypnogram, end), prv_time_to_x(&hypnogram, session->start_utc) + 1));
    prv_fill_stage(ctx, &hypnogram, SleepStage_Deep, session->start_utc, end, DEEP_COLOR);
  }
}

// Last night page
//////////////////

typedef struct LastNight {
  bool valid;
  time_t start;
  time_t end;
  int32_t total_seconds;
} LastNight;

//! The last concluded night ending today in the local calendar, from falling asleep to waking.
//! Never falls back to an earlier day.
static bool prv_get_last_night(HealthData *health_data, LastNight *night) {
  *night = (LastNight){};
  const int num_sessions = health_data_sleep_get_num_sessions(health_data);
  const ActivitySession *sessions = health_data_sleep_get_sessions(health_data);
  const time_t now = pbl_realtime();
  const uint32_t today = time_util_get_day(now);

  for (int i = 0; i < num_sessions; i++) {
    const ActivitySession *session = &sessions[i];
    if ((session->type != ActivitySessionType_Sleep) || (session->length_min == 0)) {
      continue;
    }
    const time_t start = session->start_utc;
    const time_t end = start + ((time_t)session->length_min * PBL_SEC_PER_MIN);
    if ((end > now) || (time_util_get_day(end) != today)) {
      continue;
    }
    if (!night->valid || (start < night->start)) {
      night->start = start;
    }
    if (!night->valid || (end > night->end)) {
      night->end = end;
    }
    night->total_seconds += (int32_t)session->length_min * PBL_SEC_PER_MIN;
    night->valid = true;
  }
  return night->valid && (night->end > night->start);
}

static GFont prv_last_night_font(bool large) {
  return fonts_get_system_font(large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD);
}

static GFont prv_last_night_label_font(bool large) {
  return fonts_get_system_font(large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
}

static GFont prv_last_night_value_font(bool large) {
  return fonts_get_system_font(large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD);
}

static GSize prv_text_size(const char *text, GFont font) {
  return app_graphics_text_layout_get_content_size(text, font, GRect(0, 0, 500, 200),
                                                   GTextOverflowModeFill, GTextAlignmentLeft);
}

static void prv_draw_text_center(GContext *ctx, const char *text, GFont font, int16_t center_y,
                                 int16_t x, int16_t width) {
  if (!text) {
    return;
  }
  const int16_t height = fonts_get_font_height(font);
  const GRect rect = GRect(x, center_y - (height / 2), width, height);
  graphics_draw_text(ctx, text, font, rect, GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
}

//! "7h 12m", "10h 05m", "42m", "7h": LECO digits with G28 units, 3, 9 and 3 px apart
static void prv_draw_duration(GContext *ctx, const GRect *page, int32_t total_seconds,
                              int16_t center_y) {
  const int hours = total_seconds / (int32_t)PBL_SEC_PER_HOUR;
  const int minutes = (total_seconds % (int32_t)PBL_SEC_PER_HOUR) / (int32_t)PBL_SEC_PER_MIN;
  const GFont number_font = fonts_get_system_font(FONT_KEY_LECO_38_BOLD_NUMBERS);
  const GFont unit_font = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);

  char hours_text[8] = {};
  char minutes_text[8] = {};
  if (hours > 0) {
    snprintf(hours_text, sizeof(hours_text), "%d", hours);
  }
  if ((minutes > 0) || (hours == 0)) {
    snprintf(minutes_text, sizeof(minutes_text), "%02d", minutes);
  }

  int16_t total_w = 0;
  if (hours_text[0]) {
    total_w += prv_text_size(hours_text, number_font).w + 3 + prv_text_size("h", unit_font).w;
  }
  if (hours_text[0] && minutes_text[0]) {
    total_w += 9;
  }
  if (minutes_text[0]) {
    total_w += prv_text_size(minutes_text, number_font).w + 3 + prv_text_size("m", unit_font).w;
  }

  int16_t x = page->origin.x + ((page->size.w - total_w) / 2);
  const int16_t number_h = fonts_get_font_height(number_font);
  const int16_t unit_h = fonts_get_font_height(unit_font);
  const int16_t top = center_y - (number_h / 2);
  const int16_t unit_top = top + number_h - unit_h;

  if (hours_text[0]) {
    GSize size = prv_text_size(hours_text, number_font);
    graphics_draw_text(ctx, hours_text, number_font, GRect(x, top, size.w + 2, number_h),
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
    x += size.w + 3;
    size = prv_text_size("h", unit_font);
    graphics_draw_text(ctx, "h", unit_font, GRect(x, unit_top, size.w + 2, unit_h),
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
    x += size.w;
    if (minutes_text[0]) {
      x += 9;
    }
  }
  if (minutes_text[0]) {
    GSize size = prv_text_size(minutes_text, number_font);
    graphics_draw_text(ctx, minutes_text, number_font, GRect(x, top, size.w + 2, number_h),
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
    x += size.w + 3;
    size = prv_text_size("m", unit_font);
    graphics_draw_text(ctx, "m", unit_font, GRect(x, unit_top, size.w + 2, unit_h),
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
  }
}

static bool prv_format_interval(time_t start_utc, time_t end_utc, char *buffer, size_t size) {
  struct pbl_tm start_tm;
  struct pbl_tm end_tm;
  pbl_localtime_r(&start_utc, &start_tm);
  pbl_localtime_r(&end_utc, &end_tm);
  char start[24];
  char end[24];
  if (clock_format_time(start, sizeof(start), start_tm.tm_hour, start_tm.tm_min, true) == 0 ||
      clock_format_time(end, sizeof(end), end_tm.tm_hour, end_tm.tm_min, true) == 0) {
    return false;
  }
  snprintf(buffer, size, "%s - %s", start, end);
  return true;
}

//! First page of the sleep detail: last night's duration, interval and battery at both ends.
//! Never touches a sensor; missing values show "No data".
static void prv_draw_last_night(GContext *ctx, const GRect *page, void *context) {
  HealthSleepDetailCardData *card_data = context;
  HealthData *health_data = card_data->health_data;
  const bool large = preferred_content_size() >= PreferredContentSizeExtraLarge;
  const GFont title_font = prv_last_night_font(large);
  const GFont label_font = prv_last_night_label_font(large);
  const GFont value_font = prv_last_night_value_font(large);
  const GFont interval_font = prv_last_night_font(large);
  const GFont split_font =
      fonts_get_system_font(large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
  const int16_t column_w = PBL_MIN(page->size.w - 20, 180);
  const int16_t column_x = page->origin.x + ((page->size.w - column_w) / 2);
  const GColor fg = gcolor_legible_over(BG_COLOR);
  const GColor accent = PBL_IF_COLOR_ELSE(GColorVividCerulean, GColorBlack);

  LastNight night;
  const bool has_night = prv_get_last_night(health_data, &night);

  // Title with the moon icon
  const char *title = pbl_i18n_get("Last night", card_data);
  const GSize title_size = prv_text_size(title, title_font);
  const int16_t moon_w = 11;
  const int16_t moon_gap = 7;
  const int16_t group_w = moon_w + moon_gap + title_size.w;
  const int16_t group_x = page->origin.x + ((page->size.w - group_w) / 2);
  if (card_data->moon) {
    // The moon resource is a colored bitmap: use its alpha mask tinted like the text.
    const GCompOp saved_mode = ctx->draw_state.compositing_mode;
    const GColor saved_tint = ctx->draw_state.tint_color;
    graphics_context_set_compositing_mode(ctx, GCompOpTint);
    graphics_context_set_tint_color(ctx, fg);
    graphics_draw_bitmap_in_rect(ctx, card_data->moon,
                                 &GRect(group_x, page->origin.y + 16, 11, 17));
    graphics_context_set_compositing_mode(ctx, saved_mode);
    graphics_context_set_tint_color(ctx, saved_tint);
  }
  graphics_context_set_text_color(ctx, fg);
  const int16_t title_h = fonts_get_font_height(title_font);
  graphics_draw_text(ctx, title, title_font,
                     GRect(group_x + moon_w + moon_gap, page->origin.y + 24 - (title_h / 2),
                           title_size.w + 4, title_h),
                     GTextOverflowModeFill, GTextAlignmentLeft, nullptr);

  char interval[64] = {};
  bool has_interval =
      has_night && prv_format_interval(night.start, night.end, interval, sizeof(interval));
  const bool has_duration = has_night && (night.total_seconds > 0);
  bool interval_wraps = false;
  if (has_interval) {
    const GSize interval_size = prv_text_size(interval, interval_font);
    interval_wraps = interval_size.w > column_w;
  }

  const char *no_data = pbl_i18n_get("No data", card_data);
  if (!has_duration && !has_interval) {
    prv_draw_text_center(ctx, no_data, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                         page->origin.y + 78, column_x, column_w);
  } else {
    const int16_t duration_y = page->origin.y + (interval_wraps ? 58 : 66);
    if (has_duration) {
      prv_draw_duration(ctx, page, night.total_seconds, duration_y);
    } else {
      prv_draw_text_center(ctx, no_data, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD), duration_y,
                           column_x, column_w);
    }
    if (has_interval) {
      if (interval_wraps) {
        struct pbl_tm start_tm;
        struct pbl_tm end_tm;
        pbl_localtime_r(&night.start, &start_tm);
        pbl_localtime_r(&night.end, &end_tm);
        char start[24];
        char end[24];
        clock_format_time(start, sizeof(start), start_tm.tm_hour, start_tm.tm_min, true);
        clock_format_time(end, sizeof(end), end_tm.tm_hour, end_tm.tm_min, true);
        prv_draw_text_center(ctx, start, split_font, page->origin.y + 90, column_x, column_w);
        prv_draw_text_center(ctx, end, split_font, page->origin.y + 112, column_x, column_w);
      } else {
        prv_draw_text_center(ctx, interval, interval_font, page->origin.y + 104, column_x,
                             column_w);
      }
    } else {
      prv_draw_text_center(ctx, no_data, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                           page->origin.y + 104, column_x, column_w);
    }
  }

  // Separator and battery block
  const GRect separator = GRect(column_x, page->origin.y + 125, column_w, 2);
  graphics_context_set_fill_color(ctx, accent);
  graphics_fill_rect(ctx, &separator);

  graphics_context_set_text_color(ctx, accent);
  const int16_t label_h = fonts_get_font_height(label_font);
  prv_draw_text_center(ctx, pbl_i18n_get("Battery", card_data), label_font, page->origin.y + 143,
                       column_x, column_w);

  ActivitySleepBattery battery = {};
  bool has_battery = false;
  if (has_night) {
    if ((card_data->cached_battery_start == night.start) &&
        (card_data->cached_battery_end == night.end)) {
      battery = card_data->cached_battery;
      has_battery = card_data->has_cached_battery;
    } else {
      has_battery = activity_sleep_battery_get(time_util_get_day(night.end), night.start, night.end,
                                               &battery);
      card_data->cached_battery_start = night.start;
      card_data->cached_battery_end = night.end;
      card_data->cached_battery = battery;
      card_data->has_cached_battery = has_battery;
    }
  }

  const char *start_label = pbl_i18n_get(pbl_i18n_ctx_noop("SleepBattery", "Start"), card_data);
  const char *end_label = pbl_i18n_get(pbl_i18n_ctx_noop("SleepBattery", "End"), card_data);
  graphics_context_set_text_color(ctx, fg);
  const int16_t rows[2] = {page->origin.y + 172, page->origin.y + 203};
  for (int i = 0; i < 2; i++) {
    const char *label = (i == 0) ? start_label : end_label;
    graphics_draw_text(ctx, label, label_font,
                       GRect(column_x, rows[i] - (label_h / 2), column_w, label_h),
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
    const bool has_value = has_battery && ((i == 0) ? battery.has_start : battery.has_end);
    if (has_value) {
      char value[8];
      snprintf(value, sizeof(value), "%u%%",
               (unsigned int)((i == 0) ? battery.start_percent : battery.end_percent));
      const int16_t value_h = fonts_get_font_height(value_font);
      graphics_draw_text(ctx, value, value_font,
                         GRect(column_x, rows[i] - (value_h / 2), column_w, value_h),
                         GTextOverflowModeFill, GTextAlignmentRight, nullptr);
    } else {
      graphics_draw_text(ctx, no_data, label_font,
                         GRect(column_x, rows[i] - (label_h / 2), column_w, label_h),
                         GTextOverflowModeFill, GTextAlignmentRight, nullptr);
    }
  }
}

// Hero page
//////////////

static void prv_draw_stat_block(GContext *ctx, const GRect *block, GColor fill_color,
                                const char *label, int32_t value_seconds, void *i18n_owner,
                                bool zero_is_real) {
  graphics_context_set_fill_color(ctx, fill_color);
  graphics_fill_round_rect(ctx, block, CORNER_RADIUS, GCornersAll);
#if PBL_BW
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_round_rect(ctx, block, CORNER_RADIUS);
#endif

  graphics_context_set_text_color(ctx, gcolor_legible_over(fill_color));
  const GRect label_rect =
      GRect(block->origin.x, block->origin.y + BLOCK_LABEL_DY, block->size.w, 16);
  graphics_draw_text(ctx, label, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD), label_rect,
                     GTextOverflowModeFill, GTextAlignmentCenter, nullptr);

  char value[32];
  if (value_seconds > 0) {
    health_util_format_hours_and_minutes(value, sizeof(value), value_seconds, i18n_owner);
  } else if (zero_is_real) {
    // The formatter would read "0H" for a block counted in minutes
    snprintf(value, sizeof(value), pbl_i18n_get("%dM", i18n_owner), 0);
  } else {
    strncpy(value, EN_DASH, sizeof(value));
  }
  const GRect value_rect = GRect(block->origin.x, block->origin.y + BLOCK_VALUE_DY, block->size.w,
                                 block->size.h - BLOCK_VALUE_DY);
  graphics_draw_text(ctx, value, fonts_get_system_font(BLOCK_VALUE_FONT), value_rect,
                     GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
}

//! Last night's session: its time range, its stages over time, then deep sleep and the 30 day
//! average. The day by day list follows on the next page.
static void prv_draw_hero(GContext *ctx, const GRect *page, void *context) {
  HealthSleepDetailCardData *card_data = context;
  HealthData *health_data = card_data->health_data;
  const GColor fg = gcolor_legible_over(BG_COLOR);

  const int16_t total_h =
      CAPTION_H + TIME_H + HERO_GAP + HYPNOGRAM_H + HERO_BLOCK_GAP + HERO_GAP + BLOCK_H;
  int16_t y = (page->size.h - total_h) / 2;

  graphics_context_set_text_color(ctx, fg);
  const GRect caption_rect = health_detail_card_page_column(page, y, CAPTION_H);
  graphics_draw_text(ctx, pbl_i18n_get("SLEEP SESSION", card_data),
                     fonts_get_system_font(CAPTION_FONT), caption_rect, GTextOverflowModeFill,
                     GTextAlignmentCenter, nullptr);
  y += CAPTION_H;

  char time_text[24];
  const bool has_session = prv_format_session(time_text, sizeof(time_text),
                                              health_data_sleep_get_start_time(health_data),
                                              health_data_sleep_get_end_time(health_data));
  GRect time_rect = health_detail_card_page_column(page, y, TIME_H);
  if (has_session) {
    time_rect.origin.y -= TIME_DY;
    graphics_draw_text(ctx, time_text, prv_time_font(time_text), time_rect, GTextOverflowModeFill,
                       GTextAlignmentCenter, nullptr);
  } else {
    // Say why there is no session, in a font that has letters
    graphics_draw_text(ctx,
                       activity_prefs_tracking_is_enabled()
                           ? pbl_i18n_get("No data available", card_data)
                           : pbl_i18n_get("Tracking off", card_data),
                       fonts_get_system_font(CAPTION_FONT), time_rect, GTextOverflowModeFill,
                       GTextAlignmentCenter, nullptr);
  }
  y += TIME_H + HERO_GAP;

  const GRect hypnogram_rect = health_detail_card_page_column(page, y, HYPNOGRAM_H);
  prv_draw_hypnogram(ctx, &hypnogram_rect, health_data, card_data);
  y += HYPNOGRAM_H + HERO_BLOCK_GAP + HERO_GAP;

  const GRect blocks = health_detail_card_page_column(page, y, BLOCK_H);
  const int16_t block_w = (blocks.size.w - HERO_BLOCK_GAP) / 2;
  const GRect left_block = GRect(blocks.origin.x, blocks.origin.y, block_w, BLOCK_H);
  const GRect right_block =
      GRect(grect_get_max_x(&blocks) - block_w, blocks.origin.y, block_w, BLOCK_H);
  prv_draw_stat_block(ctx, &left_block, PBL_IF_COLOR_ELSE(DEEP_COLOR, GColorWhite),
                      pbl_i18n_get(DEEP_SLEEP_LABEL, card_data),
                      health_data_current_deep_sleep_get(health_data), card_data, has_session);
  prv_draw_stat_block(ctx, &right_block, PBL_IF_COLOR_ELSE(GColorYellow, GColorWhite),
                      pbl_i18n_get("30 DAY", card_data), card_data->daily_avg, card_data,
                      false /* no average yet is missing data */);
}

Window *health_sleep_detail_card_create(HealthData *health_data) {
  HealthSleepDetailCardData *card_data = app_zalloc_check(sizeof(HealthSleepDetailCardData));

  card_data->health_data = health_data;
  card_data->daily_avg = health_data_sleep_get_monthly_average(health_data);
  card_data->moon = gbitmap_create_with_resource_system(SYSTEM_APP, RESOURCE_ID_HEALTH_ICON_MOON);

  const GColor fill_color = PBL_IF_COLOR_ELSE(GColorVividCerulean, GColorDarkGray);
  const GColor today_fill_color = PBL_IF_COLOR_ELSE(GColorElectricBlue, GColorDarkGray);

  health_detail_card_set_render_day_zones(
      card_data->zones, &card_data->num_zones, &card_data->weekly_max,
      true /* format hours and minutes */, false /* show crown */, fill_color, today_fill_color,
      health_data_sleep_get(health_data), card_data);

  const HealthDetailCardConfig config = {
    .daily_avg = card_data->daily_avg,
    .weekly_max = card_data->weekly_max,
    .bg_color = BG_COLOR,
    .num_zones = card_data->num_zones,
    .zones = card_data->zones,
    .header =
        &(HealthDetailHeader){
          .height = PBL_DISPLAY_HEIGHT,
          .draw = prv_draw_last_night,
          .context = card_data,
        },
    .header2 =
        &(HealthDetailHeader){
          .height = PBL_DISPLAY_HEIGHT,
          .draw = prv_draw_hero,
          .context = card_data,
        },
    .data = card_data,
  };

  return (Window *)health_detail_card_create(&config);
}

void health_sleep_detail_card_destroy(Window *window) {
  HealthDetailCard *card = (HealthDetailCard *)window;
  HealthSleepDetailCardData *card_data = card->data;
  if (card_data->moon) {
    gbitmap_destroy(card_data->moon);
  }
  health_detail_card_free_zones(card_data->zones, card_data->num_zones);
  pbl_i18n_free_all(card_data);
  app_free(card_data);
  health_detail_card_destroy(card);
}
