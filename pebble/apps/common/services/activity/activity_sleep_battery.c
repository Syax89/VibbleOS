/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <string.h>

#include <pbl/fs/fs.h>
#include <pbl/kernel/compiler.h>
#include <pbl/kernel/mutex.h>
#include <pbl/logging/logging.h>
#include <pbl/settings/settings.h>
#include <pbl/util/time.h>

#include <pebble/services/activity/activity_sleep_battery.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/services/time.h>

PBL_LOG_MODULE_DECLARE(service_activity, CONFIG_SERVICE_ACTIVITY_LOG_LEVEL);

#define SLEEP_BATTERY_FILE_NAME "/sleep_battery"
#define SLEEP_BATTERY_FILE_SIZE 256
#define SLEEP_BATTERY_VERSION   1

//! The same regular sleep night can be split into more than one session within this gap.
#define SAME_NIGHT_MAX_GAP_SEC (20 * PBL_SEC_PER_HOUR)

#define SLOT_HAS_START_VALUE (1U << 0)
#define SLOT_HAS_END_VALUE   (1U << 1)
#define SLOT_CHARGING_SEEN   (1U << 2)
#define SLOT_ACTIVE          (1U << 3)
#define SLOT_ENDED           (1U << 4)
//! Sleep started in the daytime hours (12:00-21:00): a nap may be relabeled later, and it is
//! never a continuation of the night. Its slot is kept until the next night replaces it.
#define SLOT_DAYTIME         (1U << 5)

static PBL_MUTEX_DEFINE(s_sleep_battery_mutex);
static const uint32_t s_key = 0x534c4231;

//! A charger event only needs to read /sleep_battery until it knows there is no active sleep
//! slot, or that this slot already recorded the charger. start() and end() reset it.
static bool s_charger_event_needs_load = true;

typedef struct PBL_PACKED {
  uint8_t flags;
  uint8_t start_percent;
  uint8_t end_percent;
  uint8_t reserved;
  uint32_t day;
  uint32_t start_utc;
  uint32_t end_utc;
} SleepBatterySlot;

typedef struct PBL_PACKED {
  uint16_t version;
  SleepBatterySlot current;
  SleepBatterySlot previous;
} SleepBatteryRecord;

_Static_assert(sizeof(SleepBatteryRecord) <= PBL_SETTINGS_VAL_MAX_LEN,
               "Sleep battery record must fit one settings value");

typedef enum {
  SleepBatteryLoad_Ok,
  //! No valid record yet (new file or another version); an error means a retry may succeed.
  SleepBatteryLoad_Absent,
  SleepBatteryLoad_Error,
} SleepBatteryLoadResult;

static SleepBatteryLoadResult prv_load(SleepBatteryRecord *record) {
  struct pbl_settings_file file;
  int ret = pbl_settings_open(&file, SLEEP_BATTERY_FILE_NAME, SLEEP_BATTERY_FILE_SIZE);
  if (ret != 0) {
    return SleepBatteryLoad_Error;
  }
  ret = pbl_settings_get(&file, &s_key, sizeof(s_key), record, sizeof(*record));
  pbl_settings_close(&file);
  if ((ret == 0) && (record->version == SLEEP_BATTERY_VERSION)) {
    return SleepBatteryLoad_Ok;
  }
  if ((ret == -ENOENT) || (ret == 0)) {
    return SleepBatteryLoad_Absent;
  }
  return SleepBatteryLoad_Error;
}

static bool prv_save(const SleepBatteryRecord *record) {
  struct pbl_settings_file file;
  if (pbl_settings_open(&file, SLEEP_BATTERY_FILE_NAME, SLEEP_BATTERY_FILE_SIZE) != 0) {
    return false;
  }
  SleepBatteryRecord copy = *record;
  copy.version = SLEEP_BATTERY_VERSION;
  const int ret = pbl_settings_set(&file, &s_key, sizeof(s_key), &copy, sizeof(copy));
  pbl_settings_close(&file);
  return ret == 0;
}

static bool prv_slot_has_data(const SleepBatterySlot *slot) {
  return (slot->flags & (SLOT_HAS_START_VALUE | SLOT_HAS_END_VALUE | SLOT_ACTIVE | SLOT_ENDED |
                         SLOT_DAYTIME)) != 0;
}

