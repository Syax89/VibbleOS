/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <pbl/util/uuid.h>

#include <pebble/graphics/ui/click.h>
#include <pebble/graphics/ui/touch_event.h>
#include <pebble/services/notifications/notification_types.h>
#include <pebble/services/timeline/item.h>

//! Initializes the notification strip. The setting is off by default.
void notification_strip_init(void);

//! Shows a notification as a strip over the watchface when the setting is on and the watchface has
//! no focused modal above it. Returns false when the notification should use the normal window.
bool notification_strip_try_show(const Uuid *id, NotificationType type);

//! Hides the strip without opening the notification.
void notification_strip_dismiss(void);

//! Hides the strip if it is showing this notification.
void notification_strip_handle_removed(const Uuid *id);

//! Hides the strip when Privacy Lock engages.
void notification_strip_handle_privacy_lock(void);

//! Hides the strip when an app process goes away.
void notification_strip_handle_process_kill(void);

bool notification_strip_is_visible(void);

//! Handles a button while the strip is visible. Returns true when it consumed the event.
bool notification_strip_handle_button(ButtonId id, bool down);

//! Handles a touch while the strip is visible. Returns true when it consumed the event.
bool notification_strip_handle_touch(const TouchEvent *touch);

//! Framebuffer y where the strip starts obstructing the app, or display height when hidden.
int16_t notification_strip_get_obstruction_origin_y(void);

/** Gesture recognised on the notification strip. */
typedef enum NotificationStripGesture {
  NotificationStripGestureNone,
  NotificationStripGestureOpen,
  NotificationStripGestureDismiss,
} NotificationStripGesture;

//! Picks the two lines shown in the strip from a notification item. For targeted tests.
void notification_strip_resolve_text(const TimelineItem *item, char *title_out,
                                     size_t title_size, char *line_out, size_t line_size);

//! Classifies a touch movement on the strip. For targeted tests.
NotificationStripGesture notification_strip_classify_gesture(int16_t dx, int16_t dy);
