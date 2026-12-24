/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include <apps/common/popups/notifications/notification_shake.h>

#include <pbl_test.h>

static NotificationShake s_shake;

PBL_TEST_SETUP(notification_shake) {
  notification_shake_arm(&s_shake, 1000);
}

PBL_TEST_TEARDOWN(notification_shake) {
}

#define ARMED (1000 + NOTIFICATION_SHAKE_ARM_DELAY_MS)

PBL_TEST(notification_shake, two_shakes_close) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, true));
  pbl_test_check(notification_shake_detected(&s_shake, ARMED + 400, true));
}

PBL_TEST(notification_shake, one_bump_does_not_close) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 10, true));
}

PBL_TEST(notification_shake, wrist_raise_right_after_showing_is_ignored) {
  pbl_test_check(!notification_shake_detected(&s_shake, 1100, true));
  pbl_test_check(!notification_shake_detected(&s_shake, 1600, true));
  // Neither of them counts as the first of a pair
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, true));
}

PBL_TEST(notification_shake, one_movement_reported_twice_does_not_close) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, true));
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 50, true));
}

PBL_TEST(notification_shake, shakes_far_apart_do_not_close) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, true));
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 5000, true));
  pbl_test_check(notification_shake_detected(&s_shake, ARMED + 5500, true));
}

PBL_TEST(notification_shake, new_notification_starts_over) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, true));
  notification_shake_arm(&s_shake, ARMED + 100);
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 300, true));
}

PBL_TEST(notification_shake, movement_that_lights_the_screen_does_not_count) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, false));
  // The screen is lit now, so the first movement was to look: two more are needed
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 400, true));
  pbl_test_check(notification_shake_detected(&s_shake, ARMED + 800, true));
}

PBL_TEST(notification_shake, lighting_movement_reported_twice_does_not_count) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, false));
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 50, true));
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED + 400, true));
  pbl_test_check(notification_shake_detected(&s_shake, ARMED + 800, true));
}

PBL_TEST(notification_shake, two_shakes_close_when_the_light_stays_off) {
  pbl_test_check(!notification_shake_detected(&s_shake, ARMED, false));
  pbl_test_check(notification_shake_detected(&s_shake, ARMED + 400, false));
}
