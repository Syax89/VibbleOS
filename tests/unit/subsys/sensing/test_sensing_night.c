/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <string.h>

#include <pbl/drivers/sensor/driver.h>
#include <pbl/kernel/time.h>
#include <pbl/kraepelin/kraepelin.h>
#include <pbl/sensing/sensing.h>
#include <pbl/util/byteorder.h>
#include <pbl/util/size.h>

#include <fake_mutex.h>
#include <fake_pbl_malloc.h>
#include <pbl_test.h>

struct pbl_workq pbl_sys_workq_high;
static struct pbl_work *s_work;

void pbl_work_init(struct pbl_work *work, pbl_work_fn_t fn) {
  *work = (struct pbl_work)PBL_WORK_INITIALIZER(fn);
}

bool pbl_work_submit(struct pbl_workq *q, struct pbl_work *work) {
  bool queued = s_work == nullptr;

  s_work = work;
  return queued;
}

static void prv_run_work(void) {
  struct pbl_work *work = s_work;

  s_work = nullptr;
  if (work != nullptr) {
    work->fn(work);
  }
}

// Fake accelerometer in mG, as the LSM6DSO driver reports it. The part is set to 50 Hz but
// samples at 52 Hz, so the driver sends one frame per batch with a jittery measured interval.
#define FRAME_SIZE 6U
#define BATCH_MAX  32U

static const struct pbl_sensor_chan s_chans[] = {
  PBL_SENSOR_CHAN(PBL_SENSOR_ACCEL, PBL_SENSOR_MOD_X, 0, PBL_SENSOR_FMT_S16_LE, 1, 1, 0, 0),
  PBL_SENSOR_CHAN(PBL_SENSOR_ACCEL, PBL_SENSOR_MOD_Y, 2, PBL_SENSOR_FMT_S16_LE, 1, 1, 0, 0),
  PBL_SENSOR_CHAN(PBL_SENSOR_ACCEL, PBL_SENSOR_MOD_Z, 4, PBL_SENSOR_FMT_S16_LE, 1, 1, 0, 0),
};

static int prv_read(const struct pbl_sensor *sensor, enum pbl_sensor_type type,
                    struct pbl_sensor_frame *frame) {
  return -ENODATA;
}

static int prv_attr_set(const struct pbl_sensor *sensor, struct pbl_sensor_chan_spec spec,
                        enum pbl_sensor_attr attr, int32_t *val) {
  switch (attr) {
    case PBL_SENSOR_ATTR_SAMPLING_FREQUENCY:
      if (*val == 0) {
        return 0;
      }
      // The part is set to 50 Hz but samples at 52 Hz.
      *val = pbl_sensor_us_to_mhz(19230U);
      return 0;
    case PBL_SENSOR_ATTR_REPORT_LATENCY:
      return 0;
    default:
      return -ENOTSUP;
  }
}

static int prv_attr_get(const struct pbl_sensor *sensor, struct pbl_sensor_chan_spec spec,
                        enum pbl_sensor_attr attr, int32_t *val) {
  if (attr != PBL_SENSOR_ATTR_BATCH_MAX) {
    return -ENOTSUP;
  }

  *val = BATCH_MAX;
  return 0;
}

static int prv_set_event(const struct pbl_sensor *sensor, enum pbl_sensor_event_type type,
                         bool on) {
  return 0;
}

static const struct pbl_sensor_ops s_ops = {
  .read = prv_read,
  .attr_set = prv_attr_set,
  .attr_get = prv_attr_get,
  .set_event = prv_set_event,
};

PBL_SENSOR_STREAM_STATE_DEFINE(s_imu, 2, BATCH_MAX * FRAME_SIZE);
static const struct pbl_sensor s_imu =
    PBL_SENSOR_INIT(s_imu, "imu", nullptr, &s_ops, s_chans, 0, PBL_SENSOR_MOUNT_IDENTITY);

static uint64_t s_now_us;
static uint32_t s_feed_index;

