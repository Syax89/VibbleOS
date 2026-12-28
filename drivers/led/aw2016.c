/* SPDX-FileCopyrightText: 2025 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <string.h>

#include <pbl/devicetree.h>
#include <pbl/drivers/i2c.h>
#include <pbl/drivers/led/aw2016.h>
#include <pbl/drivers/led/driver.h>
#include <pbl/kernel/delay.h>
#include <pbl/logging/logging.h>
#include <pbl/util/misc.h>
#include <pbl/util/size.h>

PBL_LOG_MODULE_DECLARE(driver_led, CONFIG_DRIVER_LED_LOG_LEVEL);

#define AW2016_REG_RSTR         0x00U
#define AW2016_REG_RSTR_CHIP_ID 0x09U
#define AW2016_REG_RSTR_RST     0x55U

#define AW2016_REG_GCR1            0x01U
#define AW2016_REG_GCR1_CHGDIS_DIS (1U << 1U)
#define AW2016_REG_GCR1_CHIPEN_EN  (1U << 0U)
#define AW2016_REG_GCR1_CHIPEN_DIS 0U

#define AW2016_REG_GCR2           0x04U
#define AW2016_REG_GCR2_IMAX_30MA 1U

#define AW2016_REG_LCTR            (0x30)
#define AW2016_REG_LCTR_EXP_LINEAR (1U << 3U)
#define AW2016_REG_LCTR_LE3_EN     (1U << 2U)
#define AW2016_REG_LCTR_LE2_EN     (1U << 1U)
#define AW2016_REG_LCTR_LE1_EN     (1U << 0U)

#define AW2016_REG_LCFG1         0x31U
#define AW2016_REG_LCFG1_CUR_MAX 0x0FU

#define AW2016_REG_LCFG2         0x32U
#define AW2016_REG_LCFG2_CUR_MAX 0x0FU

#define AW2016_REG_LCFG3         0x33U
#define AW2016_REG_LCFG3_CUR_MAX 0x0FU

#define AW2016_REG_PWM1 0x34U

#define AW2016_REG_PWM2 0x35U

#define AW2016_REG_PWM3 0x36U

static_assert(AW2016_REG_LCFG1 == AW2016_REG_LCTR + 1U && AW2016_REG_LCFG2 == AW2016_REG_LCTR + 2U &&
                  AW2016_REG_LCFG3 == AW2016_REG_LCTR + 3U,
              "LED configuration registers are consecutive");
static_assert(AW2016_REG_PWM2 == AW2016_REG_PWM1 + 1U && AW2016_REG_PWM3 == AW2016_REG_PWM1 + 2U,
              "PWM registers are consecutive");
static_assert(AW2016_REG_PWM1 == AW2016_REG_LCFG3 + 1U, "PWM registers follow the LED configuration");

// Not in datasheet: measured empirically
#define AW2016_STARTUP_MS 1U

static const struct pbl_led_aw2016 *prv_get(const struct pbl_led *led) {
  return PBL_CONTAINER_OF(led, const struct pbl_led_aw2016, led);
}

static int prv_read_register(const struct pbl_led_aw2016 *dev, uint8_t reg, uint8_t *val) {
  int ret;

  ret = pbl_i2c_reg_read_byte(&dev->i2c, reg, val);

  return ret;
}

static int prv_write_register(const struct pbl_led_aw2016 *dev, uint8_t reg, uint8_t val) {
  int ret;

  ret = pbl_i2c_reg_write_byte(&dev->i2c, reg, val);
  if (ret != 0) {
    PBL_LOG_ERR("Write of 0x%02x to 0x%02x failed (%d)", val, reg, ret);
  }

  return ret;
}

// A short run of consecutive registers. The AW2016 increments the register address on every
// byte, so the run goes out in one transfer instead of one per register.
static int prv_write_block(const struct pbl_led_aw2016 *dev, uint8_t reg, const uint8_t *data,
                           size_t len) {
  const int ret = pbl_i2c_burst_write(&dev->i2c, reg, data, len);

  if (ret != 0) {
    PBL_LOG_ERR("Write of %u bytes to 0x%02x failed (%d)", (unsigned int)len, reg, ret);
  }

  return ret;
}

static const uint8_t s_config_gcr1 = AW2016_REG_GCR1_CHGDIS_DIS | AW2016_REG_GCR1_CHIPEN_EN;
static const uint8_t s_config_gcr2 = AW2016_REG_GCR2_IMAX_30MA;
// LCTR, LCFG1, LCFG2 and LCFG3 are consecutive at 0x30..0x33
static const uint8_t s_config_led[] = {
  AW2016_REG_LCTR_EXP_LINEAR | AW2016_REG_LCTR_LE3_EN | AW2016_REG_LCTR_LE2_EN |
      AW2016_REG_LCTR_LE1_EN,
  AW2016_REG_LCFG1_CUR_MAX,
  AW2016_REG_LCFG2_CUR_MAX,
  AW2016_REG_LCFG3_CUR_MAX,
};

static void prv_color_values(uint8_t values[3], uint32_t rgb_color, uint8_t brightness) {
  values[0] = ((rgb_color >> 16) & 0xFFU) * brightness / PBL_LED_BRIGHTNESS_MAX;
  values[1] = ((rgb_color >> 8) & 0xFFU) * brightness / PBL_LED_BRIGHTNESS_MAX;
  values[2] = (rgb_color & 0xFFU) * brightness / PBL_LED_BRIGHTNESS_MAX;
}

static int prv_enable(const struct pbl_led_aw2016 *dev) {
  int ret;

  ret = prv_write_register(dev, AW2016_REG_GCR1, s_config_gcr1);
  if (ret != 0) {
    return ret;
  }

  // Only GCR1 is writable until the oscillator runs, and writes are still acknowledged
  pbl_sleep_ms(AW2016_STARTUP_MS);

  ret = prv_write_register(dev, AW2016_REG_GCR2, s_config_gcr2);
  if (ret != 0) {
    return ret;
  }

  return prv_write_block(dev, AW2016_REG_LCTR, s_config_led, sizeof(s_config_led));
}

static int prv_write_color(const struct pbl_led_aw2016 *dev, uint32_t rgb_color,
                           uint8_t brightness) {
  uint8_t values[3];

  prv_color_values(values, rgb_color, brightness);

  // PWM1, PWM2 and PWM3 are consecutive at 0x34..0x36
  return prv_write_block(dev, AW2016_REG_PWM1, values, sizeof(values));
}

// Tells a chip that lost its configuration apart from a fault downstream of it. A register
// that reads back wrong is written once more; a failed read stops the check at once.
static int prv_verify_register(const struct pbl_led_aw2016 *dev, uint8_t reg, uint8_t expected) {
  uint8_t val = 0U;
  int ret;

  ret = prv_read_register(dev, reg, &val);
  if (ret != 0) {
    PBL_LOG_ERR("Read of 0x%02x failed (%d)", reg, ret);
    return ret;
  }

  if (val == expected) {
    return 0;
  }

  PBL_LOG_WRN("0x%02x reads 0x%02x, wrote 0x%02x; writing again", reg, val, expected);
  ret = prv_write_register(dev, reg, expected);
  if (ret != 0) {
    return ret;
  }

  ret = prv_read_register(dev, reg, &val);
  if (ret != 0) {
    PBL_LOG_ERR("Read of 0x%02x failed (%d)", reg, ret);
    return ret;
  }
  if (val != expected) {
    PBL_LOG_ERR("0x%02x still reads 0x%02x, wrote 0x%02x", reg, val, expected);
    return -EIO;
  }

  return 0;
}

static int prv_verify(const struct pbl_led_aw2016 *dev, uint32_t rgb_color, uint8_t brightness) {
  uint8_t expected[sizeof(s_config_led) + 3U];
  uint8_t actual[sizeof(expected)];
  int ret;

  memcpy(expected, s_config_led, sizeof(s_config_led));
  prv_color_values(&expected[sizeof(s_config_led)], rgb_color, brightness);

  ret = prv_verify_register(dev, AW2016_REG_GCR1, s_config_gcr1);
  if (ret != 0) {
    return ret;
  }

  ret = prv_verify_register(dev, AW2016_REG_GCR2, s_config_gcr2);
  if (ret != 0) {
    return ret;
  }

  // LCTR through PWM3 are consecutive: one burst read instead of seven
  ret = pbl_i2c_burst_read(&dev->i2c, AW2016_REG_LCTR, actual, sizeof(actual));
  if (ret != 0) {
    PBL_LOG_ERR("Read of 0x%02x failed (%d)", AW2016_REG_LCTR, ret);
    return ret;
  }

  for (size_t i = 0; i < sizeof(expected); i++) {
    if (actual[i] == expected[i]) {
      continue;
    }

    const uint8_t reg = (uint8_t)(AW2016_REG_LCTR + i);

    PBL_LOG_WRN("0x%02x reads 0x%02x, wrote 0x%02x; writing again", reg, actual[i], expected[i]);
    ret = prv_write_register(dev, reg, expected[i]);
    if (ret != 0) {
      return ret;
    }

    uint8_t val = 0U;

    ret = prv_read_register(dev, reg, &val);
    if (ret != 0) {
      PBL_LOG_ERR("Read of 0x%02x failed (%d)", reg, ret);
      return ret;
    }
    if (val != expected[i]) {
      PBL_LOG_ERR("0x%02x still reads 0x%02x, wrote 0x%02x", reg, val, expected[i]);
      return -EIO;
    }
  }

  return 0;
}

int pbl_led_aw2016_init(const struct pbl_device *d) {
  const struct pbl_led_aw2016 *dev = prv_get(PBL_CONTAINER_OF(d, const struct pbl_led, dev));
  uint8_t id = 0U;
  int ret;

  ret = prv_read_register(dev, AW2016_REG_RSTR, &id);
  if (ret != 0 || id != AW2016_REG_RSTR_CHIP_ID) {
    PBL_LOG_ERR("Could not read the chip ID (%d, 0x%02x)", ret, id);
    return -ENODEV;
  }

  ret = prv_write_register(dev, AW2016_REG_RSTR, AW2016_REG_RSTR_RST);
  if (ret != 0) {
    return ret;
  }

  return prv_write_register(dev, AW2016_REG_GCR1, AW2016_REG_GCR1_CHGDIS_DIS);
}

static int prv_disable(const struct pbl_led_aw2016 *dev) {
  // Mark the chip off even if the write fails, so the next brightness asks for a full setup.
  dev->state->enabled = false;
  return prv_write_register(dev, AW2016_REG_GCR1,
                            AW2016_REG_GCR1_CHGDIS_DIS | AW2016_REG_GCR1_CHIPEN_DIS);
}

static int prv_set(const struct pbl_led *led, uint8_t brightness, uint32_t rgb_color) {
  const struct pbl_led_aw2016 *dev = prv_get(led);
  int ret;

  if (brightness == 0U) {
    return prv_disable(dev);
  }

  if (dev->state->enabled) {
    return prv_write_color(dev, rgb_color, brightness);
  }

  ret = prv_enable(dev);
  if (ret != 0) {
    (void)prv_disable(dev);
    return ret;
  }
  dev->state->enabled = true;

  ret = prv_write_color(dev, rgb_color, brightness);
  if (ret != 0) {
    (void)prv_disable(dev);
    return ret;
  }

  ret = prv_verify(dev, rgb_color, brightness);
  if (ret != 0) {
    // Leave the chip in a known off state so the next attempt starts from prv_enable() again.
    (void)prv_disable(dev);
  }

  return ret;
}

static int prv_refresh(const struct pbl_led *led, uint8_t brightness, uint32_t rgb_color) {
  if (brightness == 0U) {
    return prv_set(led, 0U, rgb_color);
  }

  prv_get(led)->state->enabled = false;

  return prv_set(led, brightness, rgb_color);
}

const struct pbl_led_ops pbl_led_aw2016_ops = {
  .set = prv_set,
  .refresh = prv_refresh,
};

#include PBL_DT_INSTANCES(awinic_aw2016)
