/* SPDX-License-Identifier: Apache-2.0 */

#include "health.h"

#include "window.h"

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/fatal.h>
#include <pbl/util/size.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/health/spo2_enable_notice.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/process_state/app_state/app_state.h>
#include <pebble/services/activity/activity.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/expandable_dialog.h>
#include <pebble/ui/option_menu_window.h>
#include <resource/resource_ids.auto.h>

typedef struct SettingsHealthData {
  SettingsCallbacks callbacks;
} SettingsHealthData;

static const char *s_units_distance_labels[] = {
  pbl_i18n_noop("Kilometers"),
  pbl_i18n_noop("Miles"),
};

// Indexed by ActivityInsightsStyle
static const char *s_insights_style_labels[] = {
  pbl_i18n_noop("Plain"),
  pbl_i18n_noop("Playful"),
};
static_assert(PBL_ARRAY_SIZE(s_insights_style_labels) == ActivityInsightsStyleCount);

#ifdef CONFIG_SERVICE_HRM
static const HRMonitoringInterval s_hrm_intervals[] = {
  HRMonitoringInterval_5Min,  HRMonitoringInterval_10Min,    HRMonitoringInterval_30Min,
  HRMonitoringInterval_1Hour, HRMonitoringInterval_Disabled,
};

static const char *s_hrm_interval_labels[] = {
  pbl_i18n_noop("5 min"), pbl_i18n_noop("10 min"), pbl_i18n_noop("30 min"),
  pbl_i18n_noop("1 hour"), pbl_i18n_noop("Never"),
};

static int prv_hrm_interval_to_index(HRMonitoringInterval interval) {
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_hrm_intervals); i++) {
    if (s_hrm_intervals[i] == interval) {
      return (int)i;
    }
  }
  return prv_hrm_interval_to_index(HRMonitoringInterval_10Min);
}

static const HRMonitoringInterval s_spo2_intervals[] = {
  HRMonitoringInterval_10Min,
  HRMonitoringInterval_30Min,
  HRMonitoringInterval_1Hour,
  HRMonitoringInterval_Disabled,
};

static const char *s_spo2_interval_labels[] = {
  pbl_i18n_noop("10 min"),
  pbl_i18n_noop("30 min"),
  pbl_i18n_noop("1 hour"),
  pbl_i18n_noop("Never"),
};

static int prv_spo2_interval_to_index(HRMonitoringInterval interval) {
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_spo2_intervals); i++) {
    if (s_spo2_intervals[i] == interval) {
      return (int)i;
    }
  }
  return prv_spo2_interval_to_index(HRMonitoringInterval_10Min);
}
#endif

// Sleep algorithm
///////////////////

// Indexed by ActivitySleepAlgorithm
static const char *s_sleep_algorithm_labels[] = {
  pbl_i18n_noop("Movement"),
  pbl_i18n_noop("Wrist still"),
};
static_assert(PBL_ARRAY_SIZE(s_sleep_algorithm_labels) == ActivitySleepAlgorithmCount);

static void prv_sleep_algorithm_menu_select(OptionMenu *option_menu, int selection, void *context) {
  if (selection >= 0 && selection < ActivitySleepAlgorithmCount) {
    activity_prefs_set_sleep_algorithm((ActivitySleepAlgorithm)selection);
  }
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_sleep_algorithm_menu_push(SettingsHealthData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_sleep_algorithm_menu_select,
  };
  const char *title = pbl_i18n_noop("Sleep detection");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            activity_prefs_get_sleep_algorithm(), &callbacks,
                            PBL_ARRAY_SIZE(s_sleep_algorithm_labels), true /* icons_enabled */,
                            s_sleep_algorithm_labels, data);
}

enum SettingsHealthItem {
  SettingsHealthTrackingEnabled,
#ifdef CONFIG_SERVICE_HRM
  SettingsHealthHRMonitoringInterval,
  SettingsHealthHRActivityTracking,
  SettingsHealthSpO2Enabled,
  SettingsHealthSpO2MonitoringInterval,
#endif
  SettingsHealthUnitDistance,
  SettingsHealthInsightsStyle,
  SettingsHealthSleepAlgorithm,
  NumSettingsHealthItems
};

// Insights style option menu
/////////////////////////////

