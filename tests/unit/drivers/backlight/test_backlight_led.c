/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>

#include <pbl/drivers/backlight/led.h>
#include <pbl/drivers/led/driver.h>

#include <fake_mutex.h>
#include <pbl_test.h>

static int s_sets;
static uint8_t s_brightness;
static uint32_t s_color;
static int s_ret;

static int prv_set(const struct pbl_led *led, uint8_t brightness, uint32_t rgb_color) {
  pbl_mutex_assert_held(&led->state->lock, true);
  s_sets++;
  s_brightness = brightness;
  s_color = rgb_color;
  return s_ret;
}

static const struct pbl_led_ops s_ops = {
  .set = prv_set,
};

PBL_LED_STATE_DEFINE(s_led);
static const struct pbl_led s_led = PBL_LED_INIT(s_led, "led", nullptr, nullptr, &s_ops);

PBL_BACKLIGHT_LED_DEFINE(s_bl, "bl", &s_led);

PBL_TEST_SETUP(backlight_led) {
  s_led_device_state = (struct pbl_device_state){0};
  s_bl_device_state = (struct pbl_device_state){0};
  s_bl_backlight_state.brightness = 0;
  s_bl_backlight_state.color = BACKLIGHT_COLOR_WARM_WHITE;
  s_sets = 0;
  s_brightness = 0;
  s_color = 0;
  s_ret = 0;
}

PBL_TEST_TEARDOWN(backlight_led) {
  fake_mutex_reset(true);
}

PBL_TEST(backlight_led, set_color_unchanged_skips_led) {
  pbl_test_assert_eq(pbl_device_init(&s_led.dev), 0);
  pbl_test_assert_eq(pbl_device_init(&s_bl.dev), 0);
  pbl_test_assert_eq(pbl_backlight_set_brightness(&s_bl, 100), 0);
  pbl_test_assert_eq(s_sets, 1);
  pbl_test_assert_eq(s_brightness, PBL_LED_BRIGHTNESS_MAX);
  pbl_test_assert_eq(s_color, BACKLIGHT_COLOR_WARM_WHITE);

  s_sets = 0;
  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, BACKLIGHT_COLOR_WARM_WHITE), 0);
  pbl_test_assert_eq(s_sets, 0);
}

PBL_TEST(backlight_led, set_color_changed_writes_led) {
  pbl_test_assert_eq(pbl_device_init(&s_led.dev), 0);
  pbl_test_assert_eq(pbl_device_init(&s_bl.dev), 0);
  pbl_test_assert_eq(pbl_backlight_set_brightness(&s_bl, 100), 0);
  s_sets = 0;

  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, 0x123456), 0);
  pbl_test_assert_eq(s_sets, 1);
  pbl_test_assert_eq(s_brightness, PBL_LED_BRIGHTNESS_MAX);
  pbl_test_assert_eq(s_color, 0x123456);
  pbl_test_assert_eq(pbl_backlight_get_color(&s_bl), 0x123456);
}

PBL_TEST(backlight_led, brightness_change_writes_color_once) {
  pbl_test_assert_eq(pbl_device_init(&s_led.dev), 0);
  pbl_test_assert_eq(pbl_device_init(&s_bl.dev), 0);
  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, 0x123456), 0);
  pbl_test_assert_eq(s_sets, 1);
  pbl_test_assert_eq(s_brightness, 0);
  s_sets = 0;

  pbl_test_assert_eq(pbl_backlight_set_brightness(&s_bl, 100), 0);
  pbl_test_assert_eq(s_sets, 1);
  pbl_test_assert_eq(s_brightness, PBL_LED_BRIGHTNESS_MAX);
  pbl_test_assert_eq(s_color, 0x123456);

  // The light service applies the current color after every brightness change.
  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, 0x123456), 0);
  pbl_test_assert_eq(s_sets, 1);
}

PBL_TEST(backlight_led, failed_color_change_retries) {
  pbl_test_assert_eq(pbl_device_init(&s_led.dev), 0);
  pbl_test_assert_eq(pbl_device_init(&s_bl.dev), 0);
  pbl_test_assert_eq(pbl_backlight_set_brightness(&s_bl, 100), 0);
  s_sets = 0;

  s_ret = -EIO;
  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, 0x123456), -EIO);
  pbl_test_assert_eq(pbl_backlight_get_color(&s_bl), BACKLIGHT_COLOR_WARM_WHITE);

  s_ret = 0;
  pbl_test_assert_eq(pbl_backlight_set_color(&s_bl, 0x123456), 0);
  pbl_test_assert_eq(s_sets, 2);
  pbl_test_assert_eq(pbl_backlight_get_color(&s_bl), 0x123456);
}
