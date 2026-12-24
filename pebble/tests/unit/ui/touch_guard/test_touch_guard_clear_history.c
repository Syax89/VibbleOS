/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

// The notification history's clear confirmation: by touch only the confirm icon clears, a right
// swipe still cancels, and the buttons work as before.

#include "touch_guard.h"

#include <pebble/ui/dialogs/actionable_dialog.h>

// App under test
/////////////////////

#include <apps/normal/system/notifications.c>

// Fakes
/////////////////////

static NotificationsData s_app_data;
static ActionableDialog s_dialog;
static ClickConfigProvider s_provider;
static int s_clear_count;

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

void app_actionable_dialog_push(ActionableDialog *actionable_dialog) {
  pbl_test_assert_eq(actionable_dialog->action_bar_type, DialogActionBarConfirm);
  guard_show(&actionable_dialog->dialog.window);
  guard_set_action_bar(GUARD_ICON_SELECT);
  guard_configure_clicks(s_provider, actionable_dialog);
}

void actionable_dialog_pop(ActionableDialog *actionable_dialog) {
}

void *app_state_get_user_data(void) {
  return &s_app_data;
}

void notification_storage_reset_and_init(void) {
  s_clear_count++;
}

// The history that clearing rebuilds, left empty here

void notifications_history_init(NotificationHistory *history, bool group_by_sender,
                                time_t grouping_cutoff) {
}

void notifications_history_deinit(NotificationHistory *history) {
}

void notifications_history_add_header(NotificationHistory *history,
                                      const CommonTimelineItemHeader *header) {
}

void notifications_history_add_item(NotificationHistory *history, const TimelineItem *item) {
}

NotificationGroupingRange alerts_preferences_get_notification_grouping_range(void) {
  return 0;
}

void notification_storage_iterate_strings_after(
    time_t item_cutoff, AttributeList *attr_list, size_t buffer_size,
    bool (*iter_callback)(void *data, const CommonTimelineItemHeader *header,
                          const TimelineItem *item),
    void *data) {
}

void app_exit_reason_set(AppExitReason exit_reason) {
}

void gdraw_command_image_destroy(GDrawCommandImage *image) {
}

// Tests
/////////////////////

PBL_TEST_SETUP(touch_guard_clear_history) {
  guard_setup();
  s_app_data = (NotificationsData){};
  s_clear_count = 0;
  prv_settings_clear_history_window_push(&s_app_data);
}

PBL_TEST_TEARDOWN(touch_guard_clear_history) {
  guard_teardown();
}

PBL_TEST(touch_guard_clear_history, tap_off_the_icon_neither_confirms_nor_cancels) {
  guard_tap(GUARD_BODY_TOP);
  guard_tap(GUARD_BODY);
  guard_tap(GUARD_BODY_BOTTOM);
  guard_tap(GUARD_BAR_UP);
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_clear_count, 0);
  pbl_test_assert_eq(s_guard_pops, 0);
}

PBL_TEST(touch_guard_clear_history, left_and_vertical_swipes_do_nothing) {
  guard_swipe(SwipeDirection_Left);
  guard_swipe(SwipeDirection_Up);
  guard_swipe(SwipeDirection_Down);
  pbl_test_assert_eq(s_clear_count, 0);
  pbl_test_assert_eq(s_guard_pops, 0);
}

PBL_TEST(touch_guard_clear_history, tap_on_the_confirm_icon_clears) {
  guard_tap(GUARD_BAR_SELECT);
  pbl_test_assert_eq(s_clear_count, 1);
}

PBL_TEST(touch_guard_clear_history, right_swipe_cancels) {
  // The dialog leaves BACK alone, so the bridge pops it, as the button does
  guard_swipe(SwipeDirection_Right);
  pbl_test_assert_eq(s_guard_pops, 1);
  pbl_test_assert_eq(s_clear_count, 0);
}

PBL_TEST(touch_guard_clear_history, select_button_clears) {
  guard_press(BUTTON_ID_SELECT);
  pbl_test_assert_eq(s_clear_count, 1);
}