static void prv_insights_style_menu_select(OptionMenu *option_menu, int selection, void *context) {
  if (selection >= 0 && selection < ActivityInsightsStyleCount) {
    activity_prefs_set_insights_style((ActivityInsightsStyle)selection);
  }
  app_window_stack_remove(&option_menu->window, true /*animated*/);
}

static void prv_insights_style_menu_push(SettingsHealthData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_insights_style_menu_select,
  };
  const char *title = pbl_i18n_noop("Advice tone");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            activity_prefs_get_insights_style(), &callbacks,
                            PBL_ARRAY_SIZE(s_insights_style_labels), true /* icons_enabled */,
                            s_insights_style_labels, data);
}

#ifdef CONFIG_SERVICE_HRM
// HRM Interval option menu
/////////////////////////////

static void prv_hrm_interval_menu_select(OptionMenu *option_menu, int selection, void *context) {
  if (selection >= 0 && (size_t)selection < PBL_ARRAY_SIZE(s_hrm_intervals)) {
    activity_prefs_set_hrm_measurement_interval(s_hrm_intervals[selection]);
  }
  app_window_stack_remove(&option_menu->window, true /*animated*/);
}

static void prv_hrm_interval_menu_push(SettingsHealthData *data) {
  const int index = prv_hrm_interval_to_index(activity_prefs_get_hrm_measurement_interval());
  const OptionMenuCallbacks callbacks = {
    .select = prv_hrm_interval_menu_select,
  };
  const char *title = pbl_i18n_noop("Heart rate checks");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_hrm_interval_labels), true /* icons_enabled */,
                            s_hrm_interval_labels, data);
}

// SpO2 Interval option menu
/////////////////////////////

static void prv_spo2_interval_menu_select(OptionMenu *option_menu, int selection, void *context) {
  if (selection >= 0 && (size_t)selection < PBL_ARRAY_SIZE(s_spo2_intervals)) {
    activity_prefs_set_spo2_measurement_interval(s_spo2_intervals[selection]);
  }
  app_window_stack_remove(&option_menu->window, true /*animated*/);
}

static void prv_spo2_interval_menu_push(SettingsHealthData *data) {
  const int index = prv_spo2_interval_to_index(activity_prefs_get_spo2_measurement_interval());
  const OptionMenuCallbacks callbacks = {
    .select = prv_spo2_interval_menu_select,
  };
  const char *title = pbl_i18n_noop("Oxygen checks");
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_spo2_interval_labels), true /* icons_enabled */,
                            s_spo2_interval_labels, data);
}
#endif

// Menu Callbacks
/////////////////////////////

static void prv_deinit_cb(SettingsCallbacks *context) {
  SettingsHealthData *data = (SettingsHealthData *)context;

  pbl_i18n_free_all(data);
  app_free(data);
}

static bool prv_tracking_is_off(void) {
  return !activity_prefs_tracking_is_enabled();
}

