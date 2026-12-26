/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/size.h>
#include <pbl/util/utf8_string.h>

#include <pebble/applib/app_timer.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/graphics/gtypes.h>
#include <pebble/graphics/fonts/fonts.h>
#include <pebble/applib/graphics/gdraw_command_image.h>
#include <pebble/applib/preferred_content_size.h>
#include <pebble/applib/unobstructed_area_service.h>
#include <pebble/apps/system_app_ids.h>
#include <pebble/graphics/animation/interpolate.h>
#include <pebble/graphics/animation/property_animation.h>
#include <pebble/graphics/draw/gtypes.h>
#include <pebble/graphics/ui/layer.h>
#include <pebble/graphics/ui/window.h>
#include <pebble/graphics/ui/window_stack.h>
#include <pebble/popups/notifications/notification_strip.h>
#include <pebble/popups/notifications/notification_window.h>
#include <pebble/popups/system_obstruction.h>
#include <pebble/popups/timeline/peek.h>
#include <pebble/process_management/app_manager.h>
#include <pebble/services/blob_db/pin_db.h>
#include <pebble/services/notifications/alerts.h>
#include <pebble/services/notifications/alerts_preferences_private.h>
#include <pebble/services/notifications/notification_storage.h>
#include <pebble/services/timeline/attribute.h>
#include <pebble/services/timeline/item.h>
#include <pebble/services/timeline/notification_layout.h>
#include <pebble/services/timeline/timeline_resources.h>
#include <pebble/shell/prefs.h>
#include <pebble/syscalls.h>
#include <pebble/ui/modals/modal_manager.h>

#define STRIP_HEIGHT        (PBL_IF_RECT_ELSE(56, 52))
#define STRIP_HEIGHT_LARGE  (PBL_IF_RECT_ELSE(72, 66))
#define STRIP_MARGIN_X      10
#define STRIP_ICON_SIZE     25
#define STRIP_GAP           8

typedef struct NotificationStrip {
  Window window;
  Layer strip_layer;
  GDrawCommandImage *icon;

  GColor bg_color;
  GColor fg_color;
  char title[ATTRIBUTE_TITLE_MAX_LEN + 1];
  char line[128];
  int16_t height;

  Uuid notification_id;
  AppTimer *hide_timer;
  Animation *animation;
  bool visible;
  bool on_screen;
  bool button_consumed;
  bool touch_active;
  int16_t touch_start_x;
  int16_t touch_start_y;
  int16_t touch_last_x;
  int16_t touch_last_y;
} NotificationStrip;

static NotificationStrip s_strip;

static void prv_dismiss(bool animated);
static void prv_open_notification(void);

static bool prv_animations_enabled(void) {
  return !sys_watchface_saver_is_active();
}

static bool prv_is_large_text(void) {
  PreferredContentSize size = alerts_preferences_get_notification_content_size();
  if (size == NotificationContentSizeSystem) {
    size = preferred_content_size();
  }
  return size >= PreferredContentSizeExtraLarge;
}

static int16_t prv_strip_height(void) {
  return prv_is_large_text() ? STRIP_HEIGHT_LARGE : STRIP_HEIGHT;
}

static void prv_set_content(const TimelineItem *item) {
  notification_strip_resolve_text(item, s_strip.title, sizeof(s_strip.title), s_strip.line,
                                  sizeof(s_strip.line));

#if PBL_COLOR
  s_strip.bg_color = (GColor)attribute_get_uint8(&item->attr_list, AttributeIdBgColor,
                                                  DEFAULT_NOTIFICATION_COLOR.argb);
  const int luminance = s_strip.bg_color.r + s_strip.bg_color.g + s_strip.bg_color.b;
  s_strip.fg_color = (luminance >= 5) ? GColorBlack : GColorWhite;
#else
  s_strip.bg_color = GColorBlack;
  s_strip.fg_color = GColorWhite;
#endif
}

static void prv_release_icon(void) {
  if (s_strip.icon) {
    gdraw_command_image_destroy(s_strip.icon);
    s_strip.icon = NULL;
  }
}

