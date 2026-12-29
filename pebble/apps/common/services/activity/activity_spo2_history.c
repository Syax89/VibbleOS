/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <inttypes.h>
#include <stddef.h>
#include <string.h>

#include <pbl/fs/fs.h>
#include <pbl/kernel/compiler.h>
#include <pbl/kernel/malloc.h>
#include <pbl/kernel/mutex.h>
#include <pbl/logging/logging.h>
#include <pbl/settings/settings.h>
#include <pbl/util/math.h>
#include <pbl/util/size.h>
#include <pbl/util/units.h>

#include <pebble/services/activity/activity_spo2_history.h>
#include <pebble/services/time.h>

PBL_LOG_MODULE_DECLARE(service_activity, CONFIG_SERVICE_ACTIVITY_LOG_LEVEL);

#define ACTIVITY_SPO2_HISTORY_FILE_NAME     "/spo2_history"
#define ACTIVITY_SPO2_HISTORY_FILE_MAX_SIZE 4096

#define ACTIVITY_SPO2_HISTORY_VERSION_V1      1U
#define ACTIVITY_SPO2_HISTORY_VERSION         2U
#define ACTIVITY_SPO2_HISTORY_V1_MAX_READINGS 192U

static PBL_MUTEX_DEFINE(s_spo2_history_mutex);

static const uint32_t s_history_key = 0x53504f32;

//! Watch-only persistent copy of today's SpO2 readings
typedef struct PBL_PACKED {
  uint16_t version;
  uint32_t day;   //!< Local day index, time_util_get_day()
  uint16_t count; //!< Total accepted readings today (may exceed num_readings when full)
  uint8_t min_percent;
  uint8_t max_percent;
  uint16_t num_readings;
  uint32_t last_utc_sec;
  uint8_t last_percent;
  ActivitySpO2Reading readings[ACTIVITY_SPO2_HISTORY_MAX_READINGS];
} ActivitySpO2HistoryRecord;

//! Previous layout, kept to carry today's readings over when the archive grows.
typedef struct PBL_PACKED {
  uint16_t version;
  uint32_t day;
  uint16_t count;
  uint8_t min_percent;
  uint8_t max_percent;
  uint16_t num_readings;
  uint32_t last_utc_sec;
  uint8_t last_percent;
  ActivitySpO2Reading readings[ACTIVITY_SPO2_HISTORY_V1_MAX_READINGS];
} ActivitySpO2HistoryRecordV1;

_Static_assert(sizeof(ActivitySpO2Reading) == 5, "ActivitySpO2Reading must stay 5 bytes");
_Static_assert(sizeof(ActivitySpO2HistoryRecord) <= PBL_SETTINGS_VAL_MAX_LEN,
               "SpO2 history must fit one settings value");
_Static_assert(offsetof(ActivitySpO2HistoryRecord, readings) ==
                   offsetof(ActivitySpO2HistoryRecordV1, readings),
               "SpO2 history v1 and v2 share the same header layout");

static bool prv_load_record(struct pbl_settings_file *file, ActivitySpO2HistoryRecord *record) {
  if (pbl_settings_get(file, &s_history_key, sizeof(s_history_key), record, sizeof(*record)) == 0 &&
      record->version == ACTIVITY_SPO2_HISTORY_VERSION) {
    return true;
  }

  // Upgrade in place: the v1 header and readings are the prefix of the v2 layout, so reading
  // the smaller record straight into record keeps the large temporary off the small task stack.
  if (pbl_settings_get(file, &s_history_key, sizeof(s_history_key), record,
                       sizeof(ActivitySpO2HistoryRecordV1)) != 0 ||
      record->version != ACTIVITY_SPO2_HISTORY_VERSION_V1) {
    return false;
  }

  const uint16_t num_readings =
      PBL_MIN(record->num_readings, (uint16_t)ACTIVITY_SPO2_HISTORY_V1_MAX_READINGS);
  memset(&record->readings[num_readings], 0,
         (ACTIVITY_SPO2_HISTORY_MAX_READINGS - num_readings) * sizeof(ActivitySpO2Reading));
  record->num_readings = num_readings;
  record->version = ACTIVITY_SPO2_HISTORY_VERSION;
  return true;
}

