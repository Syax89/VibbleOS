/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/graphics/ui/action_bar_layer.h>

PBL_WEAK void action_bar_layer_init(ActionBarLayer *action_bar) {
  return;
}

PBL_WEAK void action_bar_layer_deinit(ActionBarLayer *action_bar) {
  return;
}

PBL_WEAK void action_bar_layer_set_context(ActionBarLayer *action_bar, void *context) {
  return;
}

PBL_WEAK void action_bar_layer_set_click_config_provider(
    ActionBarLayer *action_bar, ClickConfigProvider click_config_provider) {
  return;
}

PBL_WEAK void action_bar_layer_set_background_color(ActionBarLayer *action_bar,
                                                    GColor background_color) {
  return;
}

PBL_WEAK void action_bar_layer_set_icon(ActionBarLayer *action_bar, ButtonId button_id,
                                        const GBitmap *icon) {
  return;
}

PBL_WEAK void action_bar_layer_add_to_window(ActionBarLayer *action_bar, struct Window *window) {
  return;
}

PBL_WEAK GRect action_bar_layer_inset_bounds(const ActionBarLayer *action_bar, GRect bounds) {
  return bounds;
}
