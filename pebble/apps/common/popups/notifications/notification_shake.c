/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include "notification_shake.h"

void notification_shake_arm(NotificationShake *shake, uint64_t now_ms) {
  *shake = (NotificationShake){
    .armed_at_ms = now_ms + NOTIFICATION_SHAKE_ARM_DELAY_MS,
  };
}

bool notification_shake_detected(NotificationShake *shake, uint64_t now_ms) {
  if (now_ms < shake->armed_at_ms) {
    return false;
  }

  const uint64_t gap_ms = now_ms - shake->first_shake_ms;
  if (shake->first_shake_ms == 0 || gap_ms > NOTIFICATION_SHAKE_MAX_GAP_MS) {
    shake->first_shake_ms = now_ms;
    return false;
  }
  if (gap_ms < NOTIFICATION_SHAKE_MIN_GAP_MS) {
    return false;
  }

  shake->first_shake_ms = 0;
  return true;
}
