/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "spo2_chart.h"

#include <stdio.h>
#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/math.h>
#include <pbl/util/string.h>
#include <pbl/util/units.h>

#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/graphics/graphics.h>
#include <pebble/graphics/draw/circle.h>
#include <pebble/graphics/fonts/fonts.h>
#include <pebble/graphics/text/text.h>
#include <pebble/services/clock.h>
#include <pebble/services/time.h>
#include <pebble/shell/system_theme.h>

#define BAR_COLOR  PBL_IF_COLOR_ELSE(GColorTiffanyBlue, GColorBlack)
#define GRID_COLOR PBL_IF_COLOR_ELSE(GColorLightGray, GColorBlack)

#define GRID_HOURS   (PBL_HOUR_PER_DAY / HEALTH_SPO2_CHART_NUM_HOUR_LABELS)
#define MAX_BAR_WIDTH 4
#define LABEL_PADDING 3
//! Empty rows between the axis lines and the bars
#define AXIS_GAP 1
//! Empty columns between the end of the axis lines and the widest label
#define AXIS_LINE_PADDING 5

//! Smallest percent span of the y axis, so flat days don't exaggerate small changes
#define MIN_PERCENT_SPAN 6
//! The y axis ends on multiples of this, so its labels read as a scale
#define PERCENT_AXIS_STEP 2

static void prv_format_hour(char *buffer, size_t size, int hour, bool show_am_pm) {
  const char *format = clock_is_24h_style()
                           ? pbl_i18n_noop("%k")
                           : (show_am_pm ? pbl_i18n_noop("%l%p") : pbl_i18n_noop("%l"));
  const struct pbl_tm time_tm = {.tm_hour = hour};
  pbl_strftime_r(buffer, size, pbl_i18n_get(format, buffer), &time_tm);
  pbl_i18n_free(format, buffer);
  // %k and %l pad single digits with a space
  const char *start = string_strip_leading_whitespace(buffer);
  memmove(buffer, start, strlen(start) + 1);
}

static void prv_format_hour_labels(HealthSpo2Chart *chart, bool show_am_pm) {
  for (int i = 0; i < HEALTH_SPO2_CHART_NUM_HOUR_LABELS; i++) {
    prv_format_hour(chart->hour_labels[i], sizeof(chart->hour_labels[i]), i * GRID_HOURS,
                    show_am_pm);
  }
}

//! Rounds the range out to whole axis steps of at least MIN_PERCENT_SPAN, growing whichever end
//! stays within 0-100 and leaves the readings nearer the edge
static void prv_get_axis(uint8_t min_percent, uint8_t max_percent, uint8_t *lo_percent,
                         uint8_t *hi_percent) {
  int16_t lo = (min_percent / PERCENT_AXIS_STEP) * PERCENT_AXIS_STEP;
  int16_t hi = ((max_percent + PERCENT_AXIS_STEP - 1) / PERCENT_AXIS_STEP) * PERCENT_AXIS_STEP;
  if (hi > 100) {
    hi = 100;
  }
  while ((hi - lo) < MIN_PERCENT_SPAN) {
    if (hi < 100) {
      hi = PBL_MIN(hi + PERCENT_AXIS_STEP, 100);
    } else if (lo >= PERCENT_AXIS_STEP) {
      lo -= PERCENT_AXIS_STEP;
    } else {
      break;
    }
  }
  if (hi <= lo) {
    hi = PBL_MIN((int16_t)(lo + 1), 100);
  }
  *lo_percent = lo;
  *hi_percent = hi;
}

void health_spo2_chart_init(HealthSpo2Chart *chart, const HealthSpo2ChartData *data) {
  *chart = (HealthSpo2Chart){.latest_hour = -1};
  // Dropped on the first draw if they don't fit
  prv_format_hour_labels(chart, true);
  if (!data || !data->readings || data->num_readings == 0) {
    return;
  }

  uint8_t min_percent = UINT8_MAX;
  uint8_t max_percent = 0;
  uint16_t latest_minute = 0;
  bool has_reading = false;
  for (uint16_t i = 0; i < data->num_readings; i++) {
    const uint8_t percent = data->readings[i].percent;
    if (percent == 0 || percent > 100) {
      continue;
    }
    const uint16_t minute =
        PBL_MIN(data->readings[i].minute, (uint16_t)(PBL_MIN_PER_DAY - 1));
    const uint8_t hour = minute / PBL_MIN_PER_HOUR;
    if (chart->hour_max[hour] == 0) {
      chart->hour_min[hour] = percent;
      chart->hour_max[hour] = percent;
    } else {
      chart->hour_min[hour] = PBL_MIN(chart->hour_min[hour], percent);
      chart->hour_max[hour] = PBL_MAX(chart->hour_max[hour], percent);
    }
    min_percent = PBL_MIN(min_percent, percent);
    max_percent = PBL_MAX(max_percent, percent);
    if (!has_reading || minute >= latest_minute) {
      has_reading = true;
      latest_minute = minute;
      chart->latest_hour = hour;
      chart->latest_percent = percent;
    }
  }
  if (!has_reading) {
    return;
  }
  chart->min_percent = min_percent;
  chart->max_percent = max_percent;
  prv_get_axis(min_percent, max_percent, &chart->lo_axis, &chart->hi_axis);
}

