/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "hr_measure.h"

#include "hr_measure_logic.h"
#include "spo2_icon.h"

#include <stdio.h>
#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/time.h>
#include <pbl/util/size.h>
#include <pbl/util/time.h>

#include <pebble/applib/app_timer.h>
#include <pebble/applib/applib_malloc.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/graphics/gdraw_command_sequence.h>
#include <pebble/applib/graphics/graphics.h>
#include <pebble/applib/graphics/gtypes.h>
#include <pebble/applib/graphics/text.h>
#include <pebble/applib/health_service.h>
#include <pebble/applib/platform.h>
#include <pebble/applib/preferred_content_size.h>
#include <pebble/applib/ui/action_bar_layer.h>
#include <pebble/graphics/app.h>
#include <pebble/graphics/draw/gdraw_command_frame.h>
#include <pebble/graphics/ui/action_bar_layer_private.h>
#include <pebble/graphics/ui/click.h>
#include <pebble/graphics/ui/layer.h>
#include <pebble/graphics/ui/scroll_layer.h>
#include <pebble/graphics/ui/text_layer.h>
#include <pebble/graphics/ui/window.h>
#include <pebble/graphics/ui/window_stack.h>
#include <pebble/services/activity/activity.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/shell/system_theme.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/expandable_dialog.h>
#include <resource/resource_ids.auto.h>

#define ANIM_TICK_FALLBACK_MS 100
//! Advance two heart frames per tick: half the full-window redraws for the same beat length
#define HR_HEART_FRAME_STRIDE 2U
//! Half a breath of the oxygen icon, in ticks of ANIM_TICK_FALLBACK_MS
#define SPO2_BREATH_TICKS 6
//! The oxygen octagon (see spo2_icon.h): its side, and where it starts below the draw offset
#define SPO2_ICON_SIZE 78
#define SPO2_ICON_ORIGIN_Y 48

typedef struct CaptionedNotice {
  ExpandableDialog dialog;
  TextLayer caption_layer;
  char caption[64];
  uint8_t percent;
} CaptionedNotice;

typedef struct HrMeasureState {
  HrMeasureUiCallback callback;
  void *callback_context;
  bool spo2; //!< Which reading: blood oxygen, else heart rate
  Window window;
  Layer layer;
  ActionBarLayer action_bar;
  GBitmap *cancel_icon;
  GDrawCommandSequence *heart;
  uint32_t heart_frame;
  uint32_t heart_frames;
  uint32_t heart_interval_ms;
  AppTimer *anim_timer;
  AppTimer *timeout_timer;
  AppTimer *notice_timer;
  bool window_pushed;
  bool measuring;
  bool stopping;
  CaptionedNotice *uncertain_notice;
  uint32_t measure_started_ms;
  time_t measure_started_utc;
  const char *measuring_title;
  const char *measuring_hint;
  const char *measuring_cancel;
} HrMeasureState;

static HrMeasureState s_state;

//! Oxygen notices sit on the axis of the area left free by the action bar, like the measuring
//! screen. Other dialogs keep the system's left alignment.
static void prv_center_spo2_notice(ExpandableDialog *dialog) {
#if !CONFIG_GRAPHICS_DISPLAY_ROUND
  Dialog *d = expandable_dialog_get_dialog(dialog);
  if (*dialog->header) {
    text_layer_set_text_alignment(&dialog->header_layer, GTextAlignmentCenter);
  }
  text_layer_set_text_alignment(&d->text_layer, GTextAlignmentCenter);
  // The text column has equal margins in the free area, with the bar on either side
  const GRect text_frame = d->text_layer.layer.frame;
  GRect icon_frame = d->icon_layer.layer.frame;
  icon_frame.origin.x = text_frame.origin.x + ((text_frame.size.w - icon_frame.size.w) / 2);
  layer_set_frame(&d->icon_layer.layer, &icon_frame);
#endif
}