static void prv_init_record(ActivitySpO2HistoryRecord *record, uint32_t day) {
  memset(record, 0, sizeof(*record));
  record->version = ACTIVITY_SPO2_HISTORY_VERSION;
  record->day = day;
}

static void prv_recompute_range(ActivitySpO2HistoryRecord *record) {
  uint8_t min = UINT8_MAX;
  uint8_t max = 0;
  for (uint16_t i = 0; i < record->num_readings; i++) {
    const uint8_t percent = record->readings[i].percent;
    if (percent == 0 || percent > 100) {
      continue;
    }
    min = PBL_MIN(min, percent);
    max = PBL_MAX(max, percent);
  }
  if (max == 0) {
    record->min_percent = 0;
    record->max_percent = 0;
  } else {
    record->min_percent = min;
    record->max_percent = max;
  }
}

bool activity_spo2_history_record(uint8_t percent, time_t utc_sec, time_t window_start_utc) {
  if (percent == 0 || percent > 100) {
    return false;
  }
  if (window_start_utc <= 0) {
    window_start_utc = utc_sec;
  }

  pbl_mutex_lock(&s_spo2_history_mutex, PBL_FOREVER);

  // The record is larger than the task stacks can hold, so keep it on the heap.
  ActivitySpO2HistoryRecord *record = pbl_malloc(sizeof(*record));
  if (!record) {
    pbl_mutex_unlock(&s_spo2_history_mutex);
    PBL_LOG_WRN("Unable to allocate SpO2 history");
    return false;
  }

  struct pbl_settings_file file;
  if (pbl_settings_open(&file, ACTIVITY_SPO2_HISTORY_FILE_NAME,
                        ACTIVITY_SPO2_HISTORY_FILE_MAX_SIZE) != 0) {
    pbl_free(record);
    pbl_mutex_unlock(&s_spo2_history_mutex);
    return false;
  }

  const uint32_t today = time_util_get_day(utc_sec);
  const bool loaded = prv_load_record(&file, record);
  if (!loaded || record->day != today) {
    prv_init_record(record, today);
  }

  const uint32_t stored_utc = (uint32_t)utc_sec;
  const uint32_t window_start = (uint32_t)window_start_utc;
  // The previous reading belongs to this window if it was taken after the window opened.
  // Comparing times alone would merge a new measurement started right after the old one.
  const bool same_window =
      (record->count > 0) && (record->last_utc_sec != 0) && (record->last_utc_sec >= window_start);

  bool changed = false;
  if (same_window) {
    // Same measurement window: keep one entry, preferring the later high-confidence value
    // when it was stored. Once the archive is full, keep the first value of the window.
    const bool last_is_stored =
        (record->num_readings > 0) &&
        (record->num_readings <= ACTIVITY_SPO2_HISTORY_MAX_READINGS) &&
        (record->readings[record->num_readings - 1].utc_sec == record->last_utc_sec);
    if (last_is_stored) {
      record->readings[record->num_readings - 1].utc_sec = stored_utc;
      record->readings[record->num_readings - 1].percent = percent;
      record->last_utc_sec = stored_utc;
      record->last_percent = percent;
      prv_recompute_range(record);
      changed = true;
    }
  } else {
    if (record->count < UINT16_MAX) {
      record->count++;
    }
    if (record->count == 1) {
      record->min_percent = percent;
      record->max_percent = percent;
    } else {
      record->min_percent = PBL_MIN(record->min_percent, percent);
      record->max_percent = PBL_MAX(record->max_percent, percent);
    }
    record->last_utc_sec = stored_utc;
    record->last_percent = percent;
    if (record->num_readings < ACTIVITY_SPO2_HISTORY_MAX_READINGS) {
      record->readings[record->num_readings++] = (ActivitySpO2Reading){
        .utc_sec = stored_utc,
        .percent = percent,
      };
    }
    changed = true;
  }

  int ret = 0;
  if (changed) {
    ret = pbl_settings_set(&file, &s_history_key, sizeof(s_history_key), record, sizeof(*record));
  }
  pbl_settings_close(&file);
  pbl_free(record);
  pbl_mutex_unlock(&s_spo2_history_mutex);

  if (ret != 0) {
    PBL_LOG_WRN("Unable to save SpO2 history (%d)", ret);
    return false;
  }
  return true;
}

