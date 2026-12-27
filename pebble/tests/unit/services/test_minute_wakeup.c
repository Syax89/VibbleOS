/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <stdint.h>

#include <fake_work.h>
#include <pbl_test.h>
#include <pebble/services/minute_wakeup.h>

static int s_calls_a;
static int s_calls_b;
static int s_calls_c;
static int s_order[8];
static int s_order_len;

static void prv_cb_a(void *data) {
  pbl_test_assert_ptr_eq(data, (void *)0x1);
  s_calls_a++;
  s_order[s_order_len++] = 1;
}

static void prv_cb_b(void *data) {
  pbl_test_assert_ptr_eq(data, (void *)0x2);
  s_calls_b++;
  s_order[s_order_len++] = 2;
}

static void prv_cb_c(void *data) {
  pbl_test_assert_ptr_eq(data, (void *)0x3);
  s_calls_c++;
  s_order[s_order_len++] = 3;
}

static int prv_timer_count(uint32_t unit_s, uint32_t every) {
  int count = 0;
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_fake_wallclock_started); i++) {
    const struct pbl_wallclock_work *w = s_fake_wallclock_started[i];
    if (w != nullptr && w->unit_ms == unit_s * 1000U && w->every == every) {
      count++;
    }
  }
  return count;
}

PBL_TEST_SETUP(minute_wakeup) {
  s_calls_a = 0;
  s_calls_b = 0;
  s_calls_c = 0;
  s_order_len = 0;
}

PBL_TEST_TEARDOWN(minute_wakeup) {
  minute_wakeup_unsubscribe(prv_cb_a, (void *)0x1);
  minute_wakeup_unsubscribe(prv_cb_b, (void *)0x2);
  minute_wakeup_unsubscribe(prv_cb_c, (void *)0x3);
  fake_wallclock_work_cleanup();
}

PBL_TEST(minute_wakeup, subscribers_share_one_timer) {
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_b, (void *)0x2));
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_c, (void *)0x3));
  pbl_test_assert_eq(prv_timer_count(60, 1), 1);

  fake_wallclock_work_advance(60, 1);
  pbl_test_assert_eq(s_calls_a, 1);
  pbl_test_assert_eq(s_calls_b, 1);
  pbl_test_assert_eq(s_calls_c, 1);
  pbl_test_assert_eq(s_order_len, 3);
  pbl_test_assert_eq(s_order[0], 1);
  pbl_test_assert_eq(s_order[1], 2);
  pbl_test_assert_eq(s_order[2], 3);

  fake_wallclock_work_advance(60, 1);
  pbl_test_assert_eq(s_calls_a, 2);
  pbl_test_assert_eq(s_calls_b, 2);
  pbl_test_assert_eq(s_calls_c, 2);
}

PBL_TEST(minute_wakeup, last_unsubscribe_stops_the_timer) {
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_b, (void *)0x2));
  pbl_test_assert(minute_wakeup_unsubscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert_eq(prv_timer_count(60, 1), 1);

  fake_wallclock_work_advance(60, 1);
  pbl_test_assert_eq(s_calls_a, 0);
  pbl_test_assert_eq(s_calls_b, 1);

  pbl_test_assert(minute_wakeup_unsubscribe(prv_cb_b, (void *)0x2));
  pbl_test_assert_eq(prv_timer_count(60, 1), 0);
  fake_wallclock_work_advance(60, 1);
  pbl_test_assert_eq(s_calls_b, 1);
}

PBL_TEST(minute_wakeup, duplicate_and_unknown_subscriptions) {
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert(minute_wakeup_subscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert_eq(prv_timer_count(60, 1), 1);

  fake_wallclock_work_advance(60, 1);
  pbl_test_assert_eq(s_calls_a, 1);

  pbl_test_assert(!minute_wakeup_unsubscribe(prv_cb_b, (void *)0x2));
  pbl_test_assert(minute_wakeup_unsubscribe(prv_cb_a, (void *)0x1));
  pbl_test_assert_eq(prv_timer_count(60, 1), 0);
}
