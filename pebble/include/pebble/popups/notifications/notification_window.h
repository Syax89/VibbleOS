/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/graphics/fonts/fonts.h>
#include <pebble/services/notifications/notifications.h>
#include <pebble/services/timeline/reminders.h>

void notification_window_service_init(void);

void notification_window_init(bool is_modal);

void notification_window_init_history(bool allow_dismiss_all);

void notification_window_show(void);

bool notification_window_is_modal(void);

void notification_window_handle_notification(PebbleSysNotificationEvent *e);

void notification_window_handle_reminder(ReminderEventType type, Uuid *id);

void notification_window_handle_dnd_event(bool is_active);

//! Hide the modal notification window when the privacy lock engages. The
//! notification stays in history; new ones are skipped while privacy is on.
void notification_window_handle_privacy_lock(bool locked);

void notification_window_add_notification_by_id(Uuid *id);

void notification_window_focus_notification(Uuid *id, bool animated);

void app_notification_window_add_new_notification_by_id(Uuid *id);

void app_notification_window_remove_notification_by_id(Uuid *id);

//! Opens the full notification window for a notification that was shown as a watchface strip.
//! It does not vibrate or light the screen again.
void notification_window_show_from_strip(const Uuid *id);