bool activity_spo2_history_get(ActivitySpO2History *history, time_t now_utc) {
  if (!history) {
    return false;
  }
  *history = (ActivitySpO2History){};

  pbl_mutex_lock(&s_spo2_history_mutex, PBL_FOREVER);

  // The record is larger than the task stacks can hold, so keep it on the heap.
  ActivitySpO2HistoryRecord *record = pbl_malloc(sizeof(*record));
  if (!record) {
    pbl_mutex_unlock(&s_spo2_history_mutex);
    return false;
  }

  struct pbl_settings_file file;
  if (pbl_settings_open(&file, ACTIVITY_SPO2_HISTORY_FILE_NAME,
                        ACTIVITY_SPO2_HISTORY_FILE_MAX_SIZE) != 0) {
    pbl_free(record);
    pbl_mutex_unlock(&s_spo2_history_mutex);
    return false;
  }

  const bool loaded = prv_load_record(&file, record);
  pbl_settings_close(&file);
  pbl_mutex_unlock(&s_spo2_history_mutex);

  if (loaded && record->day == time_util_get_day(now_utc)) {
    const uint16_t num_readings =
        PBL_MIN(record->num_readings, (uint16_t)ACTIVITY_SPO2_HISTORY_MAX_READINGS);
    history->count = PBL_MAX(record->count, num_readings);
    history->min_percent = record->min_percent;
    history->max_percent = record->max_percent;
    history->num_readings = num_readings;
    history->last_utc_sec = record->last_utc_sec;
    history->last_percent = record->last_percent;
    if (num_readings > 0) {
      memcpy(history->readings, record->readings, num_readings * sizeof(ActivitySpO2Reading));
      if (history->last_percent == 0) {
        history->last_percent = record->readings[num_readings - 1].percent;
        history->last_utc_sec = record->readings[num_readings - 1].utc_sec;
      }
    }
  }
  pbl_free(record);
  return true;
}

bool activity_spo2_history_get_last(ActivitySpO2Reading *last) {
  if (!last) {
    return false;
  }
  *last = (ActivitySpO2Reading){};

  pbl_mutex_lock(&s_spo2_history_mutex, PBL_FOREVER);

  struct pbl_settings_file file;
  if (pbl_settings_open(&file, ACTIVITY_SPO2_HISTORY_FILE_NAME,
                        ACTIVITY_SPO2_HISTORY_FILE_MAX_SIZE) != 0) {
    pbl_mutex_unlock(&s_spo2_history_mutex);
    return false;
  }

  // Only the fields before the readings are needed, which spares the caller's stack
  uint8_t header[offsetof(ActivitySpO2HistoryRecord, readings)];
  const int ret =
      pbl_settings_get(&file, &s_history_key, sizeof(s_history_key), header, sizeof(header));
  pbl_settings_close(&file);
  pbl_mutex_unlock(&s_spo2_history_mutex);

  if (ret != 0) {
    return false;
  }
  uint16_t version;
  uint32_t utc_sec;
  uint8_t percent;
  memcpy(&version, header + offsetof(ActivitySpO2HistoryRecord, version), sizeof(version));
  memcpy(&utc_sec, header + offsetof(ActivitySpO2HistoryRecord, last_utc_sec), sizeof(utc_sec));
  memcpy(&percent, header + offsetof(ActivitySpO2HistoryRecord, last_percent), sizeof(percent));
  if ((version != ACTIVITY_SPO2_HISTORY_VERSION && version != ACTIVITY_SPO2_HISTORY_VERSION_V1) ||
      (percent == 0) || (utc_sec == 0)) {
    return false;
  }
  *last = (ActivitySpO2Reading){.utc_sec = utc_sec, .percent = percent};
  return true;
}
