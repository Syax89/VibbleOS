/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include "data.h"

#include <pebble/ui/ui.h>

////////////////////////////////////////////////////////////////////////////////////////////////////
// API Functions
//

//! Creates the blood oxygen summary card
//! @param health_data A pointer to the health data being given this card
//! @return A pointer to a newly allocated layer, which contains its own data
Layer *health_spo2_summary_card_create(HealthData *health_data);

//! Blood oxygen select click handler: opens the blood oxygen detail
//! @param layer A pointer to an existing layer containing its own data
void health_spo2_summary_card_select_click_handler(Layer *layer);

//! Destroy the blood oxygen summary card
//! @param base_layer A pointer to an existing layer containing its own data
void health_spo2_summary_card_destroy(Layer *base_layer);

//! Blood oxygen summary layer background color getter
GColor health_spo2_summary_card_get_bg_color(Layer *layer);

//! Blood oxygen summary layer should show select click indicator
bool health_spo2_summary_show_select_indicator(Layer *layer);
