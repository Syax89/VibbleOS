/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "button_lock_settings.h"

#include "window.h"

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/fatal.h>
#include <pbl/util/size.h>

#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/shell/normal/button_lock.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/simple_dialog.h>
#include <pebble/ui/option_menu_window.h>
#include <pebble/ui/ui.h>
#include <resource/resource_ids.auto.h>

typedef struct {
  SettingsCallbacks callbacks;
} SettingsButtonLockData;

static const uint32_t BUTTON_LOCK_PRIVACY_NOTICE_TIMEOUT_MS = 3000;

static const uint32_t s_button_lock_hold_values[] = {1000, 2000, 3000, 5000};

static const char *s_button_lock_hold_labels[] = {
  pbl_i18n_noop("1 Second"),
  pbl_i18n_noop("2 Seconds"),
  pbl_i18n_noop("3 Seconds"),
  pbl_i18n_noop("5 Seconds"),
};

static const char *s_button_lock_hold_subtitles[] = {
  pbl_i18n_noop("Unlock: hold 1 s"),
  pbl_i18n_noop("Unlock: hold 2 s"),
  pbl_i18n_noop("Unlock: hold 3 s"),
  pbl_i18n_noop("Unlock: hold 5 s"),
};

static const char *s_button_lock_combo_labels[] = {
  [ButtonLockComboOff] = pbl_i18n_noop("Off"),
  [ButtonLockComboBackDown] = pbl_i18n_noop("Back + Down"),
  [ButtonLockComboUpSelect] = pbl_i18n_noop("Up + Center"),
  [ButtonLockComboSelectDown] = pbl_i18n_noop("Center + Down"),
};

static const uint32_t s_button_lock_auto_values[] = {0, 10000, 30000, 60000, 300000};

static const char *s_button_lock_auto_labels[] = {
  pbl_i18n_noop("Off"),      pbl_i18n_noop("10 Seconds"), pbl_i18n_noop("30 Seconds"),
  pbl_i18n_noop("1 Minute"), pbl_i18n_noop("5 Minutes"),
};

static const char *s_button_lock_scope_labels[] = {
  [ButtonLockAutoScopeGeneralUse] = pbl_i18n_noop("General use"),
  [ButtonLockAutoScopeDuringActivity] = pbl_i18n_noop("Workout"),
  [ButtonLockAutoScopeBoth] = pbl_i18n_noop("Always"),
};

static int prv_button_lock_get_selection_index(void) {
  const uint32_t hold_ms = shell_prefs_get_button_lock_hold_ms();
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_button_lock_hold_values); i++) {
    if (s_button_lock_hold_values[i] == hold_ms) {
      return i;
    }
  }
  return 0;
}

const char *settings_button_lock_get_hold_label(void) {
  return s_button_lock_hold_subtitles[prv_button_lock_get_selection_index()];
}

static int prv_button_lock_auto_get_selection_index(void) {
  const uint32_t auto_ms = shell_prefs_get_button_lock_auto_ms();
  for (size_t i = 0; i < PBL_ARRAY_SIZE(s_button_lock_auto_values); i++) {
    if (s_button_lock_auto_values[i] == auto_ms) {
      return i;
    }
  }
  return 0;
}

//! Refresh the submenu: changing the lock combo or the auto-lock duration
//! shows or hides the rows below them.
static void prv_button_lock_settings_changed(void) {
  settings_menu_reload_data(SettingsMenuItemButtonsGestures);
  settings_menu_mark_dirty(SettingsMenuItemButtonsGestures);
}

