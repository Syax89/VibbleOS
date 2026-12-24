/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

//! Shakes are ignored this long after a notification shows: raising the wrist to read it
//! must not close it.
#define NOTIFICATION_SHAKE_ARM_DELAY_MS (1500)
//! Two shakes closer than this are one movement
#define NOTIFICATION_SHAKE_MIN_GAP_MS (100)
//! The second shake must follow the first within this time
#define NOTIFICATION_SHAKE_MAX_GAP_MS (1500)

//! Decides whether shakes are a deliberate request to close the notification on screen
typedef struct NotificationShake {
  uint64_t armed_at_ms;    //!< Shakes before this uptime are ignored
  uint64_t first_shake_ms; //!< Uptime of the first shake of a pair, 0 if none
} NotificationShake;

//! A notification has just shown
void notification_shake_arm(NotificationShake *shake, uint64_t now_ms);

//! A shake was detected. A single bump is not enough.
//! @return true if this shake completes a pair and the notification should close
bool notification_shake_detected(NotificationShake *shake, uint64_t now_ms);
