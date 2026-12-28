/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "fake_pfs.h"
#include "test_health_app_includes.h"

#include <apps/normal/system/health/data.h>
#include <apps/normal/system/health/spo2_detail_card.h>
#include <apps/normal/system/health/spo2_summary_card.h>
#include <fake_rtc.h>
#include <pebble/applib/graphics/context.h>
#include <pebble/applib/graphics/framebuffer.h>
#include <pebble/services/activity/activity_spo2_history.h>
#include <pebble/services/time.h>

// Setup and Teardown
////////////////////////////////////

static GTextContext s_ctx;
static FrameBuffer s_fb;

GContext *graphics_context_get_current_context(void) {
  return &s_ctx.gcontext;
}

bool clock_is_24h_style(void) {
  return false;
}

bool activity_prefs_spo2_is_enabled(void) {
  return true;
}

// As in the activity service, both come from the history stored on the watch
bool activity_get_spo2_last(ActivitySpO2Reading *last) {
  return activity_spo2_history_get_last(last);
}

bool activity_get_spo2_today(ActivitySpO2History *history) {
  return activity_spo2_history_get(history, pbl_realtime());
}

PBL_TEST_SETUP(health_spo2_summary_card) {
  // Setup graphics context
  framebuffer_init(&s_fb, &(GSize){PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT});
  framebuffer_clear(&s_fb);
  graphics_text_context_init(&s_ctx, &s_fb, GContextInitializationMode_App);
  s_app_state_get_graphics_context = &s_ctx.gcontext;

  // Setup resources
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
}

PBL_TEST_TEARDOWN(health_spo2_summary_card) {
}

// Helpers
//////////////////////

static void prv_render(HealthData *health_data) {
  Window window;
  window_init(&window, "SpO2");
  window_set_background_color(&window, GColorWhite);
  Layer *card = health_spo2_summary_card_create(health_data);
  layer_set_frame(card, &window.layer.frame);
  layer_add_child(&window.layer, card);
  window_set_on_screen(&window, true, true);
  window_render(&window, &s_ctx.gcontext);
  health_spo2_summary_card_destroy(card);
}

static void prv_render_detail(HealthData *health_data) {
  ActivitySpO2History today;
  health_data_spo2_get_today(&today);
  Window *window = health_spo2_detail_card_create(health_data, &today);
  window_set_on_screen(window, true, true);
  window_render(window, &s_ctx.gcontext);
  health_spo2_detail_card_destroy(window);
}

//! 1970-01-02 23:40 UTC, and half an hour later, on the next day
static const time_t s_late_evening = 2 * PBL_SEC_PER_DAY - 20 * PBL_SEC_PER_MIN;
static const time_t s_past_midnight = 2 * PBL_SEC_PER_DAY + 10 * PBL_SEC_PER_MIN;

// Tests
//////////////////////

PBL_TEST(health_spo2_summary_card, render_reading) {
  prv_render(&(HealthData){.spo2_percent = 97, .spo2_last_updated = 100000 - 600});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_summary_card, render_no_data) {
  prv_render(&(HealthData){});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

//! A reading a day old is not shown as current
PBL_TEST(health_spo2_summary_card, render_old_reading) {
  prv_render(&(HealthData){.spo2_percent = 97, .spo2_last_updated = 100000 - PBL_SEC_PER_DAY});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

//! After a reboot nothing is left in memory: the card reads the stored history
PBL_TEST(health_spo2_summary_card, reading_after_reboot) {
  pbl_realtime_set(s_late_evening);
  pbl_test_assert(
      activity_spo2_history_record(97, s_late_evening - 600, s_late_evening - 630));

  HealthData health_data = {};
  health_data_update_spo2(&health_data);
  pbl_test_assert_eq(health_data.spo2_percent, 97);
  pbl_test_assert_eq(health_data.spo2_last_updated, s_late_evening - 600);
  pbl_test_assert(health_data_spo2_has_recent_reading(&health_data));
  pbl_test_assert(!health_data_spo2_is_from_yesterday(health_data.spo2_last_updated));
}

PBL_TEST(health_spo2_summary_card, reading_after_midnight) {
  pbl_realtime_set(s_late_evening);
  pbl_test_assert(activity_spo2_history_record(97, s_late_evening, s_late_evening - 30));
  pbl_realtime_set(s_past_midnight);

  HealthData health_data = {};
  health_data_update_spo2(&health_data);
  pbl_test_assert_eq(health_data.spo2_percent, 97);
  pbl_test_assert(health_data_spo2_has_recent_reading(&health_data));
  pbl_test_assert(health_data_spo2_is_from_yesterday(health_data.spo2_last_updated));

  // A whole day later it is no longer current
  pbl_realtime_set(s_late_evening + PBL_SEC_PER_DAY);
  pbl_test_assert(!health_data_spo2_has_recent_reading(&health_data));
}

PBL_TEST(health_spo2_summary_card, render_yesterday_reading) {
  pbl_realtime_set(s_late_evening);
  pbl_test_assert(activity_spo2_history_record(100, s_late_evening, s_late_evening - 30));
  pbl_realtime_set(s_past_midnight);

  HealthData health_data = {};
  health_data_update_spo2(&health_data);
  prv_render(&health_data);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_spo2_summary_card, render_yesterday_detail) {
  pbl_realtime_set(s_late_evening);
  pbl_test_assert(activity_spo2_history_record(100, s_late_evening, s_late_evening - 30));
  pbl_realtime_set(s_past_midnight);

  HealthData health_data = {};
  health_data_update_spo2(&health_data);
  prv_render_detail(&health_data);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}
