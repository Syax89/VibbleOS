/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include "data.h"

#include <pebble/ui/ui.h>

//! Creates a blood oxygen detail window
//! @param health_data pointer to the health data to be given to this card
//! @param today today's readings, stored on the watch only, not needed after this returns
//! @return A pointer to a newly allocated blood oxygen detail window
Window *health_spo2_detail_card_create(HealthData *health_data,
                                       const ActivitySpO2History *today);

//! Destroys a blood oxygen detail window
//! @param window Window pointer to the blood oxygen detail window
void health_spo2_detail_card_destroy(Window *window);
