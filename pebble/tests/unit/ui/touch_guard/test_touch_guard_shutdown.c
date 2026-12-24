/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

// The shutdown confirmation: by touch only the confirm icon powers off, a right swipe still
// cancels, and the buttons work as before. Its question is one the display has room for.

#include "touch_guard.h"

#include <pbl/kernel/reboot.h>
#include <pebble/ui/dialogs/actionable_dialog.h>

// Powering off does not return on the watch, so the call is counted in its place
static int s_power_off_count;
#define pbl_power_off() ((void)s_power_off_count++)

// App under test
/////////////////////

#include <apps/normal/system/settings/system.c>

// Fakes
/////////////////////

static ActionableDialog s_dialog;
static ClickConfigProvider s_provider;
static int s_dialog_pop_count;
static PreferredContentSize s_content_size;
static const char *s_question;

PreferredContentSize system_theme_get_content_size(void) {
  return s_content_size;
}

void dialog_set_text(Dialog *dialog, const char *text) {
  s_question = text;
}

ActionableDialog *actionable_dialog_create(const char *dialog_name) {
  s_dialog = (ActionableDialog){};
  return &s_dialog;
}

Dialog *actionable_dialog_get_dialog(ActionableDialog *actionable_dialog) {
  return &actionable_dialog->dialog;
}

void actionable_dialog_set_action_bar_type(ActionableDialog *actionable_dialog,
                                           DialogActionBarType action_bar_type,
                                           ActionBarLayer *action_bar) {
  actionable_dialog->action_bar_type = action_bar_type;
}

void actionable_dialog_set_click_config_provider(ActionableDialog *actionable_dialog,
                                                 ClickConfigProvider click_config_provider) {
  s_provider = click_config_provider;
}

void actionable_dialog_push(ActionableDialog *actionable_dialog, WindowStack *window_stack) {
  // A confirm dialog carries one icon, on SELECT, and the dialog is the provider's context
  pbl_test_assert_eq(actionable_dialog->action_bar_type, DialogActionBarConfirm);
  guard_show(&actionable_dialog->dialog.window);
  guard_set_action_bar(GUARD_ICON_SELECT);
  guard_configure_clicks(s_provider, actionable_dialog);
}

void actionable_dialog_pop(ActionableDialog *actionable_dialog) {
  s_dialog_pop_count++;
}

// Tests
/////////////////////

PBL_TEST_SETUP(touch_guard_shutdown) {
  guard_setup();
  s_power_off_count = 0;
  s_dialog_pop_count = 0;
  s_content_size = PreferredContentSizeDefault;
  prv_shutdown_cb(nullptr);
}

PBL_TEST_TEARDOWN(touch_guard_shutdown) {
  guard_teardown();
}

PBL_TEST(touch_guard_shutdown, tap_off_the_icon_neither_confirms_nor_cancels) {
  guard_tap(GUARD_BODY_TOP);
  guard_tap(GUARD_BODY);
  guard_tap(GUARD_BODY_BOTTOM);
  guard_tap(GUARD_BAR_UP);
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_power_off_count, 0);
  pbl_test_assert_eq(s_dialog_pop_count + s_guard_pops, 0);
}

PBL_TEST(touch_guard_shutdown, left_and_vertical_swipes_do_nothing) {
  guard_swipe(SwipeDirection_Left);
  guard_swipe(SwipeDirection_Up);
  guard_swipe(SwipeDirection_Down);
  pbl_test_assert_eq(s_power_off_count, 0);
  pbl_test_assert_eq(s_dialog_pop_count + s_guard_pops, 0);
}

PBL_TEST(touch_guard_shutdown, tap_on_the_confirm_icon_powers_off) {
  guard_tap(GUARD_BAR_SELECT);
  pbl_test_assert_eq(s_power_off_count, 1);
}

PBL_TEST(touch_guard_shutdown, right_swipe_cancels) {
  guard_swipe(SwipeDirection_Right);
  pbl_test_assert_eq(s_dialog_pop_count + s_guard_pops, 1);
  pbl_test_assert_eq(s_power_off_count, 0);
}

PBL_TEST(touch_guard_shutdown, select_button_powers_off) {
  guard_press(BUTTON_ID_SELECT);
  pbl_test_assert_eq(s_power_off_count, 1);
}

PBL_TEST(touch_guard_shutdown, back_button_cancels) {
  guard_press(BUTTON_ID_BACK);
  pbl_test_assert_eq(s_dialog_pop_count, 1);
  pbl_test_assert_eq(s_power_off_count, 0);
}

PBL_TEST(touch_guard_shutdown, asks_the_whole_question_at_the_default_text_size) {
  pbl_test_assert_str_eq(s_question, "Do you want to shut down?");
}

PBL_TEST(touch_guard_shutdown, shortens_the_question_only_where_large_text_would_cut_it) {
  s_content_size = PreferredContentSizeDefault + 1;
  prv_shutdown_cb(nullptr);
  pbl_test_assert_str_eq(s_question, (PBL_DISPLAY_HEIGHT < 200) ? "Shut down?"
                                                                : "Do you want to shut down?");
}
