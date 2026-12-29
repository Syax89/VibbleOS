/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include "battery.h"

#include "window.h"

#include <stdio.h>

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/fatal.h>
#include <pbl/util/size.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/services/battery/battery_charge_limit.h>
#include <pebble/services/battery/battery_state.h>
#include <pebble/services/stationary.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/expandable_dialog.h>
#include <pebble/ui/option_menu_window.h>
#include <pebble/ui/ui.h>
#include <resource/resource_ids.auto.h>

typedef struct SettingsBatteryData {
  SettingsCallbacks callbacks;
} SettingsBatteryData;

static void prv_show_long_notice(const char *text, uint32_t icon) {
  ExpandableDialog *dialog = expandable_dialog_create(WINDOW_NAME("Battery Notice"));
  if (!dialog) {
    return;
  }
  Dialog *d = expandable_dialog_get_dialog(dialog);
  dialog_set_text(d, pbl_i18n_get(text, d));
  dialog_set_icon(d, icon);
  dialog_set_colors_follow_theme(d, false /* dimmed */);
  expandable_dialog_set_select_action(dialog, RESOURCE_ID_ACTION_BAR_ICON_CHECK,
                                      expandable_dialog_close_cb);
  pbl_i18n_free_all(d);
  app_expandable_dialog_push(dialog);
}

#ifdef CONFIG_CHARGER
// The phone may set any level in range: the watch offers these
static const uint8_t s_charge_limit_values[] = {CHARGE_LIMIT_PCT_OFF, 80, 90};

static const char *s_charge_limit_labels[] = {
  pbl_i18n_noop("No limit"),
  pbl_i18n_noop("80%"),
  pbl_i18n_noop("90%"),
};

static int prv_charge_limit_get_selection_index(void) {
  const uint8_t pct = shell_prefs_get_charge_limit_pct();
  if (pct == CHARGE_LIMIT_PCT_OFF) {
    return 0;
  }
  return (pct <= 85) ? 1 : 2;
}

static void prv_charge_limit_menu_select(OptionMenu *option_menu, int selection, void *context) {
  shell_prefs_set_charge_limit_pct(s_charge_limit_values[selection]);
  // Apply it now rather than at the next change of the battery
  battery_state_force_update();
  settings_menu_reload_data(SettingsMenuItemBattery);
  settings_menu_mark_dirty(SettingsMenuItemBattery);
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_charge_limit_menu_push(SettingsBatteryData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_charge_limit_menu_select,
  };
  const char *title =
      PBL_IF_RECT_ELSE(pbl_i18n_noop("CHARGE LIMIT"), pbl_i18n_noop("Charge limit"));
  settings_option_menu_push(
      title, OptionMenuContentType_SingleLine, prv_charge_limit_get_selection_index(), &callbacks,
      PBL_ARRAY_SIZE(s_charge_limit_labels), true /* icons_enabled */, s_charge_limit_labels, data);
}
#endif

static void prv_stand_by_notice_show(void) {
  prv_show_long_notice(
      pbl_i18n_noop(
          "Pauses heart rate and oxygen, except the sleep heart-rate check. Move to resume."),
      RESOURCE_ID_GENERIC_WARNING_TINY);
}

enum SettingsBatteryItem {
#ifdef CONFIG_CHARGER
  SettingsBatteryItemChargeLimit = 0,
#endif
  SettingsBatteryItemStandBy,
  NumSettingsBatteryItems,
};

static void prv_draw_row_cb(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                            uint16_t row, bool selected) {
  SettingsBatteryData *data = (SettingsBatteryData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;
#ifdef CONFIG_CHARGER
  char charge_limit[8];
#endif

  switch (row) {
#ifdef CONFIG_CHARGER
    case SettingsBatteryItemChargeLimit: {
      title = pbl_i18n_noop("Charge limit");
      const uint8_t pct = shell_prefs_get_charge_limit_pct();
      if (pct == CHARGE_LIMIT_PCT_OFF) {
        subtitle = pbl_i18n_noop("No limit");
      } else {
        snprintf(charge_limit, sizeof(charge_limit), "%u%%", (unsigned int)pct);
        subtitle = charge_limit;
      }
      break;
    }
#endif
    case SettingsBatteryItemStandBy:
      title = pbl_i18n_noop("Still mode");
      subtitle =
          stationary_get_enabled() ? pbl_i18n_noop("On · pauses sensors") : pbl_i18n_noop("Off");
      break;
    default:
      pbl_panic();
  }

  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static void prv_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  SettingsBatteryData *data = (SettingsBatteryData *)context;
  switch (row) {
#ifdef CONFIG_CHARGER
    case SettingsBatteryItemChargeLimit:
      prv_charge_limit_menu_push(data);
      break;
#endif
    case SettingsBatteryItemStandBy: {
      const bool enabled = !stationary_get_enabled();
      stationary_set_enabled(enabled);
      if (enabled) {
        prv_stand_by_notice_show();
      }
      break;
    }
    default:
      pbl_panic();
  }
  settings_menu_reload_data(SettingsMenuItemBattery);
  settings_menu_mark_dirty(SettingsMenuItemBattery);
}

static uint16_t prv_num_rows_cb(SettingsCallbacks *context) {
  return NumSettingsBatteryItems;
}

static void prv_deinit_cb(SettingsCallbacks *context) {
  SettingsBatteryData *data = (SettingsBatteryData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

static Window *prv_init(void) {
  SettingsBatteryData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsBatteryData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_draw_row_cb,
    .select_click = prv_select_click_cb,
    .num_rows = prv_num_rows_cb,
  };

  return settings_window_create(SettingsMenuItemBattery, &data->callbacks);
}

const SettingsModuleMetadata *settings_battery_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    .name = pbl_i18n_noop("Battery"),
    .init = prv_init,
  };

  return &s_module_info;
}
