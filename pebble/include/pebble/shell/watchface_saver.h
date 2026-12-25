/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

#include <pbl/wire/wire.h>

//! Sets the effective Watchface Saver state. Only for the saver updater, which also announces
//! the change on @ref watchface_saver_chan.
void watchface_saver_set_active(bool active);

//! @return The effective Watchface Saver state, whatever the current process.
bool watchface_saver_get_active(void);

//! @return true when a watchface declares support for the Watchface Saver API. No watchface does
//! yet, so the feature stays unavailable until one does.
static inline bool watchface_saver_has_compatible_watchface(void) {
  return false;
}

//! Published when the effective Watchface Saver state flips, whether the cause is the manual
//! preference, the low-battery preference or the battery state. Subscribers read the new state
//! with sys_watchface_saver_is_active().
PBL_WIRE_CHANNEL_DECLARE(watchface_saver_chan);