typedef struct {
  GRect plot;
  int16_t pitch;
  int16_t bar_width;
} ChartLayout;

//! Solid on color displays, dotted on black and white so lines stay lighter than the bars
static void prv_draw_grid_line(GContext *ctx, GPoint start, GPoint end) {
#if PBL_BW
  if (start.x == end.x) {
    graphics_draw_vertical_line_dotted(ctx, start, end.y - start.y + 1);
  } else {
    graphics_draw_horizontal_line_dotted(ctx, start, end.x - start.x + 1);
  }
#else
  graphics_draw_line(ctx, start, end);
#endif
}

static int16_t prv_bar_width(int16_t pitch) {
  return PBL_CLAMP(pitch - 1, 1, MAX_BAR_WIDTH);
}

static int16_t prv_percent_to_y(const ChartLayout *layout, uint8_t percent, uint8_t lo_percent,
                                uint8_t hi_percent) {
  // Keep room at both ends for half a bar and the axis line beyond it
  const int16_t inset = (layout->bar_width / 2) + 1 + AXIS_GAP;
  const int16_t span_px = layout->plot.size.h - 1 - (2 * inset);
  const int16_t bottom = layout->plot.origin.y + layout->plot.size.h - 1 - inset;
  const int16_t span_percent = hi_percent - lo_percent;
  if (span_percent <= 0) {
    return bottom;
  }
  return bottom - ((percent - lo_percent) * span_px) / span_percent;
}

//! Top row of a bar whose highest reading is percent
static int16_t prv_bar_top(const ChartLayout *layout, uint8_t percent, uint8_t lo_percent,
                           uint8_t hi_percent) {
  return prv_percent_to_y(layout, percent, lo_percent, hi_percent) - (layout->bar_width / 2);
}

//! Row just below a bar whose lowest reading is percent
static int16_t prv_bar_bottom(const ChartLayout *layout, uint8_t percent, uint8_t lo_percent,
                              uint8_t hi_percent) {
  return prv_bar_top(layout, percent, lo_percent, hi_percent) + layout->bar_width;
}

static int16_t prv_text_width(GContext *ctx, const char *text, GFont font) {
  return graphics_text_layout_get_max_used_size(ctx, text, font, GRect(0, 0, INT16_MAX, INT16_MAX),
                                                GTextOverflowModeFill, GTextAlignmentLeft, nullptr)
      .w;
}

//! Whether every hour label fits in max_width
static bool prv_hour_labels_fit(GContext *ctx, const HealthSpo2Chart *chart, GFont font,
                                int16_t max_width) {
  for (int i = 0; i < HEALTH_SPO2_CHART_NUM_HOUR_LABELS; i++) {
    if (prv_text_width(ctx, chart->hour_labels[i], font) > max_width) {
      return false;
    }
  }
  return true;
}

static void prv_draw_grid(GContext *ctx, const ChartLayout *layout, GFont font,
                          HealthSpo2Chart *chart, GColor text_color) {
  const GRect *plot = &layout->plot;
  const int16_t label_y = plot->origin.y + plot->size.h;
  const int16_t label_h = fonts_get_font_height(font) + LABEL_PADDING;
  const int16_t grid_spacing = layout->pitch * GRID_HOURS;
  const int16_t label_w = grid_spacing - LABEL_PADDING;
  if (!chart->labels_checked) {
    if (!prv_hour_labels_fit(ctx, chart, font, label_w)) {
      prv_format_hour_labels(chart, false);
    }
    chart->labels_checked = true;
  }
  graphics_context_set_stroke_color(ctx, GRID_COLOR);
  graphics_context_set_text_color(ctx, text_color);
  for (int hour = 0; hour <= PBL_HOUR_PER_DAY; hour += GRID_HOURS) {
    const int16_t x = plot->origin.x + (hour * layout->pitch);
    prv_draw_grid_line(ctx, GPoint(x, plot->origin.y), GPoint(x, label_y + label_h - 1));
    if (hour == PBL_HOUR_PER_DAY) {
      break;
    }
    const GRect label_rect = GRect(x + 2, label_y - 1, label_w, label_h);
    graphics_draw_text(ctx, chart->hour_labels[hour / GRID_HOURS], font, label_rect,
                       GTextOverflowModeFill, GTextAlignmentLeft, nullptr);
  }
}

//! Range label centred on the row y, at the right of the column
static GRect prv_range_label_rect(const GRect *column, int16_t y, GFont font) {
  const int16_t font_h = fonts_get_font_height(font);
  // Gothic glyphs sit low in their box, so pull the text up to centre it on the row
  const int16_t text_offset = (font_h * 2) / 3;
  return GRect(column->origin.x, y - text_offset, column->size.w, font_h + LABEL_PADDING);
}

