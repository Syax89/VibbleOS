# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

pbl_unit_test(test_npm1300_charger
  SOURCES
    drivers/power/charger/npm1300.c
  DEFINES
    CONFIG_DRIVER_CHARGER_LOG_LEVEL=0
)
