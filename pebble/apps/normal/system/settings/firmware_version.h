/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

//! The firmware version as Settings shows it to the wearer.
//!
//! VibbleOS releases are tagged vX.Y.Z-vibbleN.M.P: X.Y.Z is the number that apps and the phone
//! compare, N.M.P is the VibbleOS release number, shown as "N.M.P". A build made after a
//! release keeps what git appends to the tag, so it is not mistaken for the release itself.
//! The row title says the product and the package label comes from VIBBLE_PACKAGE.
//!
//! @param tag The version tag of the firmware.
//! @param version_short Returned when the tag is shorter than two characters.
//! @param buffer Holds the version text without the product name.
//! @return Either @p buffer, @p tag or @p version_short.
const char *settings_firmware_version(const char *tag, const char *version_short, char *buffer,
                                      size_t buffer_size);

//! The package label set at build time in VIBBLE_PACKAGE (for example "prova24", or "dev" on main).
const char *settings_package_label(void);

//! Whether this build has the experimental options enabled.
bool settings_experimental_enabled(void);