static void prv_show_tracking_off_notice(void) {
  ExpandableDialog *dialog = expandable_dialog_create(WINDOW_NAME("Health Notice"));
  if (!dialog) {
    return;
  }
  Dialog *d = expandable_dialog_get_dialog(dialog);
  dialog_set_text(d, pbl_i18n_get("Turn on Health tracking first, the first row here.", d));
  dialog_set_icon(d, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_colors_follow_theme(d, false /* dimmed */);
  expandable_dialog_set_select_action(dialog, RESOURCE_ID_ACTION_BAR_ICON_CHECK,
                                      expandable_dialog_close_cb);
  pbl_i18n_free_all(d);
  app_expandable_dialog_push(dialog);
}

static void prv_draw_row_cb(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                            uint16_t row, bool selected) {
  SettingsHealthData *data = (SettingsHealthData *)context;

  const char *title = nullptr;
  const char *subtitle = nullptr;
  const bool tracking_off = prv_tracking_is_off();

  switch (row) {
    case SettingsHealthTrackingEnabled: {
      title = pbl_i18n_noop("Health tracking");
      subtitle = activity_prefs_tracking_is_enabled() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      break;
    }
#ifdef CONFIG_SERVICE_HRM
    case SettingsHealthHRMonitoringInterval: {
      title = pbl_i18n_noop("Heart rate checks");
      HRMonitoringInterval interval = activity_prefs_get_hrm_measurement_interval();
      int idx = prv_hrm_interval_to_index(interval);
      subtitle = s_hrm_interval_labels[idx];
      break;
    }
    case SettingsHealthHRActivityTracking: {
      title = pbl_i18n_noop("Active heart rate");
      subtitle = activity_prefs_hrm_activity_tracking_is_enabled()
                     ? pbl_i18n_noop("On")
                     : pbl_i18n_noop("Off · pulse hidden");
      break;
    }
    case SettingsHealthSpO2Enabled: {
      title = pbl_i18n_noop("Oxygen");
      subtitle = activity_prefs_spo2_is_enabled() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      break;
    }
    case SettingsHealthSpO2MonitoringInterval: {
      title = pbl_i18n_noop("Oxygen checks");
      HRMonitoringInterval interval = activity_prefs_get_spo2_measurement_interval();
      int idx = prv_spo2_interval_to_index(interval);
      subtitle = s_spo2_interval_labels[idx];
      break;
    }
#endif
    case SettingsHealthUnitDistance: {
      title = pbl_i18n_noop("Distance Unit");
      UnitsDistance unit = shell_prefs_get_units_distance();
      if (unit >= UnitsDistanceCount) {
        subtitle = pbl_i18n_noop("Unknown");
      } else {
        subtitle = s_units_distance_labels[unit];
      }
      break;
    }
    case SettingsHealthInsightsStyle: {
      title = pbl_i18n_noop("Advice tone");
      subtitle = s_insights_style_labels[activity_prefs_get_insights_style()];
      break;
    }
    case SettingsHealthSleepAlgorithm: {
      title = pbl_i18n_noop("Sleep detection");
      subtitle = s_sleep_algorithm_labels[activity_prefs_get_sleep_algorithm()];
      break;
    }
    default:
      pbl_panic();
  }
  if (tracking_off && row != SettingsHealthTrackingEnabled) {
    subtitle = pbl_i18n_noop("Needs health tracking");
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static void prv_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  if (row != SettingsHealthTrackingEnabled && prv_tracking_is_off()) {
    prv_show_tracking_off_notice();
    return;
  }
  switch (row) {
    case SettingsHealthTrackingEnabled: {
      bool new_value = !activity_prefs_tracking_is_enabled();
      activity_prefs_tracking_set_enabled(new_value);
      if (new_value) {
        activity_start_tracking(false);
      } else {
        activity_stop_tracking();
      }
      break;
    }
    case SettingsHealthUnitDistance: {
      UnitsDistance unit = shell_prefs_get_units_distance();
      unit = (unit + 1) % UnitsDistanceCount;
      shell_prefs_set_units_distance(unit);
      break;
    }
    case SettingsHealthInsightsStyle:
      prv_insights_style_menu_push((SettingsHealthData *)context);
      break;
#ifdef CONFIG_SERVICE_HRM
    case SettingsHealthHRMonitoringInterval:
      prv_hrm_interval_menu_push((SettingsHealthData *)context);
      break;
    case SettingsHealthHRActivityTracking:
      activity_prefs_set_hrm_activity_tracking_enabled(
          !activity_prefs_hrm_activity_tracking_is_enabled());
      break;
    case SettingsHealthSpO2Enabled: {
      const bool enabled = !activity_prefs_spo2_is_enabled();
      activity_prefs_set_spo2_enabled(enabled);
      if (enabled) {
        health_spo2_enable_notice_show();
      }
      break;
    }
    case SettingsHealthSpO2MonitoringInterval:
      prv_spo2_interval_menu_push((SettingsHealthData *)context);
      break;
#endif
    case SettingsHealthSleepAlgorithm:
      prv_sleep_algorithm_menu_push((SettingsHealthData *)context);
      break;
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemHealth);
  settings_menu_mark_dirty(SettingsMenuItemHealth);
}

static uint16_t prv_num_rows_cb(SettingsCallbacks *context) {
  return NumSettingsHealthItems;
}

static void prv_appear_cb(SettingsCallbacks *context) {
}

static void prv_hide_cb(SettingsCallbacks *context) {
}

static Window *prv_init(void) {
  SettingsHealthData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsHealthData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_draw_row_cb,
    .select_click = prv_select_click_cb,
    .num_rows = prv_num_rows_cb,
    .appear = prv_appear_cb,
    .hide = prv_hide_cb,
  };

  return settings_window_create(SettingsMenuItemHealth, &data->callbacks);
}

const SettingsModuleMetadata *settings_health_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    .name = pbl_i18n_noop("Health"),
    .init = prv_init,
  };

  return &s_module_info;
}