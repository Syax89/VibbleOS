/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

// Puts a window under the finger and drives it through the real recognizers and touch-nav bridge,
// for tests of windows that guard an action against stray touches. The bridge ops read the window
// flags as the app and modal tasks do, and both the bridge and the buttons reach the click handlers
// the code under test subscribes.

#pragma once

#include <pbl/kernel/time.h>

#include <pbl_test.h>
#include <pebble/graphics/ui/click.h>
#include <pebble/graphics/ui/layer.h>
#include <pebble/graphics/ui/recognizer/list.h>
#include <pebble/graphics/ui/recognizer/manager.h>
#include <pebble/graphics/ui/recognizer/swipe.h>
#include <pebble/graphics/ui/recognizer/touch_nav.h>
#include <pebble/graphics/ui/window.h>

#include <fake_rtc.h>

//! A 200x228 screen with the action bar on the right, and the points the tests touch
#define GUARD_BAR_FRAME   GRect(166, 0, 34, 228)
#define GUARD_BAR_UP      GPoint(183, 38)
#define GUARD_BAR_SELECT  GPoint(183, 114)
#define GUARD_BAR_DOWN    GPoint(183, 190)
#define GUARD_BODY        GPoint(80, 114)
#define GUARD_BODY_TOP    GPoint(80, 38)
#define GUARD_BODY_BOTTOM GPoint(80, 190)

#define GUARD_ICON_UP     (1 << 0)
#define GUARD_ICON_SELECT (1 << 1)
#define GUARD_ICON_DOWN   (1 << 2)

typedef struct GuardButton {
  ClickHandler single;
  ClickHandler raw_down;
  ClickHandler raw_up;
  void *context;
} GuardButton;

static Window *s_guard_window;
static GuardButton s_guard_buttons[NUM_BUTTONS];
//! Times the bridge popped the window itself, as it does for BACK on a window that leaves it alone
static int s_guard_pops;

static RecognizerManager s_guard_manager;
static RecognizerList s_guard_list;
static TouchNavState s_guard_state;

// Recognizer manager collaborators
////////////////////////////////////

RecognizerList *window_get_recognizer_list(Window *window) {
  return nullptr;
}

RecognizerManager *window_get_recognizer_manager(Window *window) {
  return &s_guard_manager;
}

struct Layer *window_get_root_layer(const Window *window) {
  return window ? &((Window *)window)->layer : nullptr;
}

Layer *layer_find_layer_containing_point(const Layer *node, const GPoint *point) {
  return (Layer *)node;
}

bool sys_touch_nav_enabled(void) {
  return true;
}

bool sys_touch_app_nav_active(void) {
  return false;
}

// Window flags, as window.c sets them
////////////////////////////////////

void window_set_overrides_back_button(Window *window, bool overrides_back_button) {
  window->overrides_back_button = overrides_back_button;
}

void window_set_touch_bridge_disabled(Window *window, bool disabled) {
  window->touch_bridge_disabled = disabled;
}

void window_set_touch_tap_requires_action_bar(Window *window, bool requires_action_bar) {
  window->touch_tap_requires_action_bar = requires_action_bar;
}

void window_set_touch_blocked_swipes(Window *window, uint8_t swipe_directions) {
  window->touch_blocked_swipes = swipe_directions;
}

// Click subscriptions
////////////////////////////////////

void window_single_click_subscribe(ButtonId button_id, ClickHandler handler) {
  s_guard_buttons[button_id].single = handler;
}

void window_raw_click_subscribe(ButtonId button_id, ClickHandler down_handler,
                                ClickHandler up_handler, void *context) {
  s_guard_buttons[button_id].raw_down = down_handler;
  s_guard_buttons[button_id].raw_up = up_handler;
  if (context) {
    s_guard_buttons[button_id].context = context;
  }
}

void window_set_click_context(ButtonId button_id, void *context) {
  s_guard_buttons[button_id].context = context;
}

//! Runs a click config provider afresh, as the window would
static void guard_configure_clicks(ClickConfigProvider provider, void *context) {
  for (int i = 0; i < NUM_BUTTONS; i++) {
    s_guard_buttons[i] = (GuardButton){.context = context};
  }
  provider(context);
}

