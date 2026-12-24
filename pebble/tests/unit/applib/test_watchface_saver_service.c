/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/wire/wire.h>

#include <pbl_test.h>
#include <pebble/applib/watchface_saver_service.h>
#include <pebble/applib/watchface_saver_service_private.h>
#include <pebble/shell/watchface_saver.h>

// Fake subscribers
//////////////////////////////////////////
struct pbl_wire_channel watchface_saver_chan;

static int s_subscribe_count;
static int s_unsubscribe_count;
static struct pbl_wire_subscriber *s_subscribed_subscriber;

void pbl_wire_subscribe(struct pbl_wire_subscriber *subscriber) {
  s_subscribe_count++;
  s_subscribed_subscriber = subscriber;
}

void pbl_wire_unsubscribe(struct pbl_wire_subscriber *subscriber) {
  s_unsubscribe_count++;
  pbl_test_assert_ptr_eq(subscriber, s_subscribed_subscriber);
  s_subscribed_subscriber = nullptr;
}

// State and syscall
//////////////////////////////////////////
static WatchfaceSaverServiceState s_state;
static bool s_is_active;

WatchfaceSaverServiceState *app_state_get_watchface_saver_service_state(void) {
  return &s_state;
}

bool sys_watchface_saver_is_active(void) {
  return s_is_active;
}

// Handler bookkeeping
//////////////////////////////////////////
static int s_calls;
static bool s_last_active;

static void prv_handler(bool active) {
  s_calls++;
  s_last_active = active;
}

static void prv_put_event(void) {
  pbl_test_assert(s_subscribed_subscriber);
  s_subscribed_subscriber->fn(nullptr, s_subscribed_subscriber->context);
}

PBL_TEST_SETUP(watchface_saver_service) {
  s_subscribe_count = 0;
  s_unsubscribe_count = 0;
  s_subscribed_subscriber = nullptr;
  s_is_active = false;
  s_calls = 0;
  s_last_active = false;
  watchface_saver_service_state_init(&s_state);
}

PBL_TEST(watchface_saver_service, peek) {
  pbl_test_assert(!watchface_saver_service_peek());
  s_is_active = true;
  pbl_test_assert(watchface_saver_service_peek());
}

PBL_TEST(watchface_saver_service, subscribe_calls_handler_with_the_new_state) {
  watchface_saver_service_subscribe(prv_handler);
  pbl_test_assert_eq(s_subscribe_count, 1);
  pbl_test_assert_ptr_eq(s_subscribed_subscriber->chan, &watchface_saver_chan);

  s_is_active = true;
  prv_put_event();
  pbl_test_assert_eq(s_calls, 1);
  pbl_test_assert(s_last_active);

  s_is_active = false;
  prv_put_event();
  pbl_test_assert_eq(s_calls, 2);
  pbl_test_assert(!s_last_active);
}

PBL_TEST(watchface_saver_service, unsubscribe) {
  watchface_saver_service_subscribe(prv_handler);
  watchface_saver_service_unsubscribe();
  pbl_test_assert_eq(s_unsubscribe_count, 1);
  pbl_test_assert_ptr_eq(s_subscribed_subscriber, nullptr);
  pbl_test_assert_ptr_eq(s_state.handler, nullptr);

  // Unsubscribing again does nothing
  watchface_saver_service_unsubscribe();
  pbl_test_assert_eq(s_unsubscribe_count, 1);
}

PBL_TEST(watchface_saver_service, subscribe_twice_replaces_the_handler) {
  watchface_saver_service_subscribe(prv_handler);
  watchface_saver_service_subscribe(prv_handler);
  pbl_test_assert_eq(s_subscribe_count, 2);
  pbl_test_assert_eq(s_unsubscribe_count, 1);

  s_is_active = true;
  prv_put_event();
  pbl_test_assert_eq(s_calls, 1);
}

PBL_TEST(watchface_saver_service, subscribe_null_unsubscribes) {
  watchface_saver_service_subscribe(prv_handler);
  watchface_saver_service_subscribe(nullptr);
  pbl_test_assert_eq(s_unsubscribe_count, 1);
  pbl_test_assert_ptr_eq(s_subscribed_subscriber, nullptr);
}
