# SPDX-FileCopyrightText: 2026 VibbleOS contributors
# SPDX-License-Identifier: Apache-2.0

pebble_unit_test(test_settings_firmware_version
  SOURCES
    pebble/apps/normal/system/settings/firmware_version.c
)

pebble_unit_test(test_settings_menu_order
  SOURCES
    pebble/apps/normal/system/settings/menu.c
  OVERRIDES nimble_ble
)