static bool prv_slot_is_active(const SleepBatterySlot *slot) {
  return ((slot->flags & SLOT_ACTIVE) != 0) && ((slot->flags & SLOT_ENDED) == 0);
}

static bool prv_is_daytime_start(time_t start_utc) {
  // Same primary daytime bounds used when a finished sleep session is relabeled as a nap.
  const uint16_t minute_of_day = time_util_get_minute_of_day(start_utc);
  return (minute_of_day >= 12 * 60) && (minute_of_day < 21 * 60);
}

static bool prv_same_night(const SleepBatterySlot *slot, time_t start_utc, time_t now_utc) {
  if (slot->start_utc == 0) {
    return false;
  }
  const time_t previous = pbl_time_from_low32(slot->start_utc, now_utc);
  if (start_utc < previous) {
    return false;
  }
  if (start_utc == previous) {
    // Repeated start calls for the session already being tracked.
    return true;
  }
  // A daytime sleep is separate from the night, both as the tracked slot and as the new start.
  if ((slot->flags & SLOT_DAYTIME) || prv_is_daytime_start(start_utc)) {
    return false;
  }
  return (start_utc - previous) < SAME_NIGHT_MAX_GAP_SEC;
}

static bool prv_read_battery(uint8_t *percent) {
  const PreciseBatteryChargeState state = battery_get_precise_charge_state();
  if (state.is_plugged || (state.pct == 0) || (state.pct > 100)) {
    return false;
  }
  *percent = state.pct;
  return true;
}

//! A sleep session that began before this boot was recovered, not recognized now: its start
//! level was lost with the previous boot and must not be replaced by the current level.
static bool prv_start_is_fresh(time_t start_utc, time_t now_utc) {
  const time_t boot_utc = now_utc - (time_t)time_get_uptime_seconds();
  return (start_utc >= boot_utc) && (start_utc <= now_utc);
}

void activity_sleep_battery_start(time_t start_utc) {
  const time_t now = pbl_realtime();
  SleepBatteryRecord record;
  pbl_mutex_lock(&s_sleep_battery_mutex, PBL_FOREVER);
  const bool loaded = prv_load(&record) == SleepBatteryLoad_Ok;
  if (!loaded) {
    memset(&record, 0, sizeof(record));
  }

  if (loaded && prv_same_night(&record.current, start_utc, now)) {
    if (prv_slot_is_active(&record.current)) {
      // Already tracking this night, and its start level is already decided (or lost).
      pbl_mutex_unlock(&s_sleep_battery_mutex);
      return;
    }
    // A later session of the same night after a brief wake: keep the first start, its level and
    // any charger seen, and wait for the final end.
    record.current.flags &= (uint8_t)~(SLOT_ENDED | SLOT_HAS_END_VALUE);
    record.current.flags |= SLOT_ACTIVE;
    record.current.end_percent = 0;
    record.current.end_utc = 0;
    record.current.day = 0;
  } else {
    if (loaded && prv_slot_has_data(&record.current) &&
        (record.current.flags & SLOT_DAYTIME) == 0) {
      record.previous = record.current;
    }
    memset(&record.current, 0, sizeof(record.current));
    record.current.start_utc = (uint32_t)start_utc;
    record.current.flags =
        SLOT_ACTIVE | (prv_is_daytime_start(start_utc) ? SLOT_DAYTIME : 0);
    const PreciseBatteryChargeState state = battery_get_precise_charge_state();
    if (state.is_plugged) {
      record.current.flags |= SLOT_CHARGING_SEEN;
    } else if (prv_start_is_fresh(start_utc, now)) {
      uint8_t percent;
      if (prv_read_battery(&percent)) {
        record.current.flags |= SLOT_HAS_START_VALUE;
        record.current.start_percent = percent;
      }
    }
  }

  (void)prv_save(&record);
  s_charger_event_needs_load = true;
  pbl_mutex_unlock(&s_sleep_battery_mutex);
}