static void prv_spo2_notice_load(void *context) {
  prv_center_spo2_notice(context);
}

static void prv_notice(const char *header, const char *body, uint32_t icon, bool large_body) {
  ExpandableDialog *dialog = expandable_dialog_create(WINDOW_NAME("HR Measurement"));
  if (!dialog) {
    return;
  }
  Dialog *d = expandable_dialog_get_dialog(dialog);
  dialog_set_text(d, pbl_i18n_get(body, d));
  dialog_set_icon(d, icon);
  dialog_set_colors_follow_theme(d, false /* dimmed */);
  if (header) {
    expandable_dialog_set_header(dialog, pbl_i18n_get(header, d));
  }
  if (large_body) {
    expandable_dialog_set_body_font(dialog, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  }
  expandable_dialog_set_select_action(dialog, RESOURCE_ID_ACTION_BAR_ICON_CHECK,
                                      expandable_dialog_close_cb);
  if (s_state.spo2) {
    dialog_set_callbacks(d, &(DialogCallbacks){.load = prv_spo2_notice_load}, dialog);
  }
  pbl_i18n_free_all(d);
  app_expandable_dialog_push(dialog);
}

static void prv_uncertain_load(void *context) {
  CaptionedNotice *notice = context;
  ExpandableDialog *dialog = &notice->dialog;
  Dialog *d = expandable_dialog_get_dialog(dialog);
  prv_center_spo2_notice(dialog);
  GRect body_frame;
  layer_get_frame(&d->text_layer.layer, &body_frame);

  TextLayer *caption = &notice->caption_layer;
  GRect caption_frame = body_frame;
  caption_frame.origin.y += body_frame.size.h + 2;
  caption_frame.size.h = 100;
  text_layer_init_with_parameters(
      caption, &caption_frame, notice->caption,
      fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), d->text_color, GColorClear,
      GTextAlignmentCenter, GTextOverflowModeWordWrap);
  if (d->text_follows_theme) {
    text_layer_set_text_color_follows_theme(caption);
  } else {
    text_layer_set_text_color(caption, d->text_color);
  }
  const GSize caption_size =
      text_layer_get_content_size(graphics_context_get_current_context(), caption);
  text_layer_set_size(caption, GSize(body_frame.size.w, caption_size.h + 4));
  scroll_layer_add_child(&dialog->scroll_layer, &caption->layer);

  GSize content = scroll_layer_get_content_size(&dialog->scroll_layer);
  content.h += caption_size.h + 6;
  scroll_layer_set_content_size(&dialog->scroll_layer, content);
}

static void prv_uncertain_unload(void *context) {
  CaptionedNotice *notice = context;
  text_layer_deinit(&notice->caption_layer);
  if (s_state.uncertain_notice == notice) {
    s_state.uncertain_notice = nullptr;
  }
}

