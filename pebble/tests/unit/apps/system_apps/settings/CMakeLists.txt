# SPDX-FileCopyrightText: 2026 VibbleOS contributors
# SPDX-License-Identifier: Apache-2.0

pebble_unit_test(test_settings_firmware_version
  SOURCES
    pebble/apps/normal/system/settings/firmware_version.c
)

pebble_unit_test(test_settings_experimental_features
  SOURCE test_settings_firmware_version.c
  SOURCES
    pebble/apps/normal/system/settings/firmware_version.c
  DEFINES CONFIG_EXPERIMENTAL_FEATURES=1
)

pebble_unit_test(test_settings_menu_order
  SOURCES
    pebble/apps/normal/system/settings/menu.c
  OVERRIDES nimble_ble
)
