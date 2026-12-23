/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

// The call popup, incoming and in progress: only a tap on a visible action-bar icon acts. The rest
// of the screen and every swipe do nothing, and the buttons work as before.

#include "touch_guard.h"

#include <stdlib.h>

// App under test
/////////////////////

#include <apps/common/popups/phone_ui.c>

// Fakes
/////////////////////

static int s_answer_count;
static int s_decline_count;
static int s_window_remove_count;
static int s_reply_lookup_count;
static bool s_can_reply;
static bool s_tracks_ongoing_call;
static uint8_t s_icon_mask;
static TimelineItemAction s_reply_action;

bool phone_call_answer(void) {
  s_answer_count++;
  return s_tracks_ongoing_call;
}

void phone_call_decline(void) {
  s_decline_count++;
}

bool window_stack_remove(Window *window, bool animated) {
  s_window_remove_count++;
  return true;
}

void modal_window_push(Window *window, ModalPriority priority, bool animated) {
  guard_show(window);
}

void action_bar_layer_add_to_window(ActionBarLayer *action_bar, Window *window) {
  guard_set_action_bar(s_icon_mask);
}

void action_bar_layer_set_icon(ActionBarLayer *action_bar, ButtonId button_id,
                               const GBitmap *icon) {
  const uint8_t bit = 1 << (button_id - BUTTON_ID_UP);
  s_icon_mask = icon ? (s_icon_mask | bit) : (s_icon_mask & ~bit);
  guard_set_action_bar(s_icon_mask);
}

void action_bar_layer_clear_icon(ActionBarLayer *action_bar, ButtonId button_id) {
  action_bar_layer_set_icon(action_bar, button_id, nullptr);
}

void action_bar_layer_set_click_config_provider(ActionBarLayer *action_bar,
                                                ClickConfigProvider click_config_provider) {
  guard_configure_clicks(click_config_provider, action_bar);
}

iOSNotifPrefs *ios_notif_pref_db_get_prefs(const uint8_t *app_id, int length) {
  static iOSNotifPrefs s_prefs;
  return s_can_reply ? &s_prefs : nullptr;
}

TimelineItem *timeline_item_create_with_attributes(time_t timestamp, uint16_t duration,
                                                   TimelineItemType type, LayoutId layout,
                                                   AttributeList *attr_list,
                                                   TimelineItemActionGroup *action_group) {
  return calloc(1, sizeof(TimelineItem));
}

TimelineItemAction *timeline_item_find_reply_action(const TimelineItem *item) {
  s_reply_lookup_count++;
  s_reply_action.type = TimelineItemActionTypeResponse;
  return &s_reply_action;
}

// The rest of the popup's surroundings, which these tests do not look at

void window_init(Window *window, const char *debug_name) {
  *window = (Window){};
}

void window_deinit(Window *window) {
}

void window_set_status_bar_icon(Window *window, const GBitmap *icon) {
}

void window_set_window_handlers(Window *window, const WindowHandlers *handlers) {
}

bool launcher_popups_are_blocked(void) {
  return false;
}

void action_bar_layer_init(ActionBarLayer *action_bar) {
  *action_bar = (ActionBarLayer){};
}

void action_bar_layer_deinit(ActionBarLayer *action_bar) {
}

GRect action_bar_layer_preferred_inset_bounds(GRect bounds) {
  return bounds;
}

int16_t action_bar_layer_get_content_origin_x(void) {
  return 0;
}

void text_layer_init_with_parameters(TextLayer *text_layer, const GRect *frame, const char *text,
                                     GFont font, GColor text_color, GColor back_color,
                                     GTextAlignment text_align, GTextOverflowMode overflow_mode) {
  *text_layer = (TextLayer){};
  layer_init(&text_layer->layer, frame);
}

void text_layer_deinit(TextLayer *text_layer) {
}

void text_layer_set_text(TextLayer *text_layer, const char *text) {
}

void text_layer_set_font(TextLayer *text_layer, GFont font) {
}

void text_layer_set_overflow_mode(TextLayer *text_layer, GTextOverflowMode line_mode) {
}

void gbitmap_deinit(GBitmap *bitmap) {
}

KinoReel *kino_reel_unfold_create(KinoReel *from_reel, bool take_ownership, GRect screen_frame,
                                  int32_t angle, int num_delay_groups, Fixed_S32_16 group_delay) {
  return nullptr;
}

KinoReel *kino_reel_morph_square_create(KinoReel *from_reel, bool take_ownership) {
  return nullptr;
}

void kino_reel_transform_set_from_frame(KinoReel *reel, GRect from) {
}

void kino_reel_transform_set_to_frame(KinoReel *reel, GRect to) {
}

void kino_reel_transform_set_to_reel(KinoReel *reel, KinoReel *to_reel, bool take_ownership) {
}

void kino_reel_transform_set_transform_duration(KinoReel *reel, uint32_t duration) {
}

void kino_reel_scale_segmented_set_deflate_effect(KinoReel *reel, int16_t expand) {
}

unsigned int vibe_score_get_duration_ms(VibeScore *score) {
  return 0;
}

unsigned int vibe_score_get_repeat_delay_ms(VibeScore *score) {
  return 0;
}

void pp_request_audio_routes(void) {
}

bool phone_audio_available(void) {
  return false;
}

void phone_audio_detach(void) {
}

bool phone_audio_attach(Window *window) {
  return false;
}

void phone_audio_update(void) {
}

