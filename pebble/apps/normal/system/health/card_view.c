/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "card_view.h"

#include "activity_summary_card.h"
#include "hr_summary_card.h"
#include "sleep_summary_card.h"
#ifdef CONFIG_SERVICE_HRM
#include "spo2_summary_card.h"
#endif

#include <pbl/kernel/time.h>
#include <pbl/util/math.h>

#include <pebble/applib/app_launch_button.h>
#include <pebble/applib/app_launch_reason.h>
#include <pebble/applib/app_malloc.h>
#include <pebble/applib/touch_service.h>
#include <pebble/graphics/ui/content_indicator.h>
#include <pebble/graphics/ui/content_indicator_private.h>
#include <pebble/services/activity/activity_private.h>
#include <pebble/services/timeline/health_layout.h>
#include <pebble/shell/system_theme.h>
#include <pebble/ui/action_button.h>
#include <pebble/ui/app_window_stack.h>

#define BACK_TO_WATCHFACE (-1)

// Enum for different card types
typedef enum {
  Card_ActivitySummary,
#ifdef CONFIG_SERVICE_HRM
  Card_HrSummary,
  Card_Spo2Summary,
#endif
  Card_SleepSummary,
  CardCount
} Card;

// Main structure for card view
typedef struct HealthCardView {
  Window window;
  HealthData *health_data;
  Card current_card_index;
  Layer *card_layers[CardCount];
  Animation *slide_animation;
  Layer select_indicator_layer;
  Layer down_arrow_layer;
  Layer up_arrow_layer;
  ContentIndicator down_indicator;
  ContentIndicator up_indicator;
  GColor select_indicator_color;
  bool cycle_cards;
  bool reverse_order;
  struct pbl_wire_subscriber dark_mode_subscriber;
#ifdef CONFIG_TOUCH
  GPoint touch_start;
  GPoint touch_last;
  uint64_t touch_start_ms;
  bool touch_active;
  bool touch_moved;
#endif
} HealthCardView;

static Layer *(*s_card_view_create[CardCount])(HealthData *health_data) = {
  [Card_ActivitySummary] = health_activity_summary_card_create,
#ifdef CONFIG_SERVICE_HRM
  [Card_HrSummary] = health_hr_summary_card_create,
  [Card_Spo2Summary] = health_spo2_summary_card_create,
#endif
  [Card_SleepSummary] = health_sleep_summary_card_create,
};

static void (*s_card_view_select_click_handler[CardCount])(Layer *layer) = {
  [Card_ActivitySummary] = health_activity_summary_card_select_click_handler,
#ifdef CONFIG_SERVICE_HRM
  [Card_HrSummary] = health_hr_summary_card_select_click_handler,
  [Card_Spo2Summary] = health_spo2_summary_card_select_click_handler,
#endif
  [Card_SleepSummary] = health_sleep_summary_card_select_click_handler,
};

static GColor (*s_card_view_get_bg_color[CardCount])(Layer *layer) = {
  [Card_ActivitySummary] = health_activity_summary_card_get_bg_color,
#ifdef CONFIG_SERVICE_HRM
  [Card_HrSummary] = health_hr_summary_card_get_bg_color,
  [Card_Spo2Summary] = health_spo2_summary_card_get_bg_color,
#endif
  [Card_SleepSummary] = health_sleep_summary_card_get_bg_color,
};

