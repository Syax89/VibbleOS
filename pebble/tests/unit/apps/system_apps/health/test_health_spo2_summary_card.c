/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "fake_pfs.h"
#include "test_health_app_includes.h"

#include <apps/normal/system/health/data.h>
#include <apps/normal/system/health/spo2_summary_card.h>
#include <fake_rtc.h>
#include <pebble/applib/graphics/context.h>
#include <pebble/applib/graphics/framebuffer.h>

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
