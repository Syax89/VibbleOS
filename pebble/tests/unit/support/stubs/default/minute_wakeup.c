/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/services/minute_wakeup.h>

bool PBL_WEAK minute_wakeup_subscribe(MinuteWakeupCallback callback, void *data) {
  return true;
}

bool PBL_WEAK minute_wakeup_unsubscribe(MinuteWakeupCallback callback, void *data) {
  return true;
}
