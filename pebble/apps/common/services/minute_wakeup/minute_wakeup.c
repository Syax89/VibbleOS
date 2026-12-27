/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/kernel/mutex.h>
#include <pbl/kernel/work.h>
#include <pbl/util/units.h>

#include <pebble/services/minute_wakeup.h>

#define MINUTE_WAKEUP_MAX_SUBSCRIBERS 8

typedef struct {
  MinuteWakeupCallback callback;
  void *data;
} MinuteWakeupEntry;

static PBL_MUTEX_DEFINE(s_mutex);
static MinuteWakeupEntry s_subscribers[MINUTE_WAKEUP_MAX_SUBSCRIBERS];
static uint32_t s_num_subscribers;
static struct pbl_wallclock_work s_minute_timer;

static void prv_minute_callback(struct pbl_work *work) {
  MinuteWakeupEntry snapshot[MINUTE_WAKEUP_MAX_SUBSCRIBERS];

  pbl_mutex_lock(&s_mutex, PBL_FOREVER);
  memcpy(snapshot, s_subscribers, sizeof(snapshot));
  pbl_mutex_unlock(&s_mutex);

  // Callbacks may subscribe or unsubscribe themselves, so run them without the lock. Removed
  // entries leave holes, so walk the whole snapshot.
  for (uint32_t i = 0U; i < MINUTE_WAKEUP_MAX_SUBSCRIBERS; i++) {
    if (snapshot[i].callback != NULL) {
      snapshot[i].callback(snapshot[i].data);
    }
  }
}

static void prv_start_timer_locked(void) {
  if (!pbl_wallclock_work_is_running(&s_minute_timer)) {
    pbl_wallclock_work_init(&s_minute_timer, prv_minute_callback);
    pbl_wallclock_work_start(&pbl_sys_workq_high, &s_minute_timer, PBL_SEC_PER_MIN, 1);
  }
}

bool minute_wakeup_subscribe(MinuteWakeupCallback callback, void *data) {
  if (callback == NULL) {
    return false;
  }

  pbl_mutex_lock(&s_mutex, PBL_FOREVER);
  uint32_t free_index = MINUTE_WAKEUP_MAX_SUBSCRIBERS;
  for (uint32_t i = 0U; i < MINUTE_WAKEUP_MAX_SUBSCRIBERS; i++) {
    if (s_subscribers[i].callback == callback && s_subscribers[i].data == data) {
      prv_start_timer_locked();
      pbl_mutex_unlock(&s_mutex);
      return true;
    }
    if (s_subscribers[i].callback == NULL && free_index == MINUTE_WAKEUP_MAX_SUBSCRIBERS) {
      free_index = i;
    }
  }
  if (free_index == MINUTE_WAKEUP_MAX_SUBSCRIBERS) {
    pbl_mutex_unlock(&s_mutex);
    return false;
  }

  s_subscribers[free_index] = (MinuteWakeupEntry){
    .callback = callback,
    .data = data,
  };
  s_num_subscribers++;
  prv_start_timer_locked();
  pbl_mutex_unlock(&s_mutex);
  return true;
}

bool minute_wakeup_unsubscribe(MinuteWakeupCallback callback, void *data) {
  pbl_mutex_lock(&s_mutex, PBL_FOREVER);
  for (uint32_t i = 0U; i < MINUTE_WAKEUP_MAX_SUBSCRIBERS; i++) {
    if (s_subscribers[i].callback == callback && s_subscribers[i].data == data) {
      s_subscribers[i] = (MinuteWakeupEntry){};
      s_num_subscribers--;
      if (s_num_subscribers == 0U) {
        pbl_wallclock_work_stop(&s_minute_timer);
      }
      pbl_mutex_unlock(&s_mutex);
      return true;
    }
  }
  pbl_mutex_unlock(&s_mutex);
  return false;
}

#if UNITTEST
void minute_wakeup_test_fire(void) {
  prv_minute_callback(NULL);
}
#endif