static bool (*s_card_view_show_select_indicator[CardCount])(Layer *layer) = {
  [Card_ActivitySummary] = health_activity_summary_show_select_indicator,
#ifdef CONFIG_SERVICE_HRM
  [Card_HrSummary] = health_hr_summary_show_select_indicator,
  [Card_Spo2Summary] = health_spo2_summary_show_select_indicator,
#endif
  [Card_SleepSummary] = health_sleep_summary_show_select_indicator,
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Private Functions
//

//! The cards in the order the Up button goes through them. Returns how many there are.
static int prv_get_card_order(Card order[CardCount]) {
  int count = 0;
  order[count++] = Card_ActivitySummary;

#ifdef CONFIG_SERVICE_HRM
  const bool has_hrm = activity_is_hrm_present();
  const bool hr_enabled = has_hrm && activity_prefs_heart_rate_is_enabled();

  if (hr_enabled) {
    order[count++] = Card_HrSummary;
    order[count++] = Card_Spo2Summary;
    order[count++] = Card_SleepSummary;
  } else {
    order[count++] = Card_SleepSummary;
    // Oxygen stays listed while off, so it can be turned on from its card
    if (has_hrm) {
      order[count++] = Card_Spo2Summary;
      // With heart rate disabled its card comes last
      order[count++] = Card_HrSummary;
    }
  }
#else
  order[count++] = Card_SleepSummary;
#endif

  return count;
}

//! The card above or below @p current, BACK_TO_WATCHFACE below the first one and CardCount
//! above the last one
static int prv_get_next_card_idx(Card current, bool up) {
  Card order[CardCount];
  const int count = prv_get_card_order(order);

  int position = 0;
  while ((position < count - 1) && (order[position] != current)) {
    position++;
  }
  position += up ? 1 : -1;

  if (position < 0) {
    return BACK_TO_WATCHFACE;
  }
  return (position < count) ? (int)order[position] : CardCount;
}

static Card prv_get_last_card_idx(void) {
  Card last = Card_ActivitySummary;
  int next;
  while ((next = prv_get_next_card_idx(last, true)) < CardCount) {
    last = next;
  }
  return last;
}

static void prv_select_indicator_layer_update_proc(Layer *layer, GContext *ctx) {
  HealthCardView *health_card_view = window_get_user_data(layer_get_window(layer));
  action_button_draw(ctx, layer, health_card_view->select_indicator_color);
}

static void prv_refresh_select_indicator(HealthCardView *health_card_view) {
  Layer *card_layer = health_card_view->card_layers[health_card_view->current_card_index];

  const bool is_hidden =
      !s_card_view_show_select_indicator[health_card_view->current_card_index](card_layer);

  GColor card_bg_color = s_card_view_get_bg_color[health_card_view->current_card_index](card_layer);
  health_card_view->select_indicator_color = gcolor_legible_over(card_bg_color);

  layer_set_hidden(&health_card_view->select_indicator_layer, is_hidden);
}

static void prv_content_indicator_setup_direction(HealthCardView *health_card_view,
                                                  ContentIndicator *content_indicator,
                                                  Layer *indicator_layer,
                                                  ContentIndicatorDirection direction) {
  Layer *card_layer = health_card_view->card_layers[health_card_view->current_card_index];

  GColor card_bg_color = s_card_view_get_bg_color[health_card_view->current_card_index](card_layer);

  content_indicator_configure_direction(content_indicator, direction,
                                        &(ContentIndicatorConfig){
                                          .layer = indicator_layer,
                                          .colors.foreground = gcolor_legible_over(card_bg_color),
                                          .colors.background = card_bg_color,
                                        });
}

static void prv_refresh_content_indicators(HealthCardView *health_card_view) {
  prv_content_indicator_setup_direction(health_card_view, &health_card_view->up_indicator,
                                        &health_card_view->up_arrow_layer,
                                        ContentIndicatorDirectionUp);
  prv_content_indicator_setup_direction(health_card_view, &health_card_view->down_indicator,
                                        &health_card_view->down_arrow_layer,
                                        ContentIndicatorDirectionDown);

  const bool increment_available =
      prv_get_next_card_idx(health_card_view->current_card_index, true) < CardCount;
  const bool is_up_visible =
      health_card_view->cycle_cards || health_card_view->reverse_order || increment_available;
  const bool is_down_visible =
      health_card_view->cycle_cards || !health_card_view->reverse_order || increment_available;

  content_indicator_set_content_available(&health_card_view->up_indicator,
                                          ContentIndicatorDirectionUp, is_up_visible);

  content_indicator_set_content_available(&health_card_view->down_indicator,
                                          ContentIndicatorDirectionDown, is_down_visible);
}

static void prv_hide_content_indicators(HealthCardView *health_card_view) {
  content_indicator_set_content_available(&health_card_view->up_indicator,
                                          ContentIndicatorDirectionUp, false);
  content_indicator_set_content_available(&health_card_view->down_indicator,
                                          ContentIndicatorDirectionDown, false);
}

static void prv_set_window_background_color(HealthCardView *health_card_view) {
  Layer *card_layer = health_card_view->card_layers[health_card_view->current_card_index];
  window_set_background_color(
      &health_card_view->window,
      s_card_view_get_bg_color[health_card_view->current_card_index](card_layer));
}

// The heart rate card follows the system theme
static void prv_dark_mode_change_handler(void *data, void *context) {
  HealthCardView *health_card_view = context;
  if (animation_is_scheduled(health_card_view->slide_animation)) {
    // The cards are being switched, which applies the colors when done
    return;
  }
  prv_set_window_background_color(health_card_view);
  prv_refresh_select_indicator(health_card_view);
  prv_refresh_content_indicators(health_card_view);
}

#define NUM_MID_FRAMES 1

static void prv_bg_animation_update(Animation *animation, AnimationProgress normalized) {
  HealthCardView *health_card_view = animation_get_context(animation);
  const AnimationProgress bounce_back_length =
      (interpolate_moook_out_duration() * ANIMATION_NORMALIZED_MAX) /
      interpolate_moook_soft_duration(NUM_MID_FRAMES);
  if (normalized >= ANIMATION_NORMALIZED_MAX - bounce_back_length) {
    prv_set_window_background_color(health_card_view);
  }
}

static void prv_bg_animation_started_handler(Animation *animation, void *context) {
  HealthCardView *health_card_view = context;

  layer_set_hidden(health_card_view->card_layers[health_card_view->current_card_index], false);

  layer_set_hidden(&health_card_view->select_indicator_layer, true);

  prv_hide_content_indicators(health_card_view);
}

static void prv_bg_animation_stopped_handler(Animation *animation, bool finished, void *context) {
  HealthCardView *health_card_view = context;

  for (int i = 0; i < CardCount; i++) {
    if (i != health_card_view->current_card_index) {
      layer_set_hidden(health_card_view->card_layers[i], true);
    }
  }

  if (!finished) {
    prv_set_window_background_color(health_card_view);
  } else {
    prv_refresh_select_indicator(health_card_view);
    prv_refresh_content_indicators(health_card_view);
  }
}

static const AnimationImplementation prv_bg_animation_implementation = {
  .update = &prv_bg_animation_update
};

static int64_t prv_interpolate_moook_soft(int32_t normalized, int64_t from, int64_t to) {
  return interpolate_moook_soft(normalized, from, to, NUM_MID_FRAMES);
}

static Animation *prv_create_slide_animation(Layer *layer, GRect *from_frame, GRect *to_frame) {
  Animation *anim = (Animation *)property_animation_create_layer_frame(layer, from_frame, to_frame);
  animation_set_duration(anim, interpolate_moook_soft_duration(NUM_MID_FRAMES));
  animation_set_custom_interpolation(anim, prv_interpolate_moook_soft);
  return anim;
}

// Create animation
static void prv_schedule_slide_animation(HealthCardView *health_card_view, Card next_card_index,
                                         bool slide_up) {
  animation_unschedule(health_card_view->slide_animation);
  health_card_view->slide_animation = nullptr;

  GRect window_bounds = window_get_root_layer(&health_card_view->window)->bounds;

  Layer *current_card_layer = health_card_view->card_layers[health_card_view->current_card_index];
  Layer *next_card_layer = health_card_view->card_layers[next_card_index];

  GRect curr_stop = window_bounds;
  curr_stop.origin.y = slide_up ? window_bounds.size.h : -window_bounds.size.h;
  GRect next_start = window_bounds;
  next_start.origin.y = slide_up ? -window_bounds.size.h : window_bounds.size.h;

  Animation *curr_out = prv_create_slide_animation(current_card_layer, &window_bounds, &curr_stop);
  Animation *next_in = prv_create_slide_animation(next_card_layer, &next_start, &window_bounds);

  Animation *bg_anim = animation_create();
  animation_set_duration(bg_anim, interpolate_moook_soft_duration(NUM_MID_FRAMES));
  animation_set_handlers(bg_anim,
                         (AnimationHandlers){
                           .started = prv_bg_animation_started_handler,
                           .stopped = prv_bg_animation_stopped_handler,
                         },
                         health_card_view);
  animation_set_implementation(bg_anim, &prv_bg_animation_implementation);

  health_card_view->slide_animation = animation_spawn_create(curr_out, next_in, bg_anim, nullptr);
  animation_schedule(health_card_view->slide_animation);

#ifdef CONFIG_SERVICE_HRM
  if (health_card_view->current_card_index == Card_HrSummary) {
    health_hr_summary_card_set_active(health_card_view->card_layers[Card_HrSummary], false);
  }
#endif
  health_card_view->current_card_index = next_card_index;
#ifdef CONFIG_SERVICE_HRM
  if (health_card_view->current_card_index == Card_HrSummary) {
    health_hr_summary_card_set_active(health_card_view->card_layers[Card_HrSummary], true);
  }
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Callback Functions
//

// Up/Down click handler
static void prv_navigate_cards(HealthCardView *health_card_view, bool slide_up) {
  const bool increment_card = health_card_view->reverse_order ? !slide_up : slide_up;
  const int next_card_index =
      prv_get_next_card_idx(health_card_view->current_card_index, increment_card);

  if (next_card_index < 0) {
    if (health_card_view->cycle_cards) {
      prv_schedule_slide_animation(health_card_view, prv_get_last_card_idx(), slide_up);
    } else {
      app_window_stack_pop_all(true);
    }
  } else if (next_card_index >= CardCount) {
    if (health_card_view->cycle_cards) {
      prv_schedule_slide_animation(health_card_view, Card_ActivitySummary, slide_up);
    }
  } else {
    // animate the cards' positions
    prv_schedule_slide_animation(health_card_view, next_card_index, slide_up);
  }
}

static void prv_up_down_click_handler(ClickRecognizerRef recognizer, void *context) {
  HealthCardView *health_card_view = context;
  const bool slide_up = (click_recognizer_get_button_id(recognizer) == BUTTON_ID_UP);
  prv_navigate_cards(health_card_view, slide_up);
}

// Select click handler
static void prv_select_click_handler(ClickRecognizerRef recognizer, void *context) {
  HealthCardView *health_card_view = context;
  Layer *layer = health_card_view->card_layers[health_card_view->current_card_index];
  s_card_view_select_click_handler[health_card_view->current_card_index](layer);
  health_card_view_mark_dirty(health_card_view);
}

// Click config provider
static void prv_click_config_provider(void *context) {
  window_set_click_context(BUTTON_ID_UP, context);
  window_set_click_context(BUTTON_ID_SELECT, context);
  window_set_click_context(BUTTON_ID_DOWN, context);
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_down_click_handler);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_up_down_click_handler);
}

