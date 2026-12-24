/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/process_management/app_install_manager.h>
#include <pebble/services/compositor/compositor.h>

void watchface_init(void);

void watchface_handle_button(ButtonId id, bool down);

//! Launch the action assigned to the watchface touch hold gesture.
void watchface_launch_touch_hold_action(AppInstallId app_id);

void watchface_set_default_install_id(AppInstallId id);

AppInstallId watchface_get_default_install_id(void);

void watchface_launch_default(const CompositorTransition *animation);

void watchface_start_low_power(void);

void watchface_reset_click_manager(void);
