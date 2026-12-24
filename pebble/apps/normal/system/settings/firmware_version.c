/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include "firmware_version.h"

#include <stdio.h>
#include <string.h>

const char *settings_firmware_version(const char *tag, const char *version_short, char *buffer,
                                      size_t buffer_size) {
  static const char marker[] = "-vibble";
  const char *release = strstr(tag, marker);
  if (release && release[sizeof(marker) - 1] != '\0') {
    snprintf(buffer, buffer_size, "VibbleOS %s", release + sizeof(marker) - 1);
    return buffer;
  }
  return strlen(tag) >= 2 ? tag : version_short;
}
