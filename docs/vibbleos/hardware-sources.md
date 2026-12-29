# Time 2 hardware sources

Where to read about the parts of the reference watch (`obelix`, revision `pvt`)
before changing how they are powered or driven. Links were checked on 29
December 2026. The documents belong to their makers and are not copied into
this repository.

The parts come from `boards/obelix/obelix.dtsi` and `obelix_pvt.dts`. Which
variant of a part is soldered on a given watch was not checked on hardware.

## Official documents

| Part | Driver | Documents |
|---|---|---|
| SiFli SF32LB52J, system on chip with PSRAM in the package | `soc/sifli/sf32lb52x` | [Datasheet DS5202, V0.2.7](https://downloads.sifli.com/docs/Datasheet/SF32LB52X/DS5202-SF32LB52X-Datasheet%20%20V0p2p7.pdf), [user manual UM5201, V0.8.8](https://downloads.sifli.com/docs/user%20manual/SF32LB52x/UM5201-SF32LB52x-User%20Manual%20V0p8p8.pdf), [low-power measurement report RPT5202](https://docs.sifli.com/projects/rpt5202_sf32lb52x-low-power-measurement-report/latest/en/RPT5202_SF32LB52x_Low%20Power%20Consumption%20Scenario%20Testing%20Report_latest.pdf), [SDK low-power guide](https://docs.sifli.com/projects/sdk/latest/en/sf32lb52x/app_note/low_power.html), [hardware design guide](https://wiki.sifli.com/en/hardware/SF32LB52B-E-G-J-HW-Application.html) |
| GigaDevice GD25Q256E flash | `drivers/flash/gd25q256e.c` | [Datasheet, Rev 1.3](https://download.gigadevice.com/Datasheet/DS-00526-GD25Q256E-Rev1.3.pdf) |
| Nordic nPM1300 power management | `drivers/mfd/npm1300.c`, `drivers/regulator/npm1300.c` | [Product specification, v1.4](https://docs.nordicsemi.com/api/khub/maps/rB10PbOjrqd7xv9UvDPlFQ/attachments/02v1qCLmHiTHlNzAHC~nbg-rB10PbOjrqd7xv9UvDPlFQ/content), errata for chip [revision 1](https://docs.nordicsemi.com/api/khub/maps/QPMYgC_UPebyrpuSj4VtmQ/attachments/72QQMmi_RSjN_OHB_5rmkQ-QPMYgC_UPebyrpuSj4VtmQ/content) and [revision 2](https://docs.nordicsemi.com/api/khub/maps/ray_n7lqeJaTelXVTIB_jg/attachments/2v8V2yR1p6a~9uY4eN38sQ-ray_n7lqeJaTelXVTIB_jg/content) |
| ST LSM6DSO accelerometer and gyroscope | `drivers/sensor/imu/lsm6dso.c` | [Datasheet](https://www.st.com/resource/en/datasheet/lsm6dso.pdf), [application note AN5192](https://www.st.com/resource/en/application_note/an5192-lsm6dso-alwayson-3d-accelerometer-and-3d-gyroscope-stmicroelectronics.pdf) |
| ST LIS2DW12 accelerometer, powered and marked unused in `obelix_pvt.dts` | `drivers/sensor/accel/lis2dw12.c` | [Datasheet](https://www.st.com/resource/en/datasheet/lis2dw12.pdf), [application note AN5038](https://www.st.com/resource/en/application_note/an5038-lis2dw12-alwayson-3d-accelerometer-stmicroelectronics.pdf) |
| MEMSIC MMC5603NJ magnetometer | `drivers/sensor/magnetometer/mmc5603nj.c` | [Datasheet, Rev B](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5603NJDatasheetRev.B.pdf) |
| Awinic AW86225 vibration driver | `drivers/haptics/aw86225.c` | [AW86225CSR brief](https://www.awinic.com/en/download?file=doc%2F202309%2Fb02366f8-2cc6-4c9e-96f5-a7b91fff92b3_brief.pdf&fileName=DS_AW86225CSR_EN_V2.3) (no electrical table), [AW86225A/B datasheet](https://www.awinic.com/en/download?file=doc%2F202309%2F77f4dea5-0b70-48e7-b0ba-62aa0f037567.pdf&fileName=DS_AW86225A_B_CSR_Datasheet_EN_V1.2) |
| Awinic AW2016 backlight driver | `drivers/led/aw2016.c` | [Datasheet, V1.4](https://www.awinic.com/en/download?file=doc%2F202604%2Fcdd0d402-8948-4137-8a41-9e141cd0038a.pdf&fileName=DS_AW2016_EN_V1.4) |
| Awinic AW8155 speaker amplifier | `drivers/audio/amp_gpio.c` | [Datasheet, V1.2](https://www.awinic.com/en/download?file=doc%2F20230609wm%2F5b65641e-ff47-4c8e-b5fd-ac0807348aab.pdf&fileName=DS_AW8155_EN_V1.2) |

## No official public document found

| Part | Driver | What there is |
|---|---|---|
| Sensortek W1160 ambient light sensor | `drivers/als/w1160.c` | [Preliminary datasheet 0.9.1](https://atta.szlcsc.com/upload/public/pdf/source/20250626/EC380DDDFFF5640B7DD2B7C1F2DA0E4C.pdf), a distributor's copy |
| Hynitron CST816S touch controller | `drivers/input/touch/cst816/cst816.c` | [Datasheet V1.4](https://files.waveshare.com/upload/5/51/CST816S_Datasheet_EN.pdf), a third party's copy |
| Goodix GH3026 heart rate and oxygen front end | `drivers/sensor/ppg/gh3x2x.c` | [Product page](https://www.goodix.com/en/product/sensors/health_sensors/gh3026); the datasheet needs registration |
| JDI LPM015M135A display | `drivers/display/panel/jdi_mip.c` | Nothing found |

## Reading them

- The SF32LB52J is covered by DS5202 (SF32LB52X, capital X), not by DS5201,
  which describes the battery-supplied SF32LB52x variants.
- SiFli's own documents give different sleep and shutdown currents. Quote the
  document and the page with every figure.
- A figure from a datasheet is not a measurement of the watch: say which of the
  two a number is.
