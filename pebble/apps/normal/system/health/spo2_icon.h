/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/applib/graphics/gtypes.h>

//! Draws the blood oxygen icon, a 78x78 octagon with lungs. With no @p offset its top left corner
//! is at (61, 48), as in the approved Health layout.
void health_spo2_icon_draw(GContext *ctx, GPoint offset, GColor ring_color, GColor bg_color,
                           GColor lungs_color);