//! Line across the chart at row y, drawn under the bars
static void prv_draw_axis_line(GContext *ctx, const ChartLayout *layout, int16_t y,
                               int16_t end_x) {
  graphics_context_set_stroke_color(ctx, GRID_COLOR);
  prv_draw_grid_line(ctx, GPoint(layout->plot.origin.x, y), GPoint(end_x - 1, y));
}

static void prv_draw_range_label(GContext *ctx, const GRect *column, int16_t y, const char *text,
                                 GFont font, GColor text_color) {
  const GRect rect = prv_range_label_rect(column, y, font);
  graphics_context_set_text_color(ctx, text_color);
  graphics_draw_text(ctx, text, font, rect, GTextOverflowModeFill, GTextAlignmentRight, nullptr);
}

static void prv_draw_latest(GContext *ctx, const ChartLayout *layout, int16_t x, uint8_t percent,
                            uint8_t lo_percent, uint8_t hi_percent, GColor bg_color) {
  // Same box as a single reading's bar, so the marker is centred on it even at even widths
  const GRect bar =
      GRect(x, prv_bar_top(layout, percent, lo_percent, hi_percent), layout->bar_width,
            layout->bar_width);
  graphics_context_set_fill_color(ctx, bg_color);
  graphics_fill_oval(ctx, grect_inset(bar, GEdgeInsets(-3)), GOvalScaleModeFitCircle);
  graphics_context_set_fill_color(ctx, BAR_COLOR);
  graphics_fill_oval(ctx, grect_inset(bar, GEdgeInsets(-2)), GOvalScaleModeFitCircle);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_oval(ctx, bar, GOvalScaleModeFitCircle);
}

void health_spo2_chart_draw(GContext *ctx, const GRect *bounds, HealthSpo2Chart *chart) {
  if (!chart || chart->latest_hour < 0) {
    return;
  }
  const GColor bg_color = system_theme_get_bg_color();
  const GColor text_color = gcolor_legible_over(bg_color);
  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
  const int16_t font_h = fonts_get_font_height(font);
  const int16_t label_column_w = prv_text_width(ctx, "000", font) + LABEL_PADDING;

  GRect plot = *bounds;
  plot.size.w -= label_column_w;
  plot.size.h -= font_h + LABEL_PADDING;
  if ((plot.size.w < PBL_HOUR_PER_DAY) || (plot.size.h < 8)) {
    return;
  }
  const int16_t pitch = PBL_MAX(plot.size.w / PBL_HOUR_PER_DAY, 1);
  plot.size.w = pitch * PBL_HOUR_PER_DAY;
  ChartLayout layout = {
    .plot = plot,
    .pitch = pitch,
    .bar_width = prv_bar_width(pitch),
  };
  prv_draw_grid(ctx, &layout, font, chart, text_color);

  // Bars are pixel aligned; the width left over goes to the label column, so the chart spans
  // the full bounds
  const GRect label_column =
      GRect(plot.origin.x + plot.size.w, plot.origin.y, bounds->size.w - plot.size.w, plot.size.h);

  const int16_t max_y = plot.origin.y;
  const int16_t min_y = plot.origin.y + plot.size.h - 1;
  char max_text[8];
  char min_text[8];
  snprintf(max_text, sizeof(max_text), "%u", (unsigned)chart->hi_axis);
  snprintf(min_text, sizeof(min_text), "%u", (unsigned)chart->lo_axis);
  const int16_t text_w =
      PBL_MAX(prv_text_width(ctx, max_text, font), prv_text_width(ctx, min_text, font));
  const int16_t line_end_x =
      label_column.origin.x + label_column.size.w - text_w - AXIS_LINE_PADDING;
  prv_draw_axis_line(ctx, &layout, max_y, line_end_x);
  prv_draw_axis_line(ctx, &layout, min_y, line_end_x);

  graphics_context_set_fill_color(ctx, BAR_COLOR);
  for (int hour = 0; hour < PBL_HOUR_PER_DAY; hour++) {
    if (chart->hour_max[hour] == 0) {
      continue;
    }
    const int16_t x =
        plot.origin.x + (hour * pitch) + ((pitch - layout.bar_width) / 2);
    const int16_t top = prv_bar_top(&layout, chart->hour_max[hour], chart->lo_axis,
                                    chart->hi_axis);
    const int16_t bottom = prv_bar_bottom(&layout, chart->hour_min[hour], chart->lo_axis,
                                          chart->hi_axis);
    const GRect rect = GRect(x, top, layout.bar_width, PBL_MAX(bottom - top, 1));
    graphics_fill_round_rect(ctx, &rect, layout.bar_width / 2, GCornersAll);
  }

  const int16_t latest_x =
      plot.origin.x + (chart->latest_hour * pitch) + ((pitch - layout.bar_width) / 2);
  prv_draw_latest(ctx, &layout, latest_x, chart->latest_percent, chart->lo_axis, chart->hi_axis,
                  bg_color);

  prv_draw_range_label(ctx, &label_column, max_y, max_text, font, text_color);
  prv_draw_range_label(ctx, &label_column, min_y, min_text, font, text_color);
}
