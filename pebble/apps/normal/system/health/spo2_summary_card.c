/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "spo2_summary_card.h"

#include "detail_card.h"
#include "spo2_detail_card.h"

#include <inttypes.h>
#include <stdio.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/size.h>
#include <pbl/util/units.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/platform.h>
#include <pebble/graphics/draw/gpath.h>
#include <pebble/graphics/fonts/codepoint.h>
#include <pebble/services/clock.h>
#include <pebble/shell/system_theme.h>
#include <pebble/ui/app_window_stack.h>

typedef struct HealthSpo2SummaryCardData {
  HealthData *health_data;
} HealthSpo2SummaryCardData;

// Blood oxygen card, drawn from the approved Salute / Ossigeno v3 layout
#define SPO2_ICON_SIZE 78
#ifdef HEALTH_DETAIL_LARGE
#define SPO2_VALUE_FONT      FONT_KEY_LECO_32_BOLD_NUMBERS
#define SPO2_MESSAGE_FONT    FONT_KEY_GOTHIC_28_BOLD
#define SPO2_LABEL_FONT      FONT_KEY_GOTHIC_18_BOLD
#define SPO2_VALUE_RECT_DY   6
#define SPO2_MESSAGE_RECT_DY 7
#define SPO2_LABEL_RECT_DY   41
#define SPO2_VALUE_RECT_H    32
#define SPO2_LABEL_RECT_H    24
#define SPO2_CONTENT_H       140
#else
#define SPO2_VALUE_FONT      FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM
#define SPO2_MESSAGE_FONT    FONT_KEY_GOTHIC_18_BOLD
#define SPO2_LABEL_FONT      FONT_KEY_GOTHIC_14_BOLD
#define SPO2_VALUE_RECT_DY   4
#define SPO2_MESSAGE_RECT_DY 5
#define SPO2_LABEL_RECT_DY   33
#define SPO2_VALUE_RECT_H    28
#define SPO2_LABEL_RECT_H    18
#define SPO2_CONTENT_H       128
#endif

static GPoint s_spo2_ring_outer[] = {
  {84, 48}, {116, 48}, {139, 71}, {139, 103}, {116, 126}, {84, 126}, {61, 103}, {61, 71},
};

static GPoint s_spo2_ring_inner[] = {
  {88, 57}, {112, 57}, {130, 75}, {130, 99}, {112, 117}, {88, 117}, {70, 99}, {70, 75},
};

static GPoint s_spo2_trachea[] = {
  {98, 68}, {102, 68}, {102, 82}, {108, 88}, {105, 91}, {100, 86}, {95, 91}, {92, 88}, {98, 82},
};

static GPoint s_spo2_lung_left[] = {
  {97, 92}, {97, 99}, {94, 102}, {83, 105}, {80, 102}, {80, 94}, {84, 83},
  {91, 75}, {95, 75}, {95, 82},  {88, 89},  {90, 91},  {95, 86}, {95, 90},
};

static GPoint s_spo2_lung_right[] = {
  {103, 92}, {103, 99}, {106, 102}, {117, 105}, {120, 102}, {120, 94}, {116, 83},
  {109, 75}, {105, 75}, {105, 82},  {112, 89},  {110, 91},  {105, 86}, {105, 90},
};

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

