/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

// The app fetch screen: while the app downloads no touch cancels it, though the buttons still do.
// Once it is over, touch and buttons close the screen as before. Also what it says when it fails.

#include "touch_guard.h"

#include <stdlib.h>

#include <pbl/util/size.h>
#include <pebble/apps/system/timeline/peek_layer.h>

// App under test
/////////////////////

#include <apps/normal/system/app_fetch_ui.c>

// Fakes
/////////////////////

static void *s_user_data;
static int s_cancel_count;
static int s_close_count;
static bool s_previous_error;
static const char *s_failure_message;

void progress_window_set_result_failure(ProgressWindow *window, uint32_t timeline_res,
                                        const char *message, uint32_t delay) {
  s_failure_message = message;
}

void app_state_set_user_data(void *data) {
  s_user_data = data;
}

void *app_state_get_user_data(void) {
  return s_user_data;
}

void *app_zalloc(size_t size) {
  return calloc(1, size);
}

const void *process_manager_get_current_process_args(void) {
  AppFetchUIArgs *args = calloc(1, sizeof(AppFetchUIArgs));
  args->app_id = 1;
  return args;
}

bool app_install_get_entry_for_install_id(AppInstallId install_id, AppInstallEntry *entry) {
  *entry = (AppInstallEntry){.install_id = install_id};
  return true;
}

AppFetchError app_fetch_get_previous_error(void) {
  return (AppFetchError){
    .id = s_previous_error ? 1 : INSTALL_ID_INVALID,
    .error = s_previous_error ? AppFetchResultGeneralFailure : AppFetchResultSuccess,
  };
}

void app_fetch_cancel(AppInstallId install_id) {
  s_cancel_count++;
}

void window_set_click_config_provider(Window *window, ClickConfigProvider click_config_provider) {
  guard_show(window);
  guard_configure_clicks(click_config_provider, window);
}

Window *app_window_stack_pop(bool animated) {
  s_close_count++;
  return nullptr;
}

// The rest of the screen's surroundings, which these tests do not look at

bool app_install_entry_has_worker(const AppInstallEntry *entry) {
  return false;
}

void worker_manager_set_default_install_id(AppInstallId id) {
}

const CompositorTransition *compositor_dot_transition_app_fetch_get(void) {
  return nullptr;
}

// Helpers
/////////////////////

static void prv_fetch_event(AppFetchEventType type, uint8_t value) {
  prv_app_fetch_event_handler((void *)(uintptr_t)(type | (value << 8)), nullptr);
}

static void prv_touch_everywhere(void) {
  guard_tap(GUARD_BODY_TOP);
  guard_tap(GUARD_BODY);
  guard_tap(GUARD_BODY_BOTTOM);
  guard_tap(GUARD_BAR_UP);
  guard_tap(GUARD_BAR_SELECT);
  guard_tap(GUARD_BAR_DOWN);
  guard_swipe_every_direction();
}

// Tests
/////////////////////

PBL_TEST_SETUP(touch_guard_app_fetch) {
  guard_setup();
  s_cancel_count = 0;
  s_close_count = 0;
  s_previous_error = false;
}

PBL_TEST_TEARDOWN(touch_guard_app_fetch) {
  guard_teardown();
}

PBL_TEST(touch_guard_app_fetch, touch_does_not_cancel_the_download) {
  handle_init();
  prv_fetch_event(AppFetchEventTypeStart, 0);
  prv_fetch_event(AppFetchEventTypeProgress, 50);
  prv_touch_everywhere();
  pbl_test_assert_eq(s_cancel_count, 0);
  pbl_test_assert_eq(s_close_count + s_guard_pops, 0);
}

PBL_TEST(touch_guard_app_fetch, buttons_cancel_the_download) {
  handle_init();
  guard_press(BUTTON_ID_UP);
  guard_press(BUTTON_ID_SELECT);
  guard_press(BUTTON_ID_BACK);
  pbl_test_assert_eq(s_cancel_count, 3);
}

static void prv_check_screen_closes_as_before(void) {
  guard_tap(GUARD_BODY);
  pbl_test_assert_eq(s_close_count, 1);
  guard_swipe(SwipeDirection_Left);
  pbl_test_assert_eq(s_close_count, 2);
  // BACK is not overridden here, so the bridge pops the window itself
  guard_swipe(SwipeDirection_Right);
  pbl_test_assert_eq(s_guard_pops, 1);
  guard_press(BUTTON_ID_SELECT);
  guard_press(BUTTON_ID_BACK);
  pbl_test_assert_eq(s_close_count, 4);
  pbl_test_assert_eq(s_cancel_count, 0);
}

PBL_TEST(touch_guard_app_fetch, closes_as_before_once_downloaded) {
  handle_init();
  prv_fetch_event(AppFetchEventTypeFinish, 0);
  prv_check_screen_closes_as_before();
}

PBL_TEST(touch_guard_app_fetch, closes_as_before_once_failed) {
  handle_init();
  prv_fetch_event(AppFetchEventTypeError, AppFetchResultTimeoutError);
  prv_check_screen_closes_as_before();
}

PBL_TEST(touch_guard_app_fetch, closes_as_before_on_an_earlier_failure) {
  s_previous_error = true;
  handle_init();
  prv_check_screen_closes_as_before();
}

PBL_TEST(touch_guard_app_fetch, names_the_cause_and_what_to_do) {
  static const struct {
    AppFetchResult result;
    const char *message;
  } s_cases[] = {
    {AppFetchResultTimeoutError, "No phone reply\nCheck phone"},
    {AppFetchResultPhoneBusy, "Phone busy\nTry later"},
    {AppFetchResultUUIDInvalid, "App not found\nCheck phone"},
    {AppFetchResultPutBytesFailure, "Transfer failed\nTry again"},
    {AppFetchResultNoData, "Offline\nCheck network"},
    {AppFetchResultNoBluetooth, "Disconnected\nCheck Bluetooth"},
    {AppFetchResultIncompatibleJSFailure, "Incompatible JS\nCheck app"},
    {AppFetchResultGeneralFailure, "Install failed\nTry again"},
  };
  handle_init();
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_cases); i++) {
    prv_fetch_event(AppFetchEventTypeError, s_cases[i].result);
    pbl_test_assert_str_eq(s_failure_message, s_cases[i].message);
    // A longer message is cut off
    pbl_test_assert(strlen(s_failure_message) < MAX_PEEK_LAYER_TEXT_LEN);
  }
}
