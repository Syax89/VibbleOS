/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#if defined(CONFIG_VIBBLE_PERF) && defined(CONFIG_SHELL)

#include <stddef.h>

#include <pbl/shell/shell.h>

#include <pebble/core/perf.h>

static int prv_cmd_perf(const struct pbl_shell *sh, size_t argc, char **argv) {
  (void)sh;
  (void)argc;
  (void)argv;

  vibble_perf_snapshot();
  return 0;
}

PBL_SHELL_CMD_REGISTER(perf, nullptr, "Log a performance snapshot", prv_cmd_perf);

#endif /* CONFIG_VIBBLE_PERF && CONFIG_SHELL */