//! A press and release of a physical button
static void guard_press(ButtonId button_id) {
  const GuardButton button = s_guard_buttons[button_id];
  if (button.raw_down) {
    button.raw_down(nullptr, button.context);
  }
  if (button.raw_up) {
    button.raw_up(nullptr, button.context);
  }
  if (button.single) {
    button.single(nullptr, button.context);
  }
}

// Bridge
////////////////////////////////////

static bool prv_guard_overrides_back(void *ctx) {
  return s_guard_window->overrides_back_button;
}

static bool prv_guard_tap_requires_action_bar(void *ctx) {
  return s_guard_window->touch_tap_requires_action_bar;
}

static bool prv_guard_bridge_disabled(void *ctx) {
  return s_guard_window->touch_bridge_disabled;
}

static uint8_t prv_guard_blocked_swipes(void *ctx) {
  return s_guard_window->touch_blocked_swipes;
}

static void prv_guard_pop_top(void *ctx) {
  s_guard_pops++;
}

static void prv_guard_emit_button(void *ctx, ButtonId button) {
  guard_press(button);
}

static const TouchNavOps s_guard_ops = {
  .top_overrides_back = prv_guard_overrides_back,
  .top_tap_requires_action_bar = prv_guard_tap_requires_action_bar,
  .top_bridge_disabled = prv_guard_bridge_disabled,
  .top_blocked_swipes = prv_guard_blocked_swipes,
  .pop_top = prv_guard_pop_top,
  .emit_button = prv_guard_emit_button,
};

//! Call from the test setup, before the code under test publishes its action bar
static void guard_setup(void) {
  fake_rtc_init(0, 0);
  s_guard_window = nullptr;
  s_guard_pops = 0;
  for (int i = 0; i < NUM_BUTTONS; i++) {
    s_guard_buttons[i] = (GuardButton){};
  }
  recognizer_list_init(&s_guard_list);
  recognizer_manager_init(&s_guard_manager);
  s_guard_manager.global_list = &s_guard_list;
  touch_nav_state_init(&s_guard_state, &s_guard_manager, &s_guard_ops);
}

static void guard_teardown(void) {
  touch_nav_state_deinit(&s_guard_state);
}

//! Puts the window on screen
static void guard_show(Window *window) {
  s_guard_window = window;
  s_guard_manager.window = window;
}

[[maybe_unused]] static void guard_set_action_bar(uint8_t icon_mask) {
  const GRect frame = GUARD_BAR_FRAME;
  touch_nav_set_action_bar(&s_guard_state, &frame, icon_mask);
}

static void prv_guard_dispatch(TouchEventType type, GPoint point) {
  const TouchEvent event = {.type = type, .x = point.x, .y = point.y};
  touch_nav_dispatch(&event, &s_guard_state);
  fake_rtc_increment_ticks(PBL_TICK_HZ / 50);
}

static void guard_tap(GPoint point) {
  prv_guard_dispatch(TouchEvent_Touchdown, point);
  prv_guard_dispatch(TouchEvent_Liftoff, GPointZero);
}

static void prv_guard_flick(GPoint from, GPoint to) {
  prv_guard_dispatch(TouchEvent_Touchdown, from);
  prv_guard_dispatch(TouchEvent_PositionUpdate,
                     GPoint((from.x + to.x) / 2, (from.y + to.y) / 2));
  prv_guard_dispatch(TouchEvent_PositionUpdate, to);
  prv_guard_dispatch(TouchEvent_Liftoff, GPointZero);
}

//! A flick across the body
static void guard_swipe(SwipeDirection direction) {
  switch (direction) {
    case SwipeDirection_Up:
      prv_guard_flick(GPoint(80, 190), GPoint(80, 60));
      break;
    case SwipeDirection_Down:
      prv_guard_flick(GPoint(80, 60), GPoint(80, 190));
      break;
    case SwipeDirection_Left:
      prv_guard_flick(GPoint(140, 114), GPoint(30, 114));
      break;
    case SwipeDirection_Right:
      prv_guard_flick(GPoint(30, 114), GPoint(140, 114));
      break;
    default:
      break;
  }
}

[[maybe_unused]] static void guard_swipe_every_direction(void) {
  guard_swipe(SwipeDirection_Up);
  guard_swipe(SwipeDirection_Down);
  guard_swipe(SwipeDirection_Left);
  guard_swipe(SwipeDirection_Right);
}