//! Show the warning for an accepted oxygen reading below the good-confidence threshold, at the
//! end of the measurement only. It replaces the reading-complete notice and names the value.
static void prv_show_uncertain(uint8_t percent) {
  if (percent == 0) {
    return;
  }

  CaptionedNotice *notice = applib_malloc(sizeof(*notice));
  if (!notice) {
    return;
  }
  memset(notice, 0, sizeof(*notice));
  notice->percent = percent;
  s_state.uncertain_notice = notice;

  ExpandableDialog *dialog = &notice->dialog;
  expandable_dialog_init(dialog, WINDOW_NAME("HR Measurement"));
  Dialog *d = expandable_dialog_get_dialog(dialog);
  char body[8];
  snprintf(body, sizeof(body), "%u%%", (unsigned)percent);
  dialog_set_text(d, body);
  dialog_set_icon(d, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_colors_follow_theme(d, false /* dimmed */);
  expandable_dialog_set_header(dialog, pbl_i18n_get(pbl_i18n_noop("Uncertain reading"), d));
  snprintf(notice->caption, sizeof(notice->caption), "%s",
           pbl_i18n_get(pbl_i18n_noop("Keep still and try again."), d));
  dialog_set_callbacks(d, &(DialogCallbacks){
                              .load = prv_uncertain_load,
                              .unload = prv_uncertain_unload,
                          },
                       notice);
  expandable_dialog_set_body_font(dialog, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  expandable_dialog_set_select_action(dialog, RESOURCE_ID_ACTION_BAR_ICON_CHECK,
                                      expandable_dialog_close_cb);
  pbl_i18n_free_all(d);
  app_expandable_dialog_push(dialog);
}

static void prv_dismiss_uncertain_notice(void) {
  CaptionedNotice *notice = s_state.uncertain_notice;
  if (!notice) {
    return;
  }
  s_state.uncertain_notice = nullptr;
  Dialog *d = expandable_dialog_get_dialog(&notice->dialog);
  (void)window_stack_remove(&d->window, false /* animated */);
}

static void prv_notify(bool cancelled_notice) {
  if (s_state.callback) {
    s_state.callback(s_state.callback_context, cancelled_notice);
  }
}

static void prv_clear_notice(void) {
  if (s_state.notice_timer) {
    app_timer_cancel(s_state.notice_timer);
    s_state.notice_timer = nullptr;
  }
}

static void prv_notice_timeout(void *context) {
  s_state.notice_timer = nullptr;
  prv_notify(false);
}

static void prv_show_cancelled_notice(void) {
  prv_clear_notice();
  prv_notify(true);
  s_state.notice_timer =
      app_timer_register(HR_MEASURE_CANCEL_NOTICE_MS, prv_notice_timeout, nullptr);
}

static void prv_anim_timer_cancel(void) {
  if (s_state.anim_timer) {
    app_timer_cancel(s_state.anim_timer);
    s_state.anim_timer = nullptr;
  }
}

static void prv_timeout_timer_cancel(void) {
  if (s_state.timeout_timer) {
    app_timer_cancel(s_state.timeout_timer);
    s_state.timeout_timer = nullptr;
  }
}

static void prv_stop_sensor(void) {
  if (s_state.spo2) {
    activity_spo2_measure_stop();
  } else {
    (void)health_service_set_heart_rate_sample_period(0 /* interval_s */);
  }
}

//! End the running measurement and close its screen
static void prv_close(void) {
  s_state.measuring = false;
  s_state.stopping = true;
  prv_stop_sensor();
  prv_anim_timer_cancel();
  prv_timeout_timer_cancel();
  if (s_state.window_pushed) {
    window_stack_remove(&s_state.window, false /* animated */);
    s_state.window_pushed = false;
  }
  s_state.stopping = false;
}

static void prv_charger_notice(void) {
  prv_notice(pbl_i18n_noop("Charger connected"),
             s_state.spo2 ? pbl_i18n_noop("Unplug the charger to measure your oxygen.")
                          : pbl_i18n_noop("Unplug the charger to measure your heart rate."),
             RESOURCE_ID_GENERIC_WARNING_TINY, false);
}

static void prv_fail(void) {
  prv_notify(false);
  prv_notice(pbl_i18n_noop("Could not measure"), pbl_i18n_noop("Keep still and try again."),
             RESOURCE_ID_GENERIC_WARNING_TINY, false);
}

//! Close with the oxygen reading taken, or say that none came
static void prv_finish_spo2(uint8_t percent, uint8_t confidence) {
  const bool uncertain = hr_measure_spo2_reading_is_uncertain(percent, confidence);
  prv_close();
  if (percent == 0) {
    prv_fail();
    return;
  }
  prv_notify(false);
  if (uncertain) {
    prv_show_uncertain(percent);
    return;
  }
  char body[8];
  snprintf(body, sizeof(body), "%u%%", (unsigned)percent);
  prv_notice(pbl_i18n_noop("Reading complete"), body, RESOURCE_ID_GENERIC_CONFIRMATION_TINY, true);
}

static void prv_draw_measuring(Layer *layer, GContext *ctx);

static void prv_anim_tick(void *context) {
  s_state.anim_timer = nullptr;
  if (!s_state.measuring) {
    return;
  }
  if (battery_get_precise_charge_state().is_plugged) {
    prv_dismiss_uncertain_notice();
    prv_close();
    prv_notify(false);
    prv_charger_notice();
    return;
  }
  if (s_state.spo2) {
    uint8_t percent = 0;
    uint8_t confidence = 0;
    const bool running = activity_spo2_measure_poll(&percent, &confidence);
    if (!running) {
      prv_finish_spo2(percent, confidence);
      return;
    }
    s_state.heart_frame = (s_state.heart_frame + 1U) % (2U * SPO2_BREATH_TICKS);
    // Only the ring colour moves, at each half breath: the other ticks draw the same frame
    if ((s_state.heart_frame % SPO2_BREATH_TICKS) == 0) {
      layer_mark_dirty(&s_state.layer);
    }
  }
  uint32_t stride = 1U;
  if (s_state.heart_frames > 0) {
    stride = PBL_MIN(HR_HEART_FRAME_STRIDE, s_state.heart_frames);
    s_state.heart_frame = (s_state.heart_frame + stride) % s_state.heart_frames;
    layer_mark_dirty(&s_state.layer);
  }
  const uint32_t base_interval =
      s_state.heart_interval_ms ? s_state.heart_interval_ms : ANIM_TICK_FALLBACK_MS;
  s_state.anim_timer = app_timer_register(base_interval * stride, prv_anim_tick, nullptr);
}

static void prv_timeout(void *context) {
  s_state.timeout_timer = nullptr;
  if (!s_state.measuring) {
    return;
  }
  if (s_state.spo2) {
    uint8_t percent = 0;
    uint8_t confidence = 0;
    (void)activity_spo2_measure_poll(&percent, &confidence);
    prv_finish_spo2(percent, confidence);
    return;
  }
  prv_close();
  prv_fail();
}

static void prv_cancel_measurement(void) {
  if (!s_state.measuring) {
    return;
  }
  prv_dismiss_uncertain_notice();
  prv_close();
  prv_show_cancelled_notice();
}

static void prv_measuring_select_click(ClickRecognizerRef recognizer, void *context) {
  prv_cancel_measurement();
}

static void prv_measuring_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_measuring_select_click);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_measuring_select_click);
  window_set_click_context(BUTTON_ID_SELECT, context);
  window_set_click_context(BUTTON_ID_BACK, context);
}

