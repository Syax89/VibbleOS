/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "dark_mode_updater.h"

#include <pbl/kernel/work.h>
#include <pbl/util/units.h>

#include <pebble/services/clock.h>
#include <pebble/services/minute_wakeup.h>
#include <pebble/shell/prefs.h>
#include <pebble/shell/system_theme.h>

//! Last state announced to dark_mode_chan
static bool s_is_dark;

#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
static struct pbl_wallclock_work s_minute_timer;
#endif

bool dark_mode_schedule_is_active(const DarkModeSchedule *schedule, int minute_of_day) {
  const int start = schedule->from_hour * PBL_MIN_PER_HOUR + schedule->from_minute;
  const int end = schedule->to_hour * PBL_MIN_PER_HOUR + schedule->to_minute;
  // Measure from the start so a window that wraps past midnight needs no special case
  const int since_start = (minute_of_day - start + PBL_MIN_PER_DAY) % PBL_MIN_PER_DAY;
  const int length = (end - start + PBL_MIN_PER_DAY) % PBL_MIN_PER_DAY;
  return since_start < length;
}

#ifdef CONFIG_BACKLIGHT_HAS_COLOR
static bool prv_is_dark_after_sunset(int minute_of_day) {
  // Same sunrise/sunset the night backlight color uses, kept current by the phone
  const uint16_t sunrise = backlight_get_sunrise_minute();
  const uint16_t sunset = backlight_get_sunset_minute();
  if (sunrise >= PBL_MIN_PER_DAY || sunset >= PBL_MIN_PER_DAY) {
    return false;
  }
  const DarkModeSchedule schedule = {
    .from_hour = sunset / PBL_MIN_PER_HOUR,
    .from_minute = sunset % PBL_MIN_PER_HOUR,
    .to_hour = sunrise / PBL_MIN_PER_HOUR,
    .to_minute = sunrise % PBL_MIN_PER_HOUR,
  };
  return dark_mode_schedule_is_active(&schedule, minute_of_day);
}
#endif

static bool prv_follows_clock(DarkMode mode) {
  return mode == DarkModeScheduled || mode == DarkModeSunset;
}

static bool prv_is_dark(void) {
  switch (shell_prefs_get_dark_mode()) {
    case DarkModeOn:
      return true;
    case DarkModeScheduled: {
      DarkModeSchedule schedule;
      shell_prefs_get_dark_mode_schedule(&schedule);
      struct pbl_tm now;
      clock_get_time_tm(&now);
      return dark_mode_schedule_is_active(&schedule, now.tm_hour * PBL_MIN_PER_HOUR + now.tm_min);
    }
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
    case DarkModeSunset: {
      struct pbl_tm now;
      clock_get_time_tm(&now);
      return prv_is_dark_after_sunset(now.tm_hour * PBL_MIN_PER_HOUR + now.tm_min);
    }
#endif
    default:
      return false;
  }
}

static void prv_update(void) {
  const bool is_dark = prv_is_dark();
  if (is_dark == s_is_dark) {
    return;
  }
  s_is_dark = is_dark;
  system_theme_set_dark_mode(is_dark);
  pbl_wire_publish(&dark_mode_chan, nullptr);
}

#if defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
static void prv_minute_callback(void *data) {
  prv_update();
}
#else
static void prv_minute_work_callback(struct pbl_work *work) {
  prv_update();
}
#endif

void dark_mode_updater_prefs_changed(void) {
  prv_update();
  // The schedule has minute resolution, so follow the wall clock's minute
  if (prv_follows_clock(shell_prefs_get_dark_mode())) {
#if defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
    minute_wakeup_subscribe(prv_minute_callback, NULL);
#else
    pbl_wallclock_work_start(&pbl_sys_workq_high, &s_minute_timer, PBL_SEC_PER_MIN, 1);
#endif
  } else {
#if defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
    minute_wakeup_unsubscribe(prv_minute_callback, NULL);
#else
    pbl_wallclock_work_stop(&s_minute_timer);
#endif
  }
}

void dark_mode_updater_init(void) {
#if !defined(CONFIG_VIBBLE_MINUTE_WAKEUPS)
  pbl_wallclock_work_init(&s_minute_timer, prv_minute_work_callback);
#endif
  s_is_dark = prv_is_dark();
  system_theme_set_dark_mode(s_is_dark);
  dark_mode_updater_prefs_changed();
}
