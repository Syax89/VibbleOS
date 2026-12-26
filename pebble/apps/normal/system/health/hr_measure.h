/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

//! Called when the action button notice changes: @p cancelled_notice is true for the two seconds
//! after an explicit cancellation, when the button shows "Measurement cancelled".
typedef void (*HrMeasureUiCallback)(void *context, bool cancelled_notice);

//! Start a manual heart-rate measurement from the detail card, or show the relevant alert if it
//! cannot start. @p callback receives notice changes for the action button.
void hr_measure_start(HrMeasureUiCallback callback, void *context);

//! The same for blood oxygen, from the oxygen detail card. It also reports when a reading came in,
//! so the card can show it.
void health_spo2_measure_start(HrMeasureUiCallback callback, void *context);

//! A heart-rate update was delivered to the Health app while a measurement may be running.
void hr_measure_on_health_event(void);

//! Stop any measurement, remove its window and forget callbacks and timers (detail card unloading).
void hr_measure_detach(void);