void phone_audio_open(ClickRecognizerRef recognizer, void *context) {
}

GContext *system_ui_get_graphics_context(void) {
  return nullptr;
}

// Helpers
/////////////////////

static PebblePhoneCaller s_caller = {.number = "+15550100"};

static void prv_incoming_call(bool can_reply) {
  s_can_reply = can_reply;
  phone_ui_handle_incoming_call(&s_caller, s_tracks_ongoing_call, PhoneCallSource_PP);
}

static void prv_touch_off_the_icons(void) {
  guard_tap(GUARD_BODY_TOP);
  guard_tap(GUARD_BODY);
  guard_tap(GUARD_BODY_BOTTOM);
  guard_swipe_every_direction();
}

static void prv_assert_nothing_happened(void) {
  pbl_test_assert_eq(s_answer_count, 0);
  pbl_test_assert_eq(s_decline_count, 0);
  pbl_test_assert_eq(s_reply_lookup_count, s_can_reply ? 1 : 0);
  pbl_test_assert_eq(s_window_remove_count + s_guard_pops, 0);
}

// Tests
/////////////////////

PBL_TEST_SETUP(touch_guard_phone_ui) {
  guard_setup();
  s_answer_count = 0;
  s_decline_count = 0;
  s_window_remove_count = 0;
  s_reply_lookup_count = 0;
  s_can_reply = false;
  s_tracks_ongoing_call = true;
  s_icon_mask = 0;
}

PBL_TEST_TEARDOWN(touch_guard_phone_ui) {
  phone_ui_handle_call_hide();
  guard_teardown();
}

PBL_TEST(touch_guard_phone_ui, incoming_call_ignores_body_and_swipes) {
  prv_incoming_call(false);
  prv_touch_off_the_icons();
  // No SMS reply, so no icon on SELECT
  guard_tap(GUARD_BAR_SELECT);
  prv_assert_nothing_happened();
}

PBL_TEST(touch_guard_phone_ui, incoming_call_with_reply_ignores_body_and_swipes) {
  prv_incoming_call(true);
  prv_touch_off_the_icons();
  prv_assert_nothing_happened();
}

PBL_TEST(touch_guard_phone_ui, tap_on_answer_icon_answers) {
  prv_incoming_call(false);
  guard_tap(GUARD_BAR_UP);
  pbl_test_assert_eq(s_answer_count, 1);
  pbl_test_assert_eq(s_decline_count, 0);
}

PBL_TEST(touch_guard_phone_ui, tap_on_decline_icon_declines) {
  prv_incoming_call(false);
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_decline_count, 1);
  pbl_test_assert_eq(s_answer_count, 0);
}

PBL_TEST(touch_guard_phone_ui, tap_on_sms_icon_replies) {
  prv_incoming_call(true);
  guard_tap(GUARD_BAR_SELECT);
  // Replying declines the call, then looks up the reply action again
  pbl_test_assert_eq(s_decline_count, 1);
  pbl_test_assert_eq(s_reply_lookup_count, 2);
  pbl_test_assert_eq(s_answer_count, 0);
}

PBL_TEST(touch_guard_phone_ui, answered_call_ignores_body_and_swipes) {
  prv_incoming_call(false);
  guard_tap(GUARD_BAR_UP);
  s_answer_count = 0;
  prv_touch_off_the_icons();
  // Only the end-call icon is left
  guard_tap(GUARD_BAR_UP);
  guard_tap(GUARD_BAR_SELECT);
  prv_assert_nothing_happened();
}

PBL_TEST(touch_guard_phone_ui, answered_call_hangs_up_on_the_x_icon) {
  prv_incoming_call(false);
  guard_tap(GUARD_BAR_UP);
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_decline_count, 1);
}

PBL_TEST(touch_guard_phone_ui, call_started_elsewhere_keeps_the_guard) {
  prv_incoming_call(false);
  phone_ui_handle_call_start(true);
  prv_touch_off_the_icons();
  prv_assert_nothing_happened();
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_decline_count, 1);
}

PBL_TEST(touch_guard_phone_ui, outgoing_call_keeps_the_guard) {
  phone_ui_handle_outgoing_call(&s_caller, true);
  phone_ui_handle_dialing();
  prv_touch_off_the_icons();
  prv_assert_nothing_happened();
  guard_tap(GUARD_BAR_DOWN);
  pbl_test_assert_eq(s_decline_count, 1);
}

PBL_TEST(touch_guard_phone_ui, missed_call_notice_dismisses_on_right_swipe_only) {
  prv_incoming_call(false);
  phone_ui_handle_missed_call();
  guard_tap(GUARD_BODY);
  guard_swipe(SwipeDirection_Left);
  guard_swipe(SwipeDirection_Up);
  guard_swipe(SwipeDirection_Down);
  prv_assert_nothing_happened();
  guard_swipe(SwipeDirection_Right);
  pbl_test_assert_eq(s_window_remove_count, 1);
}

PBL_TEST(touch_guard_phone_ui, answer_button_still_answers) {
  prv_incoming_call(false);
  guard_press(BUTTON_ID_UP);
  pbl_test_assert_eq(s_answer_count, 1);
}

PBL_TEST(touch_guard_phone_ui, decline_and_back_buttons_still_work) {
  prv_incoming_call(false);
  guard_press(BUTTON_ID_DOWN);
  pbl_test_assert_eq(s_decline_count, 1);
  guard_press(BUTTON_ID_BACK);
  pbl_test_assert_eq(s_window_remove_count, 1);
}