static void prv_recolor_heart_for_dark(GDrawCommandProcessor *processor,
                                       GDrawCommand *processed_command,
                                       size_t processed_command_max_size,
                                       const GDrawCommandList *list, const GDrawCommand *command) {
  if (gcolor_equal(gdraw_command_get_stroke_color((GDrawCommand *)command), GColorBlack)) {
    gdraw_command_set_stroke_color(processed_command, GColorWhite);
  }
  if (gcolor_equal(gdraw_command_get_fill_color((GDrawCommand *)command), GColorWhite)) {
    gdraw_command_set_fill_color(processed_command, GColorClear);
  }
}

static void prv_draw_measuring(Layer *layer, GContext *ctx) {
  const GRect bounds = layer->bounds;
  const GRect content = action_bar_layer_inset_bounds(&s_state.action_bar, bounds);
  const GColor fg = system_theme_get_fg_color();
  const bool large = preferred_content_size() >= PreferredContentSizeExtraLarge;
  const GFont title_font =
      fonts_get_system_font(large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD);
  const GFont hint_font = fonts_get_system_font(FONT_KEY_GOTHIC_24);
  const GFont bottom_font =
      fonts_get_system_font(large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD);
  const int16_t title_h = fonts_get_font_height(title_font);

  // The cancel line, one or two lines long, sets the room left for the rest
  const GSize cancel_size = app_graphics_text_layout_get_content_size(
      s_state.measuring_cancel, bottom_font, GRect(0, 0, content.size.w, 100),
      GTextOverflowModeWordWrap, GTextAlignmentCenter);
  const int16_t cancel_h = cancel_size.h + 2;
  const GRect bottom_rect =
      GRect(content.origin.x, bounds.size.h - cancel_h - 10, content.size.w, cancel_h);

  int16_t title_y = 78;
  int16_t hint_y = 112;
  if (s_state.spo2) {
    // The filling bar sits just above the cancel line; the block fits in the room above it
    const int16_t bar_h = 6;
    const int16_t bar_w = PBL_MIN(content.size.w - 24, 140);
    const GRect bar_rect =
        GRect(content.origin.x + ((content.size.w - bar_w) / 2),
              bottom_rect.origin.y - bar_h - 8, bar_w, bar_h);
    const GSize hint_size = app_graphics_text_layout_get_content_size(
        s_state.measuring_hint, hint_font, GRect(0, 0, content.size.w - 16, 64),
        GTextOverflowModeWordWrap, GTextAlignmentCenter);
    int16_t hint_gap = 6;
    int16_t top = (bar_rect.origin.y - 6 - content.origin.y -
                   (SPO2_ICON_SIZE + 2 + title_h + hint_gap + hint_size.h)) /
                  2;
    if (top < 2) {
      // No room to spare: keep the block at the top, packed
      top = 2;
      hint_gap = 2;
    }
    title_y = top + SPO2_ICON_SIZE + 2;
    hint_y = title_y + title_h + hint_gap;

    const int16_t progress =
        hr_measure_spo2_progress_permille(pbl_uptime_ms() - s_state.measure_started_ms);
    graphics_context_set_stroke_color(ctx, fg);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_rect(ctx, &bar_rect);
    const int16_t fill_max = bar_rect.size.w - 4;
    const int16_t fill_w = (int16_t)(((int32_t)fill_max * progress) / 1000);
    if (fill_w > 0) {
      graphics_context_set_fill_color(ctx, fg);
      const GRect fill = GRect(bar_rect.origin.x + 2, bar_rect.origin.y + 2, fill_w,
                               bar_rect.size.h - 4);
      graphics_fill_rect(ctx, &fill);
    }

    const GColor bg = system_theme_get_bg_color();
    // The ring breathes while the reading is taken
    const GColor ring = PBL_IF_COLOR_ELSE(
        (s_state.heart_frame < SPO2_BREATH_TICKS) ? GColorTiffanyBlue : GColorCeleste, fg);
    const GPoint offset = GPoint(content.origin.x + (content.size.w / 2) - 100,
                                 content.origin.y + top - SPO2_ICON_ORIGIN_Y);
    health_spo2_icon_draw(ctx, offset, ring, bg, fg);
  } else if (s_state.heart && s_state.heart_frames > 0) {
    GDrawCommandFrame *frame =
        gdraw_command_sequence_get_frame_by_index(s_state.heart, s_state.heart_frame);
    const GSize heart_size = gdraw_command_sequence_get_bounds_size(s_state.heart);
    // The sequence's 144x168 canvas holds the heart path around y=65..101; lift the canvas so
    // the visible heart sits at the top, clear of the text below.
    const GPoint offset =
        GPoint(content.origin.x + ((content.size.w - heart_size.w) / 2), content.origin.y - 31);
    if (frame) {
      if (system_theme_is_dark_mode()) {
        GDrawCommandProcessor processor = {.command = prv_recolor_heart_for_dark};
        gdraw_command_frame_draw_processed(ctx, s_state.heart, frame, offset, &processor);
      } else {
        gdraw_command_frame_draw(ctx, s_state.heart, frame, offset);
      }
    }
  }

  graphics_context_set_text_color(ctx, fg);
  const GRect title_rect =
      GRect(content.origin.x, content.origin.y + title_y, content.size.w, title_h);
  graphics_draw_text(ctx, s_state.measuring_title, title_font, title_rect, GTextOverflowModeFill,
                     GTextAlignmentCenter, nullptr);

  const GRect hint_rect =
      GRect(content.origin.x + 8, content.origin.y + hint_y, content.size.w - 16, 64);
  graphics_draw_text(ctx, s_state.measuring_hint, hint_font, hint_rect, GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, nullptr);

  graphics_draw_text(ctx, s_state.measuring_cancel, bottom_font, bottom_rect,
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, nullptr);
}