//! Turquoise octagon with lungs, then the last reading and its time, or a dash
static void prv_base_layer_update_proc(Layer *base_layer, GContext *ctx) {
  HealthSpo2SummaryCardData *data = layer_get_data(base_layer);
  const HealthData *health_data = data->health_data;
  const time_t last_updated = health_data->spo2_last_updated;
  const bool has_reading = health_data_spo2_has_recent_reading(health_data);

  const GRect *bounds = &base_layer->bounds;
  const int16_t icon_top = (bounds->size.h - SPO2_CONTENT_H) / 2;
  const GPoint icon_offset = GPoint((bounds->size.w / 2) - 100, icon_top - 48);

  const GColor bg_color = health_spo2_summary_card_get_bg_color(base_layer);
  const GColor legible = gcolor_legible_over(bg_color);
  const GColor ring_color = PBL_IF_COLOR_ELSE(GColorTiffanyBlue, legible);
  const GColor text_color = PBL_IF_COLOR_ELSE(
      gcolor_equal(legible, GColorBlack) ? GColorMidnightGreen : legible, legible);

  graphics_context_set_fill_color(ctx, ring_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_outer, PBL_ARRAY_SIZE(s_spo2_ring_outer), icon_offset);

  // Cut out the octagon and draw the lungs in the card colour and text colour
  graphics_context_set_fill_color(ctx, bg_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_inner, PBL_ARRAY_SIZE(s_spo2_ring_inner), icon_offset);

  graphics_context_set_fill_color(ctx, legible);
  prv_fill_spo2_polygon(ctx, s_spo2_trachea, PBL_ARRAY_SIZE(s_spo2_trachea), icon_offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_left, PBL_ARRAY_SIZE(s_spo2_lung_left), icon_offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_right, PBL_ARRAY_SIZE(s_spo2_lung_right), icon_offset);

  const int16_t icon_bottom = icon_top + SPO2_ICON_SIZE;
  const GRect value_rect =
      GRect(0, icon_bottom + SPO2_VALUE_RECT_DY, bounds->size.w, SPO2_VALUE_RECT_H);
  const GRect message_rect =
      GRect(0, icon_bottom + SPO2_MESSAGE_RECT_DY, bounds->size.w, SPO2_VALUE_RECT_H);
  const GRect label_rect =
      GRect(0, icon_bottom + SPO2_LABEL_RECT_DY, bounds->size.w, SPO2_LABEL_RECT_H);

  graphics_context_set_text_color(ctx, text_color);
  char value[8];
  char time_string[16];
  char line[32];
  if (has_reading) {
    snprintf(value, sizeof(value), "%" PRId32 "%%", health_data->spo2_percent);
    graphics_draw_text(ctx, value, fonts_get_system_font(SPO2_VALUE_FONT), value_rect,
                       GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
    clock_copy_time_string_timestamp(time_string, sizeof(time_string), last_updated);
    if (!health_data_spo2_is_from_yesterday(last_updated)) {
      snprintf(line, sizeof(line), pbl_i18n_get("SpO2 · %s", base_layer), time_string);
    } else {
#ifdef HEALTH_DETAIL_LARGE
      snprintf(line, sizeof(line), pbl_i18n_get("SpO2 · Yesterday %s", base_layer), time_string);
#else
      // No room for the time on the small screens; the detail shows it
      strncpy(line, pbl_i18n_get("SpO2 · Yesterday", base_layer), sizeof(line) - 1);
      line[sizeof(line) - 1] = '\0';
#endif
    }
  } else {
    graphics_draw_text(ctx, EM_DASH, fonts_get_system_font(SPO2_MESSAGE_FONT), message_rect,
                       GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
    strncpy(line, pbl_i18n_get("SpO2 · No data", base_layer), sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
  }
  graphics_draw_text(ctx, line, fonts_get_system_font(SPO2_LABEL_FONT), label_rect,
                     GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// API Functions
//

Layer *health_spo2_summary_card_create(HealthData *health_data) {
  Layer *base_layer = layer_create_with_data(GRectZero, sizeof(HealthSpo2SummaryCardData));
  HealthSpo2SummaryCardData *data = layer_get_data(base_layer);
  *data = (HealthSpo2SummaryCardData){
    .health_data = health_data,
  };
  layer_set_update_proc(base_layer, prv_base_layer_update_proc);
  return base_layer;
}

static void prv_detail_card_unload_callback(Window *window) {
  health_spo2_detail_card_destroy(window);
}

void health_spo2_summary_card_select_click_handler(Layer *layer) {
  HealthSpo2SummaryCardData *data = layer_get_data(layer);
  // Card and detail show the same reading, also if one arrived since the app was opened
  health_data_update_spo2(data->health_data);
  layer_mark_dirty(layer);
  // The detail builds its chart from today's readings; the temporary copy is not kept
  ActivitySpO2History *today = app_malloc_check(sizeof(*today));
  health_data_spo2_get_today(today);
  Window *window = health_spo2_detail_card_create(data->health_data, today);
  app_free(today);
  window_set_window_handlers(window, &(WindowHandlers){
                                       .unload = prv_detail_card_unload_callback,
                                     });
  app_window_stack_push(window, true);
}

void health_spo2_summary_card_destroy(Layer *base_layer) {
  pbl_i18n_free_all(base_layer);
  layer_destroy(base_layer);
}

GColor health_spo2_summary_card_get_bg_color(Layer *layer) {
  return system_theme_get_bg_color();
}

bool health_spo2_summary_show_select_indicator(Layer *layer) {
  return true;
}