static void prv_feed_one(uint32_t interval_us) {
  pbl_sensor_lock(&s_imu);

  uint8_t *data = pbl_sensor_buf_alloc(&s_imu, nullptr);
  pbl_test_assert(data != nullptr);
  // A still wrist: 1 G on Z, no movement.
  pbl_put_le16(0U, &data[0]);
  pbl_put_le16(0U, &data[2]);
  pbl_put_le16(1000U, &data[4]);

  s_now_us += interval_us;
  pbl_sensor_report(&s_imu, &(const struct pbl_sensor_batch){
                              .data = data,
                              .chans = s_chans,
                              .num_chans = PBL_ARRAY_SIZE(s_chans),
                              .stride = FRAME_SIZE,
                              .num_frames = 1U,
                              .timestamp_us = s_now_us - interval_us,
                              .interval_us = interval_us,
                            });

  pbl_sensor_unlock(&s_imu);
  prv_run_work();
}

static int s_watchface_reads;
static struct pbl_sensing_client s_watchface;

static bool prv_watchface_notify(struct pbl_sensing_client *client) {
  int32_t frame[3];

  pbl_test_assert_eq(pbl_sensing_read(client, frame, 1U, nullptr), 1);
  pbl_test_assert_eq(frame[2], 1000);
  pbl_sensing_arm(client, 1U);
  s_watchface_reads++;
  return true;
}

static int s_activity_notifications;
static struct pbl_sensing_client s_activity;

static bool prv_activity_notify(struct pbl_sensing_client *client) {
  s_activity_notifications++;
  return true;
}

typedef struct {
  time_t start_utc;
  uint32_t len_sec;
  bool ongoing;
} SleepSessionSeen;

static int s_ongoing_sleep_sessions;
static int s_final_sleep_sessions;
static int s_deleted_sleep_sessions;
static SleepSessionSeen s_last_final_sleep;

static void prv_session_cb(void *context, enum pbl_kraepelin_activity activity_type,
                           time_t start_utc, uint32_t len_sec, bool ongoing, bool delete,
                           uint32_t steps, uint32_t resting_calories, uint32_t active_calories,
                           uint32_t distance_mm) {
  if (activity_type != PBL_KRAEPELIN_ACTIVITY_SLEEP) {
    return;
  }

  if (delete) {
    s_deleted_sleep_sessions++;
  } else if (ongoing) {
    s_ongoing_sleep_sessions++;
  } else {
    s_final_sleep_sessions++;
    s_last_final_sleep = (SleepSessionSeen){
      .start_utc = start_utc,
      .len_sec = len_sec,
      .ongoing = ongoing,
    };
  }
}

#define EPOCHS_PER_MINUTE 12U
#define NIGHT_MINUTES     75U
// 52 source frames a second, with room for the decimated batches to line up.
#define MAX_SOURCE_FRAMES (80U * 60U * 52U)

PBL_TEST_SETUP(sensing_night) {
  static bool s_init;

  if (!s_init) {
    pbl_test_assert_eq(pbl_device_init(&s_imu.dev), 0);
    s_init = true;
  }

  s_work = nullptr;
  s_now_us = 0;
  s_feed_index = 0;
  s_watchface_reads = 0;
  s_activity_notifications = 0;
  s_ongoing_sleep_sessions = 0;
  s_final_sleep_sessions = 0;
  s_deleted_sleep_sessions = 0;
  memset(&s_last_final_sleep, 0, sizeof(s_last_final_sleep));
  memset(&s_watchface, 0, sizeof(s_watchface));
  memset(&s_activity, 0, sizeof(s_activity));
}

PBL_TEST_TEARDOWN(sensing_night) {
  pbl_sensing_client_remove(&s_watchface);
  pbl_sensing_client_remove(&s_activity);
  pbl_sensing_suspend(&s_imu, false);
}