#ifdef CONFIG_TOUCH
//! A tap moves at most this many pixels and lasts at most this long
#define TOUCH_TAP_MAX_DIST 24
#define TOUCH_TAP_MAX_MS   500

static void prv_touch_handler(const TouchEvent *event, void *context) {
  HealthCardView *health_card_view = context;

  if (event->type == TouchEvent_Touchdown) {
    health_card_view->touch_active =
        !event->non_navigational && !animation_is_scheduled(health_card_view->slide_animation);
    health_card_view->touch_moved = false;
    health_card_view->touch_start = GPoint(event->x, event->y);
    health_card_view->touch_last = health_card_view->touch_start;
    health_card_view->touch_start_ms = pbl_uptime_ms();
    return;
  }
  if (!health_card_view->touch_active) {
    return;
  }

  if (event->type == TouchEvent_PositionUpdate) {
    health_card_view->touch_last = GPoint(event->x, event->y);
    if ((PBL_ABS(event->x - health_card_view->touch_start.x) > TOUCH_TAP_MAX_DIST) ||
        (PBL_ABS(event->y - health_card_view->touch_start.y) > TOUCH_TAP_MAX_DIST)) {
      health_card_view->touch_moved = true;
    }
    return;
  }
  if (event->type != TouchEvent_Liftoff) {
    return;
  }

  health_card_view->touch_active = false;
  if (animation_is_scheduled(health_card_view->slide_animation)) {
    return;
  }

  const int dx = health_card_view->touch_last.x - health_card_view->touch_start.x;
  const int dy = health_card_view->touch_last.y - health_card_view->touch_start.y;
  const int adx = PBL_ABS(dx);
  const int ady = PBL_ABS(dy);

  if (!health_card_view->touch_moved && (adx <= TOUCH_TAP_MAX_DIST) &&
      (ady <= TOUCH_TAP_MAX_DIST)) {
    // A real tap, not a long press: act on the current card only, as SELECT did.
    if ((pbl_uptime_ms() - health_card_view->touch_start_ms) <= TOUCH_TAP_MAX_MS) {
      prv_select_click_handler(nullptr, health_card_view);
    }
    return;
  }

  if ((adx <= TOUCH_TAP_MAX_DIST) && (ady <= TOUCH_TAP_MAX_DIST)) {
    return;
  }
  if (ady >= adx) {
    // Finger up reveals the next card, like the DOWN button; finger down the previous one
    prv_navigate_cards(health_card_view, dy > 0);
  } else if (dx < 0) {
    prv_select_click_handler(nullptr, health_card_view);
  } else {
    app_window_stack_pop_all(true);
  }
}

