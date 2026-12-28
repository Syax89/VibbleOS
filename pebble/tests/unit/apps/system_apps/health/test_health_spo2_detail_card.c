/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "fake_pfs.h"
#include "test_health_app_includes.h"

#include <string.h>

#include <pbl/util/math.h>

#include <apps/normal/system/health/data.h>
#include <apps/normal/system/health/detail_card.h>
#include <apps/normal/system/health/hr_measure.h>
#include <apps/normal/system/health/spo2_chart.h>
#include <apps/normal/system/health/spo2_detail_card.h>
#include <fake_rtc.h>
#include <pebble/applib/graphics/context.h>
#include <pebble/applib/graphics/framebuffer.h>
#include <pebble/graphics/ui/layer.h>
#include <pebble/services/time.h>
#include <pebble/ui/dialogs/simple_dialog.h>

// Setup and Teardown
////////////////////////////////////

static GTextContext s_ctx;
static FrameBuffer s_fb;
static bool s_spo2_enabled = true;

GContext *graphics_context_get_current_context(void) {
  return &s_ctx.gcontext;
}

bool clock_is_24h_style(void) {
  return true;
}

bool activity_prefs_spo2_is_enabled(void) {
  return s_spo2_enabled;
}

void activity_prefs_set_spo2_enabled(bool enabled) {
  s_spo2_enabled = enabled;
}

// The measurement screen has its own code: the card only opens it from its button
void health_spo2_measure_start(HrMeasureUiCallback callback, void *context) {
}

void hr_measure_detach(void) {
}

static int s_enable_notices;
SimpleDialog *simple_dialog_create(const char *dialog_name) {
  (void)dialog_name;
  s_enable_notices++;
  return nullptr;
}

PBL_TEST_SETUP(health_spo2_detail_card) {
  framebuffer_init(&s_fb, &(GSize){PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT});
  framebuffer_clear(&s_fb);
  graphics_text_context_init(&s_ctx, &s_fb, GContextInitializationMode_App);
  s_app_state_get_graphics_context = &s_ctx.gcontext;

  fake_spi_flash_init(0 /* offset */, 0x1000000 /* length */);
  fake_pfs_mount();
  pbl_fs_format("/");
  load_resource_fixture_in_flash(RESOURCES_FIXTURE_PATH, SYSTEM_RESOURCES_FIXTURE_NAME,
                                 false /* is_next */);
  resource_init();

  TimezoneInfo tz_info = {
    .tm_zone = "UTC",
    .tm_gmtoff = 0,
  };
  time_util_update_timezone(&tz_info, 0, 0);
  fake_rtc_init(0, 100000);
  s_spo2_enabled = true;
  s_enable_notices = 0;
}

PBL_TEST_TEARDOWN(health_spo2_detail_card) {
}

// Helpers
////////////////////////////////////

static void prv_add_reading(ActivitySpO2History *history, uint8_t percent, time_t utc) {
  const uint16_t i = history->num_readings++;
  history->readings[i] = (ActivitySpO2Reading){
    .utc_sec = (uint32_t)utc,
    .percent = percent,
  };
  history->count++;
  if (history->count == 1) {
    history->min_percent = percent;
    history->max_percent = percent;
  } else {
    history->min_percent = PBL_MIN(history->min_percent, percent);
    history->max_percent = PBL_MAX(history->max_percent, percent);
  }
  history->last_percent = percent;
  history->last_utc_sec = (uint32_t)utc;
}

static void prv_render_detail(const ActivitySpO2History *history) {
  Window *window = health_spo2_detail_card_create(&(HealthData){}, history);
  pbl_test_assert(window != nullptr);
  window_set_on_screen(window, true, true);
  window_render(window, &s_ctx.gcontext);
  health_spo2_detail_card_destroy(window);
}

// Tests
////////////////////////////////////

PBL_TEST(health_spo2_detail_card, render_off) {
  s_spo2_enabled = false;
  const ActivitySpO2History history = {};
  prv_render_detail(&history);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_detail_card, off_does_not_show_a_reading) {
  pbl_test_assert(!health_spo2_detail_shows_reading(false, false, false));
  pbl_test_assert(!health_spo2_detail_shows_reading(false, true, false));
  pbl_test_assert(!health_spo2_detail_shows_reading(false, false, true));
  pbl_test_assert(health_spo2_detail_shows_reading(true, true, false));
  pbl_test_assert(health_spo2_detail_shows_reading(true, false, true));
  pbl_test_assert(!health_spo2_detail_shows_reading(true, false, false));
}