void activity_sleep_battery_end(time_t end_utc) {
  SleepBatteryRecord record;
  pbl_mutex_lock(&s_sleep_battery_mutex, PBL_FOREVER);
  const bool loaded = prv_load(&record) == SleepBatteryLoad_Ok;
  if (!loaded) {
    memset(&record, 0, sizeof(record));
  }

  if ((record.current.flags & SLOT_ACTIVE) == 0) {
    // The start record was lost (e.g. before a reboot): keep the end alone, with no start.
    if (prv_slot_has_data(&record.current) && (record.current.flags & SLOT_DAYTIME) == 0) {
      record.previous = record.current;
    }
    memset(&record.current, 0, sizeof(record.current));
  }

  record.current.end_utc = (uint32_t)end_utc;
  record.current.day = time_util_get_day(end_utc);
  record.current.flags &= (uint8_t)~(SLOT_ACTIVE | SLOT_HAS_END_VALUE | SLOT_ENDED);
  record.current.flags |= SLOT_ENDED;
  uint8_t percent;
  if (((record.current.flags & SLOT_CHARGING_SEEN) == 0) && prv_read_battery(&percent)) {
    record.current.flags |= SLOT_HAS_END_VALUE;
    record.current.end_percent = percent;
  }
  (void)prv_save(&record);
  s_charger_event_needs_load = true;
  pbl_mutex_unlock(&s_sleep_battery_mutex);
}

void activity_sleep_battery_charger_plugged(void) {
  pbl_mutex_lock(&s_sleep_battery_mutex, PBL_FOREVER);
  if (s_charger_event_needs_load) {
    SleepBatteryRecord record;
    // Called at every battery event on the charger: read once per sleep slot, and write only
    // the first time. An absent file means there is no active slot until start() creates one;
    // a read error is retried on the next event.
    const SleepBatteryLoadResult load = prv_load(&record);
    if (load == SleepBatteryLoad_Ok) {
      if (prv_slot_is_active(&record.current)) {
        const uint8_t flags =
            (uint8_t)((record.current.flags | SLOT_CHARGING_SEEN) & ~SLOT_HAS_END_VALUE);
        if (flags != record.current.flags) {
          record.current.flags = flags;
          // If the write fails, leave the flag set so the next battery event retries.
          if (prv_save(&record)) {
            s_charger_event_needs_load = false;
          }
        } else {
          s_charger_event_needs_load = false;
        }
      } else {
        s_charger_event_needs_load = false;
      }
    } else if (load == SleepBatteryLoad_Absent) {
      s_charger_event_needs_load = false;
    }
  }
  pbl_mutex_unlock(&s_sleep_battery_mutex);
}

static bool prv_match_slot(const SleepBatterySlot *slot, uint32_t day, time_t night_start_utc,
                           time_t night_end_utc) {
  if (((slot->flags & SLOT_ENDED) == 0) || (slot->day != day) ||
      (slot->end_utc != (uint32_t)night_end_utc)) {
    return false;
  }
  // A record whose start was lost still carries the end for the matching night.
  return (slot->start_utc == 0) || (slot->start_utc == (uint32_t)night_start_utc);
}

bool activity_sleep_battery_get(uint32_t day, time_t night_start_utc, time_t night_end_utc,
                                ActivitySleepBattery *out) {
  if (!out) {
    return false;
  }
  *out = (ActivitySleepBattery){};

  SleepBatteryRecord record;
  pbl_mutex_lock(&s_sleep_battery_mutex, PBL_FOREVER);
  const bool loaded = prv_load(&record) == SleepBatteryLoad_Ok;
  pbl_mutex_unlock(&s_sleep_battery_mutex);
  if (!loaded) {
    return false;
  }

  const SleepBatterySlot *slot = nullptr;
  if (prv_match_slot(&record.current, day, night_start_utc, night_end_utc)) {
    slot = &record.current;
  } else if (prv_match_slot(&record.previous, day, night_start_utc, night_end_utc)) {
    slot = &record.previous;
  }
  if (!slot) {
    return false;
  }
  if ((slot->flags & SLOT_HAS_START_VALUE) != 0) {
    out->has_start = true;
    out->start_percent = slot->start_percent;
  }
  if ((slot->flags & SLOT_HAS_END_VALUE) != 0) {
    out->has_end = true;
    out->end_percent = slot->end_percent;
  }
  return true;
}