static void prv_measuring_load(Window *window) {
  s_state.measuring_title = pbl_i18n_get(pbl_i18n_noop("Measuring…"), &s_state);
  s_state.measuring_hint = pbl_i18n_get(pbl_i18n_noop("Keep your arm still."), &s_state);
  s_state.measuring_cancel = pbl_i18n_get(pbl_i18n_noop("Tap to cancel"), &s_state);
  s_state.heart =
      s_state.spo2
          ? nullptr
          : gdraw_command_sequence_create_with_resource(RESOURCE_ID_HEALTH_APP_PULSING_HEART);
  s_state.heart_frames = 0;
  s_state.heart_interval_ms = 0;
  if (s_state.heart) {
    s_state.heart_frames = gdraw_command_sequence_get_num_frames(s_state.heart);
    const uint32_t duration = gdraw_command_sequence_get_total_duration(s_state.heart);
    s_state.heart_interval_ms = (s_state.heart_frames > 0) ? (duration / s_state.heart_frames) : 0;
  }
  s_state.heart_frame = 0;

  ActionBarLayer *action_bar = &s_state.action_bar;
  action_bar_layer_init(action_bar);
  action_bar_layer_set_context(action_bar, &s_state);
  action_bar_layer_set_click_config_provider(action_bar, prv_measuring_click_config);
  s_state.cancel_icon =
      gbitmap_create_with_resource_system(SYSTEM_APP, RESOURCE_ID_ACTION_BAR_ICON_X);
  if (s_state.cancel_icon) {
    action_bar_layer_set_icon(action_bar, BUTTON_ID_SELECT, s_state.cancel_icon);
  }
  action_bar_layer_add_to_window(action_bar, window);

  layer_init(&s_state.layer, &window->layer.bounds);
  layer_set_update_proc(&s_state.layer, prv_draw_measuring);
  layer_add_child(&window->layer, &s_state.layer);
  layer_mark_dirty(&s_state.layer);
}

