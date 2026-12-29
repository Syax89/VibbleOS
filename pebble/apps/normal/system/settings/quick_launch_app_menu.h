/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/graphics/ui/window.h>
#include <pebble/shell/normal/quick_launch.h>

typedef enum QuickLaunchMenuCategory {
  //! Entries that are only visible in Quick Launch, e.g. the system toggles.
  QuickLaunchMenuCategoryActions,
  //! Regular launcher apps.
  QuickLaunchMenuCategoryApps,
} QuickLaunchMenuCategory;

//! @param button The button whose binding is being edited.
//! @param is_tap Whether the binding is for a tap rather than a hold.
//! @param is_touch_hold Whether the binding is the watchface touch hold gesture.
//! @param category Which kind of target the menu lists.
//! @param gesture_title_i18n Title of the gesture being edited, shown at the top.
void quick_launch_app_menu_window_push(ButtonId button, bool is_tap, bool is_touch_hold,
                                       QuickLaunchMenuCategory category,
                                       const char *gesture_title_i18n);