PBL_TEST(sensing_night, a_busy_watchface_still_records_a_night_of_sleep) {
  struct pbl_kraepelin *kalg = pbl_zalloc(pbl_kraepelin_state_size());
  pbl_test_assert(kalg != nullptr);
  pbl_test_assert(pbl_kraepelin_init(kalg, nullptr, nullptr));

  // The watchface asks 50 Hz one frame at a time, as CoreTimely does.
  s_watchface = (struct pbl_sensing_client){
    .sensor = &s_imu,
    .type = PBL_SENSOR_ACCEL,
    .scale = 1U,
    .frequency_mhz = 50000U,
    .batch = 1U,
    .notify = prv_watchface_notify,
  };
  pbl_test_assert_eq(pbl_sensing_client_add(&s_watchface), 0);
  pbl_sensing_arm(&s_watchface, 1U);

  // Activity reads 25 Hz in 5 second batches.
  s_activity = (struct pbl_sensing_client){
    .sensor = &s_imu,
    .type = PBL_SENSOR_ACCEL,
    .scale = 1U,
    .frequency_mhz = 25000U,
    .batch = 125U,
    .notify = prv_activity_notify,
  };
  pbl_test_assert_eq(pbl_sensing_client_add(&s_activity), 0);
  pbl_sensing_arm(&s_activity, 125U);

  unsigned int epochs = 0U;
  unsigned int minutes = 0U;
  unsigned int frames = 0U;
  time_t utc = 1767222000; // 23:00 UTC, a night start
  const time_t start_utc = utc;

  while (minutes < NIGHT_MINUTES && frames < MAX_SOURCE_FRAMES) {
    const uint32_t interval_us = (s_feed_index++ % 2U == 0U) ? 19229U : 19231U;

    frames++;

    prv_feed_one(interval_us);

    while (pbl_sensing_available(&s_activity) >= 125U) {
      int32_t xyz[125][3];
      struct pbl_kraepelin_sample samples[125];
      uint32_t consumed = 0U;

      pbl_test_assert_eq(pbl_sensing_read(&s_activity, &xyz[0][0], 125U, nullptr), 125);
      for (size_t i = 0U; i < PBL_ARRAY_SIZE(samples); i++) {
        samples[i].x = (int16_t)xyz[i][0];
        samples[i].y = (int16_t)xyz[i][1];
        samples[i].z = (int16_t)xyz[i][2];
      }
      (void)pbl_kraepelin_analyze_samples(kalg, samples, PBL_ARRAY_SIZE(samples), &consumed);
      pbl_test_assert_eq(consumed, 125U);
      pbl_sensing_arm(&s_activity, 125U);

      if (++epochs < EPOCHS_PER_MINUTE) {
        continue;
      }
      epochs = 0U;
      utc += PBL_SEC_PER_MIN;
      minutes++;

      uint16_t vmc;
      uint8_t orientation;
      bool still;
      pbl_kraepelin_minute_stats(kalg, &vmc, &orientation, &still);
      // The watch is on the wrist: a heart-rate reading proves it while the arm is still.
      pbl_kraepelin_set_worn_minute(kalg, true);
      pbl_kraepelin_activities_update(kalg, utc, 0U, vmc, orientation, false, 0U, 0U, 0U, false,
                                      prv_session_cb, nullptr);
    }
  }

  // Waking up ends and extends the session if it is valid.
  uint16_t vmc;
  uint8_t orientation;
  bool still;
  pbl_kraepelin_minute_stats(kalg, &vmc, &orientation, &still);
  pbl_kraepelin_set_worn_minute(kalg, true);
  pbl_kraepelin_activities_update(kalg, utc, 0U, vmc, orientation, false, 0U, 0U, 0U, true,
                                  prv_session_cb, nullptr);

  pbl_test_assert_eq(minutes, NIGHT_MINUTES);
  pbl_test_assert_eq(s_deleted_sleep_sessions, 0);
  pbl_test_assert(s_ongoing_sleep_sessions > 0);
  pbl_test_assert_eq(s_final_sleep_sessions, 1);
  pbl_test_assert(s_last_final_sleep.len_sec >= 60U * 60U);
  pbl_test_assert(s_last_final_sleep.start_utc >= start_utc);
  pbl_test_assert(s_last_final_sleep.start_utc < start_utc + 10U * 60U);
  pbl_test_assert(s_watchface_reads > 0);

  pbl_sensing_client_remove(&s_watchface);
  pbl_sensing_client_remove(&s_activity);
  pbl_free(kalg);
}
