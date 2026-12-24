/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/drivers/sensor.h>
#include <pbl/util/trig.h>

#include <fake_pebble_tasks.h>
#include <fake_work.h>
#include <pbl_test.h>
#include <pebble/applib/accel_service_private.h>
#include <pebble/core/event_loop.h>
#include <pebble/core/task_domains.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/services/ecompass.h>

// The e-compass service as built with the simulated magnetometer, where the host sets the heading.

const struct pbl_sensor *const MAG = (const struct pbl_sensor *)&MAG;

static const struct pbl_sensor_listener *s_listener;

int pbl_sensor_set_listener(const struct pbl_sensor *sensor,
                            const struct pbl_sensor_listener *listener) {
  s_listener = listener;
  return 0;
}

int pbl_sensor_attr_set(const struct pbl_sensor *sensor, struct pbl_sensor_chan_spec spec,
                        enum pbl_sensor_attr attr, int32_t *val) {
  return 0;
}

uint16_t pbl_sensor_num_frames(const struct pbl_sensor_batch *batch, enum pbl_sensor_type type) {
  return batch->num_frames;
}

int pbl_sensor_decode(const struct pbl_sensor *sensor, const struct pbl_sensor_batch *batch,
                      struct pbl_sensor_chan_spec spec, uint32_t scale, uint16_t first,
                      uint16_t count, int32_t *out) {
  out[0] = out[1] = out[2] = 0;
  return 1;
}

static AccelServiceState s_session;

AccelServiceState *accel_session_create(void) {
  return &s_session;
}

void accel_session_delete(AccelServiceState *session) {
}

void accel_session_raw_data_subscribe(AccelServiceState *session, AccelSamplingRate sampling_rate,
                                      uint32_t samples_per_update, AccelRawDataHandler handler) {
}

void accel_session_data_unsubscribe(AccelServiceState *session) {
}

void ecomp_corr_reset(void) {
}

MagCalStatus ecomp_corr_add_raw_mag_sample(int16_t *sample, int16_t *saved_corr,
                                           int16_t *new_corr) {
  return MagCalStatusNoSolution;
}

static struct pbl_wire_domain s_domains[NumPebbleTask];
static unsigned int s_num_headings;
static CompassHeading s_published_heading;
static uint8_t s_published_status;

PebbleTask pebble_task_for_wire_domain(const struct pbl_wire_domain *domain) {
  return (PebbleTask)(domain - s_domains);
}

void pbl_wire_publish(struct pbl_wire_channel *chan, void *data) {
  pbl_test_assert(chan == &ecompass_heading_chan);
  s_num_headings++;
  s_published_heading = ecompass_heading_unpack(data, &s_published_status);
}

struct pbl_workq main_workq;
static struct pbl_work *s_sample_work;

bool pbl_work_submit(struct pbl_workq *q, struct pbl_work *work) {
  s_sample_work = work;
  return true;
}

uint32_t launcher_panic_get_current_error(void) {
  return 0;
}

PreciseBatteryChargeState battery_get_precise_charge_state(void) {
  return (PreciseBatteryChargeState){};
}

void pbl_wire_subscribe(struct pbl_wire_subscriber *subscriber) {
}

PBL_TEST_SETUP(ecompass_sim) {
  s_num_headings = 0;
  s_sample_work = nullptr;
}

PBL_TEST(ecompass_sim, set_heading_is_published_and_kept) {
  ecompass_service_init();
  ecompass_sim_set_heading(TRIG_MAX_ANGLE / 4, CompassStatusCalibrated);

  pbl_test_assert_eq(s_num_headings, 1);
  pbl_test_assert_eq(s_published_heading, TRIG_MAX_ANGLE / 4);
  pbl_test_assert_eq(s_published_status, CompassStatusCalibrated);

  CompassHeadingData data;
  ecompass_get_last_heading(&data);
  pbl_test_assert_eq(data.magnetic_heading, TRIG_MAX_ANGLE / 4);
  pbl_test_assert_eq(data.compass_status, CompassStatusCalibrated);
}

PBL_TEST(ecompass_sim, simulated_field_does_not_overwrite_the_heading) {
  ecompass_service_init();
  ecompass_heading_chan.changed(&s_domains[PebbleTask_App], true);
  ecompass_sim_set_heading(TRIG_MAX_ANGLE / 2, CompassStatusCalibrating);

  const struct pbl_sensor_batch batch = {.num_frames = 1U};
  s_listener->batch(MAG, &batch, s_listener->user_data);
  pbl_test_assert(s_sample_work != nullptr);
  s_sample_work->fn(s_sample_work);

  pbl_test_assert_eq(s_num_headings, 1);
  CompassHeadingData data;
  ecompass_get_last_heading(&data);
  pbl_test_assert_eq(data.magnetic_heading, TRIG_MAX_ANGLE / 2);
  pbl_test_assert_eq(data.compass_status, CompassStatusCalibrating);

  ecompass_heading_chan.changed(&s_domains[PebbleTask_App], false);
}
