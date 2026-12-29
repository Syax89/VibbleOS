/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <inttypes.h>
#include <stdint.h>

#include <pebble/core/perf.h>

#ifdef CONFIG_VIBBLE_PERF

#include <pbl/analytics/analytics.h>
#include <pbl/logging/logging.h>
#include <pbl/perf/perf.h>

#include <pebble/services/accel_manager.h>

PBL_LOG_MODULE_DECLARE(vibble_perf, CONFIG_VIBBLE_PERF_LOG_LEVEL);

static void prv_log_component(const char *name, uint32_t ms) {
  PBL_LOG_INFO("VPERF comp %s %" PRIu32, name, ms);
}

void vibble_perf_snapshot(void) {
  pbl_perf_log_cpu();

#ifdef CONFIG_ANALYTICS
  prv_log_component("backlight",
                    (uint32_t)pbl_analytics_timer_total_ms(PBL_ANALYTICS_KEY(backlight_on_time_ms)));
  prv_log_component("heart",
                    (uint32_t)pbl_analytics_timer_total_ms(PBL_ANALYTICS_KEY(hrm_on_time_ms)));
  prv_log_component("speaker",
                    (uint32_t)pbl_analytics_timer_total_ms(PBL_ANALYTICS_KEY(speaker_on_time_ms)));
  prv_log_component(
      "vibration", (uint32_t)pbl_analytics_timer_total_ms(PBL_ANALYTICS_KEY(vibrator_on_time_ms)));
  prv_log_component("touch",
                    (uint32_t)pbl_perf_component_total_ms(PBL_PERF_COMPONENT_TOUCH));
#else
  prv_log_component("backlight", 0U);
  prv_log_component("heart", 0U);
  prv_log_component("speaker", 0U);
  prv_log_component("vibration", 0U);
  prv_log_component("touch",
                    (uint32_t)pbl_perf_component_total_ms(PBL_PERF_COMPONENT_TOUCH));
#endif

#if defined(CONFIG_SENSOR_ACCEL) && defined(CONFIG_SERVICE_ACCEL_MANAGER)
  prv_log_component("accel", accel_manager_get_on_time_sec() * 1000U);
#else
  prv_log_component("accel", 0U);
#endif
}

#ifdef CONFIG_ANALYTICS
static void prv_perf_collector(void) {
  vibble_perf_snapshot();
}
PBL_ANALYTICS_COLLECTOR_DEFINE(prv_perf_collector);
#endif

#endif /* CONFIG_VIBBLE_PERF */