#endif

static void prv_window_appear_handler(Window *window) {
  HealthCardView *health_card_view = window_get_user_data(window);
  // Coming back from a detail card, oxygen may have been turned on or measured
  layer_mark_dirty(health_card_view->card_layers[health_card_view->current_card_index]);
#ifdef CONFIG_TOUCH
  health_card_view->touch_active = false;
  health_card_view->touch_moved = false;
  touch_service_subscribe(prv_touch_handler, health_card_view);
#endif
#ifdef CONFIG_SERVICE_HRM
  if (health_card_view->current_card_index == Card_HrSummary) {
    health_hr_summary_card_set_active(health_card_view->card_layers[Card_HrSummary], true);
  }
#endif
}

static void prv_window_disappear_handler(Window *window) {
  HealthCardView *health_card_view = window_get_user_data(window);
  (void)health_card_view;
#ifdef CONFIG_TOUCH
  health_card_view->touch_active = false;
  touch_service_unsubscribe();
#endif
#ifdef CONFIG_SERVICE_HRM
  if (health_card_view->current_card_index == Card_HrSummary) {
    health_hr_summary_card_set_active(health_card_view->card_layers[Card_HrSummary], false);
  }
#endif
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// API Functions
//

HealthCardView *health_card_view_create(HealthData *health_data) {
  bool directional_quick_launch = false;
  bool reverse_order = false;
  if (app_launch_reason() == APP_LAUNCH_QUICK_LAUNCH) {
    const ButtonId button = app_launch_button();
    const AppQuickLaunchAction action = app_launch_get_quick_launch_action();
    directional_quick_launch =
        (button == BUTTON_ID_UP || button == BUTTON_ID_DOWN) &&
        (action == APP_QUICK_LAUNCH_ACTION_TAP || action == APP_QUICK_LAUNCH_ACTION_HOLD);
    reverse_order = directional_quick_launch && (button == BUTTON_ID_DOWN);
  }

  HealthCardView *health_card_view = app_malloc_check(sizeof(HealthCardView));
  *health_card_view = (HealthCardView){
    .health_data = health_data,
    .cycle_cards = !directional_quick_launch,
    .reverse_order = reverse_order,
  };
  window_init(&health_card_view->window, "Health Card View");
  window_set_user_data(&health_card_view->window, health_card_view);
  window_set_window_handlers(&health_card_view->window, &(WindowHandlers){
                                                          .appear = prv_window_appear_handler,
                                                          .disappear = prv_window_disappear_handler,
                                                        });
  window_set_click_config_provider_with_context(&health_card_view->window,
                                                prv_click_config_provider, health_card_view);
  Layer *window_root = window_get_root_layer(&health_card_view->window);

  // create and add all card layers to window root layer
  for (int i = 0; i < CardCount; i++) {
    health_card_view->card_layers[i] = s_card_view_create[i](health_data);
    layer_add_child(window_root, health_card_view->card_layers[i]);
  }

  // set starting card based on launch args
  HealthLaunchArgs launch_args = {.args = app_launch_get_args()};

  health_card_view->current_card_index =
      (launch_args.card_type == HealthCardType_Sleep) ? Card_SleepSummary : Card_ActivitySummary;

  // set window background
  prv_set_window_background_color(health_card_view);

  // position current card
  layer_set_frame(health_card_view->card_layers[health_card_view->current_card_index],
                  &window_root->frame);

  // setup select indicator
  layer_init(&health_card_view->select_indicator_layer, &window_root->frame);
  layer_add_child(window_root, &health_card_view->select_indicator_layer);
  layer_set_update_proc(&health_card_view->select_indicator_layer,
                        prv_select_indicator_layer_update_proc);

  // setup content indicators
  const int content_indicator_height = PBL_IF_ROUND_ELSE(18, 11);
  const GRect down_arrow_layer_frame = grect_inset(
      window_root->frame, GEdgeInsets(window_root->frame.size.h - content_indicator_height, 0, 0));
  layer_init(&health_card_view->down_arrow_layer, &down_arrow_layer_frame);
  layer_add_child(window_root, &health_card_view->down_arrow_layer);
  content_indicator_init(&health_card_view->down_indicator);

  const GRect up_arrow_layer_frame = grect_inset(
      window_root->frame, GEdgeInsets(0, 0, window_root->frame.size.h - content_indicator_height));
  layer_init(&health_card_view->up_arrow_layer, &up_arrow_layer_frame);
  layer_add_child(window_root, &health_card_view->up_arrow_layer);
  content_indicator_init(&health_card_view->up_indicator);

  prv_refresh_select_indicator(health_card_view);
  prv_refresh_content_indicators(health_card_view);

  health_card_view->dark_mode_subscriber = (struct pbl_wire_subscriber){
    .chan = &dark_mode_chan,
    .fn = prv_dark_mode_change_handler,
    .context = health_card_view,
  };
  pbl_wire_subscribe(&health_card_view->dark_mode_subscriber);

  return health_card_view;
}

void health_card_view_destroy(HealthCardView *health_card_view) {
#ifdef CONFIG_TOUCH
  touch_service_unsubscribe();
#endif
  pbl_wire_unsubscribe(&health_card_view->dark_mode_subscriber);
  // destroy cards
  health_activity_summary_card_destroy(health_card_view->card_layers[Card_ActivitySummary]);
#ifdef CONFIG_SERVICE_HRM
  health_hr_summary_card_destroy(health_card_view->card_layers[Card_HrSummary]);
  health_spo2_summary_card_destroy(health_card_view->card_layers[Card_Spo2Summary]);
#endif
  health_sleep_summary_card_destroy(health_card_view->card_layers[Card_SleepSummary]);
  // destroy self
  window_deinit(&health_card_view->window);
  app_free(health_card_view);
}

void health_card_view_push(HealthCardView *health_card_view) {
  app_window_stack_push(&health_card_view->window, true);
}

void health_card_view_mark_dirty(HealthCardView *health_card_view) {
  layer_mark_dirty(health_card_view->card_layers[health_card_view->current_card_index]);
}
