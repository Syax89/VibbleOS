/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pebble/applib/watchface_saver_service.h>
#include <pebble/applib/watchface_saver_service_private.h>
#include <pebble/process_state/app_state/app_state.h>
#include <pebble/shell/watchface_saver.h>
#include <pebble/syscalls.h>

static void prv_handle_watchface_saver_change(void *data, void *context) {
  WatchfaceSaverServiceState *state = app_state_get_watchface_saver_service_state();
  if (state->handler) {
    state->handler(sys_watchface_saver_is_active());
  }
}

void watchface_saver_service_subscribe(WatchfaceSaverHandler handler) {
  watchface_saver_service_unsubscribe();
  if (!handler) {
    return;
  }
  WatchfaceSaverServiceState *state = app_state_get_watchface_saver_service_state();
  state->handler = handler;
  pbl_wire_subscribe(&state->subscriber);
}

void watchface_saver_service_unsubscribe(void) {
  WatchfaceSaverServiceState *state = app_state_get_watchface_saver_service_state();
  if (state->handler) {
    pbl_wire_unsubscribe(&state->subscriber);
    state->handler = nullptr;
  }
}

bool watchface_saver_service_peek(void) {
  return sys_watchface_saver_is_active();
}

void watchface_saver_service_state_init(WatchfaceSaverServiceState *state) {
  *state = (WatchfaceSaverServiceState){
    .subscriber = {
      .chan = &watchface_saver_chan,
      .fn = prv_handle_watchface_saver_change,
    },
  };
}
