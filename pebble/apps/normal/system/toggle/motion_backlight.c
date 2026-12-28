/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/i18n/i18n.h>

#include <pebble/applib/app.h>
#include <pebble/process_management/app_manager.h>
#include <pebble/shell/prefs.h>
#include <pebble/ui/action_toggle.h>

static bool prv_get_state(void *context) {
  return backlight_is_motion_enabled();
}

static void prv_set_state(bool enabled, void *context) {
  backlight_set_motion_enabled(enabled);
}

static const char *prv_result_message(bool enabled, void *context) {
  (void)context;
  if (!enabled) {
    return pbl_i18n_noop("Wake on motion\nOff");
  }
  switch (backlight_motion_block_reason()) {
    case BacklightMotionBlock_LightOff:
      return pbl_i18n_noop("Wake on motion\nOn · light off");
    case BacklightMotionBlock_Night:
      return pbl_i18n_noop("Wake on motion\nOn · night off");
    case BacklightMotionBlock_Sleep:
      return pbl_i18n_noop("Wake on motion\nOn · asleep");
    case BacklightMotionBlock_Dnd:
      return pbl_i18n_noop("Wake on motion\nOn · Quiet Time");
    case BacklightMotionBlock_None:
    default:
      return pbl_i18n_noop("Wake on motion\nOn");
  }
}

static const ActionToggleImpl s_motion_backlight_action_toggle_impl = {
  .window_name = "Motion Backlight Toggle",
  .prompt_icon = RESOURCE_ID_BACKLIGHT,
  .result_icon = RESOURCE_ID_BACKLIGHT,
  .prompt_enable_message = pbl_i18n_noop("Turn on the motion light?"),
  .prompt_disable_message = pbl_i18n_noop("Turn off the motion light?"),
  .result_enable_message = pbl_i18n_noop("Wake on motion\nOn"),
  .result_disable_message = pbl_i18n_noop("Wake on motion\nOff"),
  .get_result_message = prv_result_message,
  .callbacks = {
    .get_state = prv_get_state,
    .set_state = prv_set_state,
  },
};

static void prv_main(void) {
  action_toggle_push(&(ActionToggleConfig){
    .impl = &s_motion_backlight_action_toggle_impl,
    .prompt = ActionTogglePrompt_Prompt,
    .set_exit_reason = true,
  });
  app_event_loop();
}

const PebbleProcessMd *motion_backlight_toggle_get_app_info(void) {
  static const PebbleProcessMdSystem s_app_info = {
    .common =
        {
          .main_func = &prv_main,
          .uuid =
              {0xd4, 0xf7, 0xbe, 0x63, 0x97, 0xe6, 0x49, 0x52, 0xb2, 0x65, 0xdd, 0x4b, 0xce, 0x11,
               0xc1, 0x55},
          .visibility = ProcessVisibilityQuickLaunch,
        },
    /// The Quick Launch action that toggles the motion light.
    .name = pbl_i18n_noop("Wake on motion"),
  };
  return &s_app_info.common;
}