PBL_TEST(health_spo2_detail_card, render_off_matches_no_history) {
  s_spo2_enabled = false;
  const ActivitySpO2History empty = {};
  prv_render_detail(&empty);
  static uint8_t s_expected[sizeof(s_fb.buffer)];
  memcpy(s_expected, s_fb.buffer, sizeof(s_expected));

  ActivitySpO2History history = {};
  prv_add_reading(&history, 97, 100000 - 600);
  framebuffer_clear(&s_fb);
  prv_render_detail(&history);
  pbl_test_assert(memcmp(s_expected, s_fb.buffer, sizeof(s_expected)) == 0);
}

PBL_TEST(health_spo2_detail_card, render_no_data) {
  const ActivitySpO2History history = {};
  prv_render_detail(&history);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_detail_card, render_one_reading) {
  ActivitySpO2History history = {};
  prv_add_reading(&history, 97, 100000 - 600);
  prv_render_detail(&history);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_detail_card, render_chart) {
  ActivitySpO2History history = {};
  prv_add_reading(&history, 95, 100000 - 3 * PBL_SEC_PER_HOUR);
  prv_add_reading(&history, 98, 100000 - 2 * PBL_SEC_PER_HOUR);
  prv_add_reading(&history, 99, 100000 - PBL_SEC_PER_HOUR);
  prv_add_reading(&history, 96, 100000 - 5 * PBL_SEC_PER_MIN);
  prv_add_reading(&history, 97, 100000 - 600);
  prv_render_detail(&history);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_detail_card, chart_groups_hours_and_range) {
  const HealthSpo2ChartReading readings[] = {
    {.minute = 10, .percent = 95},
    {.minute = 20, .percent = 98},
    {.minute = 70, .percent = 99},
    {.minute = 125, .percent = 96},
  };
  const HealthSpo2ChartData data = {
    .readings = readings,
    .num_readings = PBL_ARRAY_SIZE(readings),
  };
  HealthSpo2Chart chart;
  health_spo2_chart_init(&chart, &data);
  pbl_test_assert_eq(chart.min_percent, 95);
  pbl_test_assert_eq(chart.max_percent, 99);
  pbl_test_assert_eq(chart.hour_min[0], 95);
  pbl_test_assert_eq(chart.hour_max[0], 98);
  pbl_test_assert_eq(chart.hour_min[1], 99);
  pbl_test_assert_eq(chart.hour_max[1], 99);
  pbl_test_assert_eq(chart.hour_min[2], 96);
  pbl_test_assert_eq(chart.hour_max[2], 96);
  pbl_test_assert_eq(chart.latest_hour, 2);
  pbl_test_assert_eq(chart.latest_percent, 96);
  pbl_test_assert(chart.lo_axis <= 95);
  pbl_test_assert(chart.hi_axis >= 99);
  pbl_test_assert(chart.hi_axis <= 100);
}

PBL_TEST(health_spo2_detail_card, chart_empty) {
  HealthSpo2Chart chart;
  health_spo2_chart_init(&chart, &(HealthSpo2ChartData){});
  pbl_test_assert_eq(chart.latest_hour, -1);
  pbl_test_assert_eq(chart.min_percent, 0);
}

#ifdef CONFIG_TOUCH
PBL_TEST(health_spo2_detail_card, touch_reaches_scroll_layer_not_page_dots) {
  const ActivitySpO2History history = {};
  Window *window = health_spo2_detail_card_create(&(HealthData){}, &history);
  window_set_on_screen(window, true, true);
  window_render(window, &s_ctx.gcontext);
  HealthDetailCard *card = (HealthDetailCard *)window;
  const GPoint point = GPoint(PBL_DISPLAY_WIDTH / 2, PBL_DISPLAY_HEIGHT / 2);
  Layer *found = layer_find_layer_containing_point(window_get_root_layer(window), &point);
  pbl_test_assert_ptr_eq(found, &card->scroll_layer.layer);
  health_spo2_detail_card_destroy(window);
}
#endif

PBL_TEST(health_spo2_detail_card, turning_on_shows_the_timing_notice) {
  s_spo2_enabled = false;
  const ActivitySpO2History history = {};
  HealthDetailCard *card =
      (HealthDetailCard *)health_spo2_detail_card_create(&(HealthData){}, &history);
  card->action.activate(card->action.context);
#ifdef CONFIG_SERVICE_HRM
  pbl_test_assert(s_spo2_enabled);
#endif
  pbl_test_assert_eq(s_enable_notices, 1);
  health_spo2_detail_card_destroy((Window *)card);
}