static void prv_set_icon(const TimelineItem *item) {
  const TimelineResourceId fallback = NOTIF_FALLBACK_ICON;
  const TimelineResourceId icon_id =
      attribute_get_uint32(&item->attr_list, AttributeIdIconTiny, fallback);
  TimelineItem pin;
  TimelineItemId parent_id = item->header.parent_id;
  if (timeline_resources_is_system(icon_id) ||
      pin_db_read_item_header(&pin, &parent_id) != 0) {
    pin.header.parent_id = (Uuid)UUID_INVALID;
  }
  const TimelineResourceInfo info = {
    .res_id = icon_id,
    .app_id = &pin.header.parent_id,
    .fallback_id = fallback,
  };
  AppResourceInfo res_info = {};
  timeline_resources_get_id(&info, TimelineResourceSizeTiny, &res_info);
  prv_release_icon();
  if (res_info.res_id != 0) {
    s_strip.icon =
        gdraw_command_image_create_with_resource_system(res_info.res_app_num, res_info.res_id);
  }
  if (!s_strip.icon) {
    timeline_resources_get_id(&(TimelineResourceInfo){.res_id = fallback,
                                                      .app_id = &pin.header.parent_id,
                                                      .fallback_id = fallback},
                              TimelineResourceSizeTiny, &res_info);
    if (res_info.res_id != 0) {
      s_strip.icon =
          gdraw_command_image_create_with_resource_system(res_info.res_app_num, res_info.res_id);
    }
  }
}

