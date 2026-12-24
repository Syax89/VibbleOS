/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pbl/wire/wire.h>

#include <pebble/applib/watchface_saver_service.h>
#include <pebble/core/pebble_tasks.h>

typedef struct WatchfaceSaverServiceState {
  WatchfaceSaverHandler handler;
  struct pbl_wire_subscriber subscriber;
} WatchfaceSaverServiceState;

void watchface_saver_service_state_init(WatchfaceSaverServiceState *state);
