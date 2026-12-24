/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "fake_pfs.h"
#include "test_health_app_includes.h"

#include <pbl/util/units.h>

#include <apps/normal/system/health/data.h>
#include <apps/normal/system/health/detail_card.h>
#include <apps/normal/system/health/hr_detail_card.h>
#include <fake_rtc.h>
#include <pebble/applib/graphics/context.h>
#include <pebble/applib/graphics/framebuffer.h>

// Setup and Teardown
////////////////////////////////////

static GTextContext s_ctx;
static FrameBuffer s_fb;
static bool s_clock_24h;
static bool s_hrm_enabled;
static bool s_spo2_enabled;

bool activity_prefs_heart_rate_is_enabled(void) {
  return s_hrm_enabled;
}

bool activity_prefs_spo2_is_enabled(void) {
  return s_spo2_enabled;
}

GContext *graphics_context_get_current_context(void) {
  return &s_ctx.gcontext;
}

bool clock_is_24h_style(void) {
  return s_clock_24h;
}

static uint8_t s_today_bpm[PBL_MIN_PER_DAY];
static HealthHrChartData s_today;

PBL_TEST_SETUP(health_hr_detail_card) {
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

  // Setup content indicator
  ContentIndicatorsBuffer *buffer = content_indicator_get_current_buffer();
  content_indicator_init_buffer(buffer);

  s_clock_24h = false;
  s_hrm_enabled = true;
  s_spo2_enabled = false;
  memset(s_today_bpm, 0, sizeof(s_today_bpm));
  s_today = (HealthHrChartData){};
}

PBL_TEST_TEARDOWN(health_hr_detail_card) {
}

// Helpers
//////////////////////

static Window *prv_create_card_and_render(HealthData *health_data) {
  Window *window = (Window *)health_hr_detail_card_create(health_data, &s_today);
  window_set_on_screen(window, true, true);
  window_render(window, &s_ctx.gcontext);
  return window;
}

static void prv_show_zones(HealthDetailCard *card) {
  // Page down once, as the down button would
  scroll_layer_set_content_offset(&card->scroll_layer, GPoint(0, -PBL_DISPLAY_HEIGHT), false);
  window_render(&card->window, &s_ctx.gcontext);
}

// Asleep until 7:00, a workout at 9:00 and readings every 10 minutes after; it is now 14:30
static void prv_fill_today_bpm(void) {
  for (int m = 3; m < 14 * 60 + 30; m += 10) {
    s_today_bpm[m] = ((m < 7 * 60) ? 54 : 72) + ((m * 37) % 7);
  }
  for (int m = 9 * 60; m < 9 * 60 + 40; m++) {
    s_today_bpm[m] = 100 + ((m - 9 * 60) * 3) / 2;
  }
  s_today = (HealthHrChartData){
    .minute_bpm = s_today_bpm,
    .num_minutes = 14 * 60 + 30,
  };
}

// Tests
//////////////////////

PBL_TEST(health_hr_detail_card, render_no_data) {
  prv_create_card_and_render(&(HealthData){});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_zones) {
  HealthData health_data = {
    .hr_zone1_minutes = 21,
    .hr_zone2_minutes = 13,
    .hr_zone3_minutes = 6,
  };

  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&health_data);
  prv_show_zones(card);

  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_zones2) {
  HealthData health_data = {
    .hr_zone1_minutes = 30,
    .hr_zone2_minutes = 35,
    .hr_zone3_minutes = 40,
  };

  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&health_data);
  prv_show_zones(card);

  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_chart) {
  HealthData health_data = {
    .hr_zone1_minutes = 21,
    .hr_zone2_minutes = 13,
    .hr_zone3_minutes = 6,
  };
  prv_fill_today_bpm();
  prv_create_card_and_render(&health_data);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_chart_then_zones) {
  HealthData health_data = {
    .hr_zone1_minutes = 21,
    .hr_zone2_minutes = 13,
    .hr_zone3_minutes = 6,
  };
  prv_fill_today_bpm();
  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&health_data);
  prv_show_zones(card);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_chart_24h) {
  s_clock_24h = true;
  prv_fill_today_bpm();
  prv_create_card_and_render(&(HealthData){});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_chart_just_after_midnight) {
  // A few readings within a couple of BPM of each other, so the axis is widened around them
  s_today_bpm[3] = 72;
  s_today_bpm[13] = 74;
  s_today_bpm[23] = 73;
  s_today = (HealthHrChartData){
    .minute_bpm = s_today_bpm,
    .num_minutes = 25,
  };
  prv_create_card_and_render(&(HealthData){});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_no_data_zones) {
  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&(HealthData){});
  prv_show_zones(card);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_zero_zones) {
  // Readings but no time in any zone: each is a measured zero
  prv_fill_today_bpm();
  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&(HealthData){});
  prv_show_zones(card);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

//! The blood oxygen page is the last one, after the zones
static void prv_show_spo2(HealthDetailCard *card) {
  scroll_layer_set_content_offset(&card->scroll_layer, GPoint(0, -2 * PBL_DISPLAY_HEIGHT), false);
  window_render(&card->window, &s_ctx.gcontext);
}

PBL_TEST(health_hr_detail_card, render_spo2) {
  s_spo2_enabled = true;
  fake_rtc_init(0, 100000);
  HealthData health_data = {
    .spo2_percent = 97,
    .spo2_last_updated = 100000 - 600,
  };
  prv_show_spo2((HealthDetailCard *)prv_create_card_and_render(&health_data));
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_spo2_no_data) {
  s_spo2_enabled = true;
  prv_show_spo2((HealthDetailCard *)prv_create_card_and_render(&(HealthData){}));
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_spo2_off) {
  prv_show_spo2((HealthDetailCard *)prv_create_card_and_render(&(HealthData){}));
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_tracking_off) {
  s_hrm_enabled = false;
  prv_create_card_and_render(&(HealthData){});
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}

PBL_TEST(health_hr_detail_card, render_tracking_off_zones) {
  s_hrm_enabled = false;
  HealthDetailCard *card = (HealthDetailCard *)prv_create_card_and_render(&(HealthData){});
  prv_show_zones(card);
  pbl_test_check(gbitmap_pbi_eq(&s_ctx.gcontext.dest_bitmap, TEST_PBI_FILE));
}
