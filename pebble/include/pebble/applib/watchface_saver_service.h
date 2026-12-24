/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

//! @addtogroup Foundation
//! @{
//!   @addtogroup EventService
//!   @{
//!     @addtogroup WatchfaceSaverService
//!
//! \brief Tells a watchface when the user's Watchface Saver is active.
//!
//! Watchface Saver is an opt-in system setting: when active, a watchface that supports it stops
//! animating and updates at most once a minute. It can be turned on by hand or follow a low
//! battery. The firmware never changes what a watchface draws; watchfaces read the current state
//! with \ref watchface_saver_service_peek at startup and subscribe to learn when it changes.
//! Watchfaces that do not use this API are unchanged.
//!     @{

//! Callback type for Watchface Saver state changes.
//! @param active true when the saver is now active, false when it is off
typedef void (*WatchfaceSaverHandler)(bool active);

//! Subscribe to Watchface Saver changes. Once subscribed, the handler is called whenever the
//! saver turns on or off.
//! @param handler A callback to be executed on change
void watchface_saver_service_subscribe(WatchfaceSaverHandler handler);

//! Unsubscribe from Watchface Saver changes. Once unsubscribed, the previously registered handler
//! will no longer be called.
void watchface_saver_service_unsubscribe(void);

//! Peek at whether Watchface Saver is active right now.
//! @return true if the saver is active
bool watchface_saver_service_peek(void);

//!     @} // end addtogroup WatchfaceSaverService
//!   @} // end addtogroup EventService
//! @} // end addtogroup Foundation
