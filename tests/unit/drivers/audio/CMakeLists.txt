# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

pbl_unit_test(test_audio
  SOURCES
    drivers/base/device.c
    drivers/audio/audio.c
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_AUDIO_LOG_LEVEL=0
)

pbl_unit_test(test_nrf5_i2s
  SOURCES
    drivers/base/device.c
    drivers/audio/audio.c
    drivers/audio/nrf5_i2s.c
  INCLUDES
    soc/nordic/nrf52
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_AUDIO_LOG_LEVEL=0
    CONFIG_AUDIO_NRF5_I2S_BLOCK_FRAMES=8
)

pbl_unit_test(test_sf32lb52_pdm
  SOURCES
    drivers/base/device.c
    drivers/audio/audio.c
    drivers/audio/sf32lb52_pdm.c
  INCLUDES
    soc/sifli/include
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_AUDIO_LOG_LEVEL=0
    CONFIG_CPU_IDLE=1
)

pbl_unit_test(test_sf32lb_audcodec
  SOURCES
    drivers/base/device.c
    drivers/audio/audio.c
    drivers/audio/sf32lb_audcodec.c
  INCLUDES
    soc/sifli/include
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_AUDIO_LOG_LEVEL=0
    CONFIG_SOC_SF32LB52=1
    CONFIG_CPU_IDLE=1
)

pbl_unit_test(test_sf32lb_audcodec_power
  SOURCE test_sf32lb_audcodec.c
  SOURCES
    drivers/base/device.c
    drivers/audio/audio.c
    drivers/audio/sf32lb_audcodec.c
  INCLUDES
    soc/sifli/include
  DEFINES
    CONFIG_DEVICE_LOG_LEVEL=0
    CONFIG_DRIVER_AUDIO_LOG_LEVEL=0
    CONFIG_SOC_SF32LB52=1
    CONFIG_CPU_IDLE=1
    CONFIG_VIBBLE_POWER_EXPERIMENTS=1
)
