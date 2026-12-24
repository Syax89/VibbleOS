/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

//! Label of the currently selected hold duration.
const char *settings_button_lock_get_hold_label(void);

//! Push the Button Lock settings submenu (owned by Buttons & Gestures).
void settings_button_lock_submenu_push(void);
