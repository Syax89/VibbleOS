/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pbl/i18n/i18n.h>

#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/dialogs/dialog.h>
#include <pebble/ui/dialogs/simple_dialog.h>
#include <resource/resource_ids.auto.h>

//! Shown for a few seconds when oxygen is switched on, to set the timing expectations.
#define SPO2_ENABLE_NOTICE_TIMEOUT_MS 8000

static inline void health_spo2_enable_notice_show(void) {
  SimpleDialog *simple_dialog = simple_dialog_create("OxygenEnableNotice");
  if (!simple_dialog) {
    return;
  }
  Dialog *dialog = simple_dialog_get_dialog(simple_dialog);
  dialog_set_text(dialog,
                  pbl_i18n_get("A reading can take up to 2 minutes. "
                               "After an empty check, the next one waits longer.",
                               dialog));
  dialog_set_icon(dialog, RESOURCE_ID_GENERIC_WARNING_TINY);
  dialog_set_timeout(dialog, SPO2_ENABLE_NOTICE_TIMEOUT_MS);
  pbl_i18n_free_all(dialog);
  simple_dialog_set_fit_text(simple_dialog);
  app_simple_dialog_push(simple_dialog);
}
