/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdint.h>

#include <stdint.h>

#include <pbl_arch_posix.h>

#define arch_cpu_idle() pbl_posix_cpu_wait(UINT64_MAX)

static inline uint32_t arch_pending_exception(void) {
  return 0U;
}