static void prv_measuring_unload(Window *window) {
  if (!s_state.stopping && s_state.measuring) {
    // The window went away by itself (e.g. back swipe): stop the sensor and show the brief
    // cancellation notice on the detail card.
    s_state.measuring = false;
    prv_stop_sensor();
    prv_anim_timer_cancel();
    prv_timeout_timer_cancel();
    prv_show_cancelled_notice();
  }
  action_bar_layer_deinit(&s_state.action_bar);
  if (s_state.cancel_icon) {
    gbitmap_destroy(s_state.cancel_icon);
    s_state.cancel_icon = nullptr;
  }
  layer_deinit(&s_state.layer);
  if (s_state.heart) {
    gdraw_command_sequence_destroy(s_state.heart);
    s_state.heart = nullptr;
  }
  s_state.heart_frames = 0;
  pbl_i18n_free_all(&s_state);
  s_state.window_pushed = false;
}

static void prv_show_measuring_window(void) {
  if (s_state.window_pushed) {
    return;
  }
  window_init(&s_state.window, WINDOW_NAME("Measuring"));
  window_set_background_color(&s_state.window, system_theme_get_bg_color());
  window_set_user_data(&s_state.window, &s_state);
  window_set_window_handlers(&s_state.window, &(WindowHandlers){
                                                .load = prv_measuring_load,
                                                .unload = prv_measuring_unload,
                                              });
  window_set_click_config_provider_with_context(&s_state.window, prv_measuring_click_config,
                                                &s_state);
  s_state.window_pushed = true;
  app_window_stack_push(&s_state.window, true);
}

