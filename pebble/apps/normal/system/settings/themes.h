/* SPDX-FileCopyrightText: 2025 Elad Dvash */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

//! @return The label of the currently selected accent color.
const char *settings_themes_get_color_label(void);

//! Push the accent color picker (shown inside Display).
void settings_themes_color_menu_push(void);