static void prv_button_lock_hold_menu_select(OptionMenu *option_menu, int selection,
                                             void *context) {
  shell_prefs_set_button_lock_hold_ms(s_button_lock_hold_values[selection]);
  prv_button_lock_settings_changed();
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_button_lock_hold_menu_push(SettingsButtonLockData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_button_lock_hold_menu_select,
  };
  const char *title =
      PBL_IF_RECT_ELSE(pbl_i18n_noop("HOLD TO UNLOCK"), pbl_i18n_noop("Hold to unlock"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            prv_button_lock_get_selection_index(), &callbacks,
                            PBL_ARRAY_SIZE(s_button_lock_hold_labels), true /* icons_enabled */,
                            s_button_lock_hold_labels, data);
}

static void prv_button_lock_combo_menu_select(OptionMenu *option_menu, int selection,
                                              void *context) {
  shell_prefs_set_button_lock_combo((ButtonLockCombo)selection);
  prv_button_lock_settings_changed();
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_button_lock_combo_menu_push(SettingsButtonLockData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_button_lock_combo_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("UNLOCK COMBO"), pbl_i18n_noop("Unlock combo"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            (int)shell_prefs_get_button_lock_combo(), &callbacks,
                            PBL_ARRAY_SIZE(s_button_lock_combo_labels), true /* icons_enabled */,
                            s_button_lock_combo_labels, data);
}

static void prv_button_lock_auto_menu_select(OptionMenu *option_menu, int selection,
                                             void *context) {
  shell_prefs_set_button_lock_auto_ms(s_button_lock_auto_values[selection]);
  prv_button_lock_settings_changed();
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

//! Explain what the privacy lock does as soon as it is switched on.
static void prv_button_lock_show_privacy_notice(void) {
  SimpleDialog *simple_dialog = simple_dialog_create("PrivacyLock");
  if (!simple_dialog) {
    return;
  }
  Dialog *dialog = simple_dialog_get_dialog(simple_dialog);
  dialog_set_text(dialog, pbl_i18n_get("Notifications hidden while locked\n"
                                       "Auto-Lock makes it lock by itself",
                                       dialog));
  dialog_set_icon(dialog, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_timeout(dialog, BUTTON_LOCK_PRIVACY_NOTICE_TIMEOUT_MS);
  pbl_i18n_free_all(dialog);
  simple_dialog_set_fit_text(simple_dialog);
  app_simple_dialog_push(simple_dialog);
}

static void prv_button_lock_auto_menu_push(SettingsButtonLockData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_button_lock_auto_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("AUTO-LOCK"), pbl_i18n_noop("Auto-lock"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            prv_button_lock_auto_get_selection_index(), &callbacks,
                            PBL_ARRAY_SIZE(s_button_lock_auto_labels), true /* icons_enabled */,
                            s_button_lock_auto_labels, data);
}

static void prv_button_lock_scope_menu_select(OptionMenu *option_menu, int selection,
                                              void *context) {
  shell_prefs_set_button_lock_auto_scope((ButtonLockAutoScope)selection);
  prv_button_lock_settings_changed();
  app_window_stack_remove(&option_menu->window, true /* animated */);
}

static void prv_button_lock_scope_menu_push(SettingsButtonLockData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_button_lock_scope_menu_select,
  };
  const char *title = PBL_IF_RECT_ELSE(pbl_i18n_noop("AUTO-LOCK WHEN"), pbl_i18n_noop("Auto-lock when"));
  settings_option_menu_push(title, OptionMenuContentType_SingleLine,
                            (int)shell_prefs_get_button_lock_auto_scope(), &callbacks,
                            PBL_ARRAY_SIZE(s_button_lock_scope_labels), true /* icons_enabled */,
                            s_button_lock_scope_labels, data);
}

enum SettingsButtonLockItem {
  SettingsButtonLockHoldDuration,
  SettingsButtonLockCombo,
  SettingsButtonLockPrivacy,
  SettingsButtonLockAutoLock,
  SettingsButtonLockScope,
  SettingsButtonLockNotCharging,
  NumSettingsButtonLockItems,
};

//! Auto-lock needs an unlock gesture, a Quick Launch one or the lock combo,
//! since that is the only way to release the lock. Privacy Lock and Auto-Lock
//! stay visible without one, disabled with the reason, so the setting is not
//! mistaken for missing. The details below them follow auto-lock.
static bool prv_button_lock_item_is_visible(uint16_t item) {
  if ((item == SettingsButtonLockHoldDuration) || (item == SettingsButtonLockCombo) ||
      (item == SettingsButtonLockPrivacy) || (item == SettingsButtonLockAutoLock)) {
    return true;
  }
  if (!button_lock_has_unlock_gesture()) {
    return false;
  }
  return shell_prefs_get_button_lock_auto_ms() != 0;
}

static uint16_t prv_button_lock_item_from_row(uint16_t row) {
  uint16_t visible_row = 0;
  for (uint16_t item = 0; item < NumSettingsButtonLockItems; item++) {
    if (!prv_button_lock_item_is_visible(item)) {
      continue;
    }
    if (visible_row == row) {
      return item;
    }
    visible_row++;
  }
  pbl_panic();
}

static uint16_t prv_button_lock_num_rows_cb(SettingsCallbacks *context) {
  uint16_t rows = 0;
  for (uint16_t item = 0; item < NumSettingsButtonLockItems; item++) {
    if (prv_button_lock_item_is_visible(item)) {
      rows++;
    }
  }
  return rows;
}

static void prv_button_lock_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  SettingsButtonLockData *data = (SettingsButtonLockData *)context;
  switch (prv_button_lock_item_from_row(row)) {
    case SettingsButtonLockHoldDuration:
      prv_button_lock_hold_menu_push(data);
      break;
    case SettingsButtonLockCombo:
      prv_button_lock_combo_menu_push(data);
      break;
    case SettingsButtonLockPrivacy: {
      if (!button_lock_has_unlock_gesture()) {
        break;
      }
      const bool enabled = !shell_prefs_get_button_lock_privacy();
      shell_prefs_set_button_lock_privacy(enabled);
      if (enabled) {
        prv_button_lock_show_privacy_notice();
      }
      prv_button_lock_settings_changed();
      break;
    }
    case SettingsButtonLockAutoLock:
      if (!button_lock_has_unlock_gesture()) {
        break;
      }
      prv_button_lock_auto_menu_push(data);
      break;
    case SettingsButtonLockScope:
      prv_button_lock_scope_menu_push(data);
      break;
    case SettingsButtonLockNotCharging:
      shell_prefs_set_button_lock_auto_not_charging(
          !shell_prefs_get_button_lock_auto_not_charging());
      prv_button_lock_settings_changed();
      break;
    default:
      pbl_panic();
  }
}

static void prv_button_lock_draw_row_cb(SettingsCallbacks *context, GContext *ctx,
                                        const Layer *cell_layer, uint16_t row, bool selected) {
  SettingsButtonLockData *data = (SettingsButtonLockData *)context;
  const char *title = nullptr;
  const char *subtitle = nullptr;
  switch (prv_button_lock_item_from_row(row)) {
    case SettingsButtonLockHoldDuration:
      title = pbl_i18n_noop("Hold to unlock");
      subtitle = s_button_lock_hold_labels[prv_button_lock_get_selection_index()];
      break;
    case SettingsButtonLockCombo:
      title = pbl_i18n_noop("Unlock combo");
      subtitle = s_button_lock_combo_labels[shell_prefs_get_button_lock_combo()];
      break;
    case SettingsButtonLockPrivacy:
      title = pbl_i18n_noop("Hide notifications");
      if (!button_lock_has_unlock_gesture()) {
        subtitle = pbl_i18n_noop("Set unlock first");
      } else {
        subtitle =
            shell_prefs_get_button_lock_privacy() ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
      }
      break;
    case SettingsButtonLockAutoLock:
      title = pbl_i18n_noop("Auto-lock");
      if (!button_lock_has_unlock_gesture()) {
        subtitle = pbl_i18n_noop("Set unlock first");
      } else {
        // Surface the Quick Launch action's pause here, so the row never claims
        // auto-lock is active when the user switched it off from the watchface.
        subtitle = shell_prefs_get_button_lock_auto_paused()
                       ? pbl_i18n_noop("Paused")
                       : s_button_lock_auto_labels[prv_button_lock_auto_get_selection_index()];
      }
      break;
    case SettingsButtonLockScope:
      title = pbl_i18n_noop("Auto-lock when");
      subtitle = s_button_lock_scope_labels[shell_prefs_get_button_lock_auto_scope()];
      break;
    case SettingsButtonLockNotCharging:
      title = pbl_i18n_noop("Not while charging");
      subtitle = shell_prefs_get_button_lock_auto_not_charging() ? pbl_i18n_noop("On")
                                                                 : pbl_i18n_noop("Off");
      break;
    default:
      pbl_panic();
  }
  menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, data), pbl_i18n_get(subtitle, data),
                       nullptr);
}

static void prv_button_lock_deinit_cb(SettingsCallbacks *context) {
  SettingsButtonLockData *data = (SettingsButtonLockData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

void settings_button_lock_submenu_push(void) {
  SettingsButtonLockData *data = app_malloc_check(sizeof(*data));
  *data = (SettingsButtonLockData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_button_lock_deinit_cb,
    .draw_row = prv_button_lock_draw_row_cb,
    .select_click = prv_button_lock_select_click_cb,
    .num_rows = prv_button_lock_num_rows_cb,
  };

  const char *title = pbl_i18n_noop("Button lock");
  Window *window =
      settings_window_create_with_title(SettingsMenuItemButtonsGestures, title, &data->callbacks);
  app_window_stack_push(window, true /* animated */);
}
