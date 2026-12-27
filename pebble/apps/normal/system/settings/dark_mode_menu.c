/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "dark_mode_menu.h"

#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/size.h>

#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/services/clock.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/dialogs/expandable_dialog.h>
#include <pebble/ui/ui.h>
#include <resource/resource_ids.auto.h>

static const char *const s_dark_mode_labels[] = {
  [DarkModeOff] = pbl_i18n_noop("Off"),
  [DarkModeOn] = pbl_i18n_noop("On"),
  [DarkModeScheduled] = pbl_i18n_noop("Time range"),
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
  [DarkModeSunset] = pbl_i18n_noop("Sunset to Sunrise"),
#endif
};

static void prv_refresh_parent(DarkModeMenu *menu) {
  settings_menu_reload_data(menu->menu_item);
  settings_menu_mark_dirty(menu->menu_item);
}

#ifdef CONFIG_BACKLIGHT_HAS_COLOR
//! Sunset and sunrise come from the phone, with a default schedule until it has sent them: say so
//! when the mode is picked. The notice stays until dismissed.
static void prv_show_sunset_notice(void) {
  ExpandableDialog *expandable_dialog = expandable_dialog_create(WINDOW_NAME("DarkModeSunset"));
  if (!expandable_dialog) {
    return;
  }
  Dialog *dialog = expandable_dialog_get_dialog(expandable_dialog);
  dialog_set_text(dialog, pbl_i18n_get("Uses phone sunset times.\nDefault: 6:00–18:00.\n"
                                       "Update via Pebble app.",
                                       dialog));
  dialog_set_icon(dialog, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_colors_follow_theme(dialog, false /* dimmed */);
  expandable_dialog_set_select_action(expandable_dialog, RESOURCE_ID_ACTION_BAR_ICON_CHECK,
                                      expandable_dialog_close_cb);
  pbl_i18n_free_all(dialog);
  app_expandable_dialog_push(expandable_dialog);
}
#endif

static void prv_menu_select(OptionMenu *option_menu, int selection, void *context) {
  DarkModeMenu *menu = settings_option_menu_get_context(context);
  const DarkMode mode = (DarkMode)selection;
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
  const bool picked_sunset =
      (mode == DarkModeSunset) && (shell_prefs_get_dark_mode() != DarkModeSunset);
#endif
  shell_prefs_set_dark_mode(mode);
  if (mode == DarkModeScheduled) {
    app_window_stack_remove(&option_menu->window, false /* animated */);
    dark_mode_menu_schedule_push(menu);
  } else {
    app_window_stack_remove(&option_menu->window, true /* animated */);
  }
  prv_refresh_parent(menu);
#ifdef CONFIG_BACKLIGHT_HAS_COLOR
  if (picked_sunset) {
    prv_show_sunset_notice();
  }
#endif
}

static void prv_complete_schedule(TimeRangeSelectionWindowData *schedule_window, void *context) {
  DarkModeMenu *menu = context;
  DarkModeSchedule schedule = {
    .from_hour = schedule_window->from.hour,
    .from_minute = schedule_window->from.minute,
    .to_hour = schedule_window->to.hour,
    .to_minute = schedule_window->to.minute,
  };
  if (schedule.from_hour == schedule.to_hour && schedule.from_minute == schedule.to_minute) {
    if ((schedule.to_minute = (schedule.to_minute + 1) % 60) == 0) {
      schedule.to_hour = (schedule.to_hour + 1) % 24;
    }
  }
  shell_prefs_set_dark_mode_schedule(&schedule);
  prv_refresh_parent(menu);
  const bool animated = true;
  app_window_stack_remove(&schedule_window->window, animated);
}

void dark_mode_menu_init(DarkModeMenu *menu, SettingsMenuItem menu_item,
                         GColor (*get_highlight_color)(void)) {
  *menu = (DarkModeMenu){
    .menu_item = menu_item,
    .get_highlight_color = get_highlight_color,
  };
}

void dark_mode_menu_deinit(DarkModeMenu *menu) {
  time_range_selection_window_deinit(&menu->schedule_window);
}

void dark_mode_menu_push(DarkModeMenu *menu) {
  const int index = (int)shell_prefs_get_dark_mode();
  const OptionMenuCallbacks callbacks = {
    .select = prv_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("DARK MODE"), pbl_i18n_noop("Dark Mode"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine, index, &callbacks,
                            PBL_ARRAY_SIZE(s_dark_mode_labels), true /* icons_enabled */,
                            (const char **)s_dark_mode_labels, menu);
}

void dark_mode_menu_schedule_push(DarkModeMenu *menu) {
  DarkModeSchedule schedule;
  shell_prefs_get_dark_mode_schedule(&schedule);
  TimeRangeSelectionWindowData *schedule_window = &menu->schedule_window;
  time_range_selection_window_init(schedule_window, menu->get_highlight_color(),
                                   prv_complete_schedule, menu);
  schedule_window->from.hour = schedule.from_hour;
  schedule_window->from.minute = schedule.from_minute;
  schedule_window->to.hour = schedule.to_hour;
  schedule_window->to.minute = schedule.to_minute;
  app_window_stack_push(&schedule_window->window, true);
}

const char *dark_mode_menu_get_mode_label(void) {
  return s_dark_mode_labels[shell_prefs_get_dark_mode()];
}

void dark_mode_menu_format_schedule(char *buf, size_t buf_size) {
  DarkModeSchedule schedule;
  shell_prefs_get_dark_mode_schedule(&schedule);
  clock_format_time(buf, buf_size, schedule.from_hour, schedule.from_minute, true);
  strcat(buf, " - ");
  const size_t len = strlen(buf);
  clock_format_time(buf + len, buf_size - len, schedule.to_hour, schedule.to_minute, true);
}