static void prv_start(bool spo2, HrMeasureUiCallback callback, void *context) {
  // A new request replaces any notice still showing the previous cancellation.
  prv_clear_notice();
  if (s_state.measuring) {
    return;
  }
  prv_dismiss_uncertain_notice();
  s_state.spo2 = spo2;
  s_state.callback = callback;
  s_state.callback_context = context;

  const bool enabled =
      spo2 ? activity_prefs_spo2_is_enabled() : activity_prefs_heart_rate_is_enabled();
  const HrMeasureBlock block =
      hr_measure_check_start(battery_get_precise_charge_state().is_plugged, enabled);
  if (block == HrMeasureBlock_Charger) {
    prv_notify(false);
    prv_charger_notice();
    return;
  }
  if (block == HrMeasureBlock_HrOff) {
    prv_notify(false);
    prv_notice(spo2 ? pbl_i18n_noop("Oxygen off") : pbl_i18n_noop("Heart rate checks are off"),
               pbl_i18n_noop("To measure now, turn it on in Settings > Health."),
               spo2 ? RESOURCE_ID_GENERIC_WARNING_TINY : RESOURCE_ID_HEART_TINY, false);
    return;
  }
  s_state.measure_started_utc = pbl_realtime();
  const bool started = spo2 ? activity_spo2_measure_start()
                            : health_service_set_heart_rate_sample_period(1 /* interval_s */);
  if (!started) {
    prv_fail();
    return;
  }

  s_state.measuring = true;
  s_state.stopping = false;
  s_state.heart_frame = 0;
  s_state.measure_started_ms = pbl_uptime_ms();
  prv_show_measuring_window();
  s_state.timeout_timer = app_timer_register(spo2 ? SPO2_MEASURE_TIMEOUT_MS : HR_MEASURE_TIMEOUT_MS,
                                             prv_timeout, nullptr);
  s_state.anim_timer = app_timer_register(0, prv_anim_tick, nullptr);
}

void hr_measure_start(HrMeasureUiCallback callback, void *context) {
  prv_start(false /* spo2 */, callback, context);
}

void health_spo2_measure_start(HrMeasureUiCallback callback, void *context) {
  prv_start(true /* spo2 */, callback, context);
}

void hr_measure_on_health_event(void) {
  if (!s_state.measuring || s_state.spo2) {
    return;
  }
  if (battery_get_precise_charge_state().is_plugged) {
    // The animation tick watches the charger and closes the measurement with its notice.
    return;
  }
  int32_t raw_updated32 = 0;
  if (!activity_get_metric(ActivityMetricHeartRateRawUpdatedTimeUTC, 1, &raw_updated32) ||
      (raw_updated32 == 0)) {
    return;
  }
  const time_t raw_updated = pbl_time_from_low32((uint32_t)raw_updated32, pbl_realtime());
  if (!hr_measure_reading_is_fresh(raw_updated, s_state.measure_started_utc)) {
    // A minute event can arrive while the cached sample is still from before this measurement.
    return;
  }
  const int32_t raw = health_service_peek_current_value(HealthMetricHeartRateRawBPM);
  int32_t confidence = 0;
  (void)activity_get_metric(ActivityMetricHeartRateRawConfidence, 1, &confidence);
  if (!hr_measure_reading_is_good(raw, confidence)) {
    return;
  }

  prv_close();
  prv_notify(false);

  char body[24];
  snprintf(body, sizeof(body), "%d BPM", (int)raw);
  prv_notice(pbl_i18n_noop("Reading complete"), body, RESOURCE_ID_HEART_TINY, true);
}

void hr_measure_detach(void) {
  prv_clear_notice();
  if (s_state.measuring) {
    prv_close();
  }
  s_state.callback = nullptr;
  s_state.callback_context = nullptr;
}
