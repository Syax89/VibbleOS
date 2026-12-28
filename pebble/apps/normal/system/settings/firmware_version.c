/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include "firmware_version.h"

#include <stdio.h>
#include <string.h>

#if defined(__has_include)
#if __has_include(<pbl/version.h>)
#include <pbl/version.h>
#endif
#endif

const char *settings_firmware_version(const char *tag, const char *version_short, char *buffer,
                                      size_t buffer_size) {
  static const char marker[] = "-vibble";
  const char *release = strstr(tag, marker);
  if (release && release[sizeof(marker) - 1] != '\0') {
    snprintf(buffer, buffer_size, "%s", release + sizeof(marker) - 1);
    return buffer;
  }
  return strlen(tag) >= 2 ? tag : version_short;
}

const char *settings_package_label(void) {
#ifdef PBL_VIBBLE_PACKAGE
  return PBL_VIBBLE_PACKAGE;
#else
  return "dev";
#endif
}

bool settings_experimental_enabled(void) {
#ifdef CONFIG_EXPERIMENTAL_FEATURES
  return true;
#else
  return false;
#endif
}
