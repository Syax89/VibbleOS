# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

pbl_unit_test(test_backlight
  SOURCES
    drivers/base/device.c
    drivers/backlight/backlight.c
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
)

pbl_unit_test(test_backlight_led
  SOURCES
    drivers/base/device.c
    drivers/backlight/backlight.c
    drivers/backlight/led.c
    drivers/led/led.c
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_LED_LOG_LEVEL=0
)