static void prv_draw_strip(Layer *layer, GContext *ctx) {
  const GRect bounds = layer->bounds;
  graphics_context_set_fill_color(ctx, s_strip.bg_color);
  graphics_fill_rect(ctx, &bounds);

  const bool large = prv_is_large_text();
  const GFont title_font =
      fonts_get_system_font(large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD);
  const GFont line_font =
      fonts_get_system_font(large ? FONT_KEY_GOTHIC_24 : FONT_KEY_GOTHIC_18);
  const int16_t title_h = large ? 31 : 27;
  const int16_t line_h = large ? 26 : 22;

  const int16_t text_x = STRIP_MARGIN_X + STRIP_ICON_SIZE + STRIP_GAP;
  const int16_t text_w = bounds.size.w - text_x - STRIP_MARGIN_X;
  const int16_t total_h = title_h + line_h - (large ? 3 : 2);
  const int16_t top_y = (bounds.size.h - total_h) / 2 - (large ? 1 : 2);

  graphics_context_set_text_color(ctx, s_strip.fg_color);
  graphics_draw_text(ctx, s_strip.title, title_font,
                     GRect(text_x, top_y, text_w, title_h),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  if (s_strip.line[0] != '\0') {
    graphics_draw_text(ctx, s_strip.line, line_font,
                       GRect(text_x, top_y + title_h - (large ? 3 : 2), text_w, line_h),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }

  if (s_strip.icon) {
    const GSize icon_size = gdraw_command_image_get_bounds_size(s_strip.icon);
    const GPoint icon_origin = GPoint(
        STRIP_MARGIN_X + (STRIP_ICON_SIZE - icon_size.w) / 2,
        (bounds.size.h - icon_size.h) / 2);
    gdraw_command_image_draw(ctx, s_strip.icon, icon_origin);
  }
}

static GRect prv_frame(bool visible) {
  const int16_t h = s_strip.height ? s_strip.height : STRIP_HEIGHT;
  return GRect(0, visible ? PBL_DISPLAY_HEIGHT - h : PBL_DISPLAY_HEIGHT,
               PBL_DISPLAY_WIDTH, h);
}

static int16_t prv_obstruction_y(int16_t y) {
  return system_obstruction_compose(SystemOverlayNotificationStrip, y);
}

static void prv_frame_setup(Animation *animation) {
  PropertyAnimation *prop_anim = (PropertyAnimation *)animation;
  GRect from, to;
  property_animation_get_from_grect(prop_anim, &from);
  property_animation_get_to_grect(prop_anim, &to);
  unobstructed_area_service_will_change(prv_obstruction_y(from.origin.y),
                                        prv_obstruction_y(to.origin.y));
}

static void prv_frame_update(Animation *animation, AnimationProgress progress) {
  PropertyAnimation *prop_anim = (PropertyAnimation *)animation;
  property_animation_update_grect(prop_anim, progress);
  GRect to;
  property_animation_get_to_grect(prop_anim, &to);
  unobstructed_area_service_change(prv_obstruction_y(s_strip.strip_layer.frame.origin.y),
                                   prv_obstruction_y(to.origin.y), progress);
}

static void prv_frame_teardown(Animation *animation) {
  PropertyAnimation *prop_anim = (PropertyAnimation *)animation;
  GRect to;
  property_animation_get_to_grect(prop_anim, &to);
  unobstructed_area_service_did_change(prv_obstruction_y(to.origin.y));
}

static GRect prv_frame_getter(void *subject) {
  GRect frame;
  layer_get_frame(&s_strip.strip_layer, &frame);
  return frame;
}

static void prv_frame_setter(void *subject, GRect frame) {
  layer_set_frame(&s_strip.strip_layer, &frame);
}

static const PropertyAnimationImplementation s_slide_impl = {
  .base =
      {
        .setup = prv_frame_setup,
        .update = prv_frame_update,
        .teardown = prv_frame_teardown,
      },
  .accessors =
      {
        .getter.grect = prv_frame_getter,
        .setter.grect = prv_frame_setter,
      },
};

static void prv_release_window(void) {
  if (s_strip.animation) {
    animation_unschedule(s_strip.animation);
    s_strip.animation = NULL;
  }
  app_timer_cancel(s_strip.hide_timer);
  s_strip.hide_timer = NULL;
  if (s_strip.on_screen) {
    window_stack_remove(&s_strip.window, false);
    s_strip.on_screen = false;
  }
  prv_release_icon();
  s_strip.visible = false;
  s_strip.button_consumed = false;
  s_strip.touch_active = false;
  timeline_peek_set_suspended(false);
  if (app_manager_is_watchface_running()) {
    timeline_peek_handle_peek_changed();
  }
  unobstructed_area_service_did_change(prv_obstruction_y(PBL_DISPLAY_HEIGHT));
}

static void prv_slide_stopped(Animation *animation, bool finished, void *context) {
  s_strip.animation = NULL;
  if (!finished) {
    return;
  }
  if (!s_strip.visible) {
    prv_release_window();
  }
}

static void prv_slide_to(bool visible, bool animated) {
  NotificationStrip *strip = &s_strip;
  if (strip->animation) {
    animation_unschedule(strip->animation);
    strip->animation = NULL;
  }
  GRect target = prv_frame(visible);
  if (!animated || !prv_animations_enabled()) {
    layer_set_frame(&strip->strip_layer, &target);
    if (!visible) {
      unobstructed_area_service_did_change(prv_obstruction_y(target.origin.y));
      prv_release_window();
    } else {
      unobstructed_area_service_did_change(prv_obstruction_y(target.origin.y));
    }
    return;
  }
  PropertyAnimation *prop_anim =
      property_animation_create(&s_slide_impl, strip, NULL, NULL);
  property_animation_set_from_grect(prop_anim, &strip->strip_layer.frame);
  property_animation_set_to_grect(prop_anim, &target);
  Animation *animation = property_animation_get_animation(prop_anim);
  animation_set_duration(animation, interpolate_moook_duration());
  animation_set_custom_interpolation(animation, interpolate_moook);
  animation_set_handlers(animation, (AnimationHandlers){.stopped = prv_slide_stopped}, NULL);
  strip->animation = animation;
  animation_schedule(animation);
}

static void prv_hide_timer_cb(void *data) {
  s_strip.hide_timer = NULL;
  if (s_strip.visible) {
    prv_dismiss(true);
  }
}

static void prv_refresh_hide_timer(void) {
  app_timer_cancel(s_strip.hide_timer);
  s_strip.hide_timer = NULL;
  const uint32_t timeout_ms = alerts_get_notification_window_timeout_ms();
  if (timeout_ms != NOTIF_WINDOW_TIMEOUT_INFINITE && s_strip.visible) {
    s_strip.hide_timer = app_timer_register(timeout_ms, prv_hide_timer_cb, NULL);
  }
}

static void prv_dismiss(bool animated) {
  if (!s_strip.visible) {
    return;
  }
  app_timer_cancel(s_strip.hide_timer);
  s_strip.hide_timer = NULL;
  s_strip.button_consumed = false;
  s_strip.touch_active = false;
  s_strip.visible = false;
  prv_slide_to(false, animated);
}

static void prv_open_notification(void) {
  Uuid id = s_strip.notification_id;
  app_timer_cancel(s_strip.hide_timer);
  s_strip.hide_timer = NULL;
  s_strip.visible = false;
  s_strip.button_consumed = false;
  s_strip.touch_active = false;
  prv_release_window();
  notification_window_show_from_strip(&id);
}

static bool prv_try_show(const Uuid *id, NotificationType type) {
  if (type != NotificationMobile) {
    return false;
  }
  if (!shell_prefs_get_notification_strip_enabled()) {
    return false;
  }
  if (!app_manager_is_watchface_running()) {
    return false;
  }
  if (modal_manager_get_top_focused_priority() != ModalPriorityInvalid) {
    return false;
  }
  TimelineItem item = {};
  if (!notification_storage_get(id, &item)) {
    return false;
  }

  s_strip.notification_id = *id;
  prv_set_content(&item);
  prv_set_icon(&item);
  timeline_item_free_allocated_buffer(&item);

  s_strip.height = prv_strip_height();
  layer_mark_dirty(&s_strip.strip_layer);
  if (!s_strip.on_screen) {
    s_strip.on_screen = true;
    GRect hidden = prv_frame(false);
    layer_set_frame(&s_strip.strip_layer, &hidden);
    modal_window_push(&s_strip.window, ModalPriorityDiscreet, false);
  }

  const bool was_visible = s_strip.visible;
  s_strip.visible = true;
  timeline_peek_set_suspended(true);
  timeline_peek_handle_peek_changed();
  unobstructed_area_service_did_change(prv_obstruction_y(prv_frame(true).origin.y));

  if (was_visible) {
    GRect visible = prv_frame(true);
    layer_set_frame(&s_strip.strip_layer, &visible);
  } else {
    prv_slide_to(true, true);
  }
  prv_refresh_hide_timer();
  return true;
}

static void prv_open_if_visible(void) {
  if (s_strip.visible) {
    prv_open_notification();
  }
}

void notification_strip_init(void) {
  NotificationStrip *strip = &s_strip;
  *strip = (NotificationStrip){};
  window_init(&strip->window, "Notification Strip");
  window_set_focusable(&strip->window, false);
  window_set_transparent(&strip->window, true);
  GRect hidden = prv_frame(false);
  layer_init(&strip->strip_layer, &hidden);
  layer_set_update_proc(&strip->strip_layer, prv_draw_strip);
  layer_add_child(&strip->window.layer, &strip->strip_layer);
}

bool notification_strip_try_show(const Uuid *id, NotificationType type) {
  return prv_try_show(id, type);
}

void notification_strip_dismiss(void) {
  prv_dismiss(true);
}

void notification_strip_handle_removed(const Uuid *id) {
  if (s_strip.visible && uuid_equal(id, &s_strip.notification_id)) {
    prv_dismiss(false);
  }
}

void notification_strip_handle_privacy_lock(void) {
  if (s_strip.visible) {
    prv_dismiss(false);
  }
}

void notification_strip_handle_process_kill(void) {
  if (s_strip.animation) {
    animation_unschedule(s_strip.animation);
    s_strip.animation = NULL;
  }
  if (s_strip.on_screen || s_strip.visible) {
    s_strip.visible = false;
    prv_release_window();
  }
}

bool notification_strip_is_visible(void) {
  return s_strip.visible;
}

bool notification_strip_handle_button(ButtonId id, bool down) {
  if (!s_strip.visible) {
    return false;
  }
  if (down) {
    if (s_strip.button_consumed) {
      return true;
    }
    s_strip.button_consumed = true;
    if (id == BUTTON_ID_BACK) {
      prv_dismiss(true);
    } else if (id == BUTTON_ID_UP || id == BUTTON_ID_DOWN || id == BUTTON_ID_SELECT) {
      prv_open_if_visible();
    } else {
      s_strip.button_consumed = false;
      return false;
    }
    return true;
  }
  if (s_strip.button_consumed) {
    s_strip.button_consumed = false;
    return true;
  }
  return false;
}

bool notification_strip_handle_touch(const TouchEvent *touch) {
  if (!s_strip.visible) {
    return false;
  }
  const GRect frame = s_strip.strip_layer.frame;
  if (touch->type == TouchEvent_Touchdown) {
    if (s_strip.touch_active) {
      return true;
    }
    if (modal_manager_get_top_focused_priority() != ModalPriorityInvalid) {
      return false;
    }
    if (touch->y < frame.origin.y || touch->y >= PBL_DISPLAY_HEIGHT || touch->x < frame.origin.x ||
        touch->x >= frame.origin.x + frame.size.w) {
      return false;
    }
    s_strip.touch_active = true;
    s_strip.touch_start_x = touch->x;
    s_strip.touch_start_y = touch->y;
    s_strip.touch_last_x = touch->x;
    s_strip.touch_last_y = touch->y;
    return true;
  }
  if (!s_strip.touch_active) {
    return false;
  }
  if (touch->type == TouchEvent_PositionUpdate) {
    s_strip.touch_last_x = touch->x;
    s_strip.touch_last_y = touch->y;
    return true;
  }
  if (touch->type == TouchEvent_Liftoff) {
    s_strip.touch_active = false;
    const int16_t dx = s_strip.touch_last_x - s_strip.touch_start_x;
    const int16_t dy = s_strip.touch_last_y - s_strip.touch_start_y;
    switch (notification_strip_classify_gesture(dx, dy)) {
      case NotificationStripGestureDismiss:
        prv_dismiss(true);
        break;
      case NotificationStripGestureOpen:
        prv_open_if_visible();
        break;
      case NotificationStripGestureNone:
        break;
    }
    return true;
  }
  return false;
}

int16_t notification_strip_get_obstruction_origin_y(void) {
  if (!s_strip.on_screen) {
    return PBL_DISPLAY_HEIGHT;
  }
  return s_strip.strip_layer.frame.origin.y;
}
