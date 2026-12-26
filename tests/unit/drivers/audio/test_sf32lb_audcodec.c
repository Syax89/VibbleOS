/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

// Built twice: as released, and with CONFIG_VIBBLE_POWER_EXPERIMENTS

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include <pbl/drivers/audio/sf32lb.h>
#include <pbl/kernel/idle.h>
#include <pbl/kernel/time.h>
#include <pbl/kernel/work.h>

#include <hardware/sf32lb52_audcodec.h>
#include <hardware/sf32lb52_pmuc.h>
#include <pbl_test.h>

#define PERIOD_FRAMES 8U
#define PERIODS       2U

#define REGS_SIZE 0x400U
#define REG(name) (s_regs[SF32LB52_AUDCODEC_##name##_OFFSET / sizeof(uint32_t)])
#define HXT_CR1   (s_pmuc[SF32LB52_PMUC_HXT_CR1_OFFSET / sizeof(uint32_t)])

#define DAC_CLOCKS  (AUDCODEC_PLL_CFG4_EN_CLK_CHOP_DAC | AUDCODEC_PLL_CFG4_EN_CLK_DAC)
#define BIAS_CLOCKS (AUDCODEC_PLL_CFG5_EN_CLK_CHOP_BG | AUDCODEC_PLL_CFG5_EN_CLK_CHOP_REFGEN)
#define ADC_CLOCKS                                                         \
  (AUDCODEC_PLL_CFG6_EN_CLK_CHOP_MICBIAS | AUDCODEC_PLL_CFG6_EN_CLK_ADC0 | \
   AUDCODEC_PLL_CFG6_EN_CLK_ADC1 | AUDCODEC_PLL_CFG6_EN_CLK_ADC2)

static uint32_t s_regs[REGS_SIZE / sizeof(uint32_t)];
static uint32_t s_pmuc[REGS_SIZE / sizeof(uint32_t)];
static int s_clk;
static int s_idle_blocks;
static int s_dma_prep_ret;

static void *s_ring;

struct pbl_workq pbl_sys_workq;

void pbl_work_init(struct pbl_work *work, pbl_work_fn_t fn) {
  *work = (struct pbl_work){.fn = fn};
}

bool pbl_work_submit(struct pbl_workq *q, struct pbl_work *work) {
  return true;
}

void pbl_irq_lock(void) {
}

void pbl_irq_unlock(void) {
}

void pbl_mutex_init(struct pbl_mutex *mutex) {
}

int pbl_mutex_lock_lr(struct pbl_mutex *mutex, pbl_timeout_t timeout, uintptr_t lr) {
  return 0;
}

void pbl_mutex_unlock(struct pbl_mutex *mutex) {
}

void pbl_sleep(pbl_timeout_t timeout) {
}

uint64_t pbl_uptime_ticks(void) {
  return 0U;
}

uint64_t pbl_uptime_ms(void) {
  return 0U;
}

// Time passes, so that a wait nothing ends times out instead of hanging the test
uint32_t arch_cycle_get_32(void) {
  static uint32_t cycles;

  return cycles += 10U;
}

uint32_t pbl_cycles_per_sec(void) {
  return 1000000U;
}

// The only register wait is for a calibration measurement, done by the next poll
void pbl_busy_wait_us(uint32_t us) {
  REG(PLL_CAL_CFG) |= AUDCODEC_PLL_CAL_CFG_DONE;
}

void *pbl_malloc(size_t bytes) {
  return malloc(bytes);
}

void pbl_free(void *ptr) {
  free(ptr);
}

int pbl_clk_enable(const struct pbl_clk *clk) {
  s_clk++;
  return 0;
}

int pbl_clk_disable(const struct pbl_clk *clk) {
  s_clk--;
  return 0;
}

int pbl_pinctrl_select_state(const struct pbl_pinctrl *pinctrl, enum pbl_pinctrl_state_id id) {
  return 0;
}

void pbl_idle_state_block(pbl_idle_state_id_t state) {
  s_idle_blocks++;
}

void pbl_idle_state_release(pbl_idle_state_id_t state) {
  s_idle_blocks--;
}

int pbl_dma_slave_config(const struct pbl_dma_chan *chan, const struct pbl_dma_slave_config *cfg) {
  return 0;
}

int pbl_dma_prep_dma_cyclic(const struct pbl_dma_chan *chan, void *buf, size_t buf_len,
                            size_t period_len, enum pbl_dma_dir dir, pbl_dma_callback_t callback,
                            void *arg) {
  return s_dma_prep_ret;
}

int pbl_dma_terminate(const struct pbl_dma_chan *chan) {
  return 0;
}

int pbl_dma_tx_status(const struct pbl_dma_chan *chan, size_t *residue) {
  *residue = 0U;
  return 0;
}

PBL_AUDIO_DAI_STATE_DEFINE(s_codec);
PBL_AUDIO_DAI_STATE_DEFINE(s_codec_adc);
static struct pbl_audio_sf32lb_audcodec_state s_codec_state;
static const struct pbl_dma_chan s_dma_chan = {0};
static const struct pbl_audio_sf32lb_audcodec s_codec = {
  .dai =
      {
        [PBL_AUDIO_PLAYBACK] =
            PBL_AUDIO_DAI_INIT(s_codec, "codec", nullptr, &pbl_audio_sf32lb_audcodec_dac_ops),
        [PBL_AUDIO_CAPTURE] = PBL_AUDIO_DAI_INIT(s_codec_adc, "codec-adc", nullptr,
                                                 &pbl_audio_sf32lb_audcodec_adc_ops),
      },
  .base = (uintptr_t)s_regs,
  .dac_dma = &s_dma_chan,
  .adc_dma = {&s_dma_chan, nullptr},
  .pmuc = (uintptr_t)s_pmuc,
  .state = &s_codec_state,
};

PBL_AUDIO_CARD_DEFINE(s_speaker, "speaker", &s_codec.dai[PBL_AUDIO_PLAYBACK], nullptr, nullptr, 0,
                      0);
PBL_AUDIO_CARD_DEFINE(s_mic, "mic", &s_codec.dai[PBL_AUDIO_CAPTURE], nullptr, nullptr, 0, 0);

static void prv_period_done(const struct pbl_audio *audio, enum pbl_audio_dir dir, void *period,
                            const struct pbl_audio_pos *pos, void *arg) {
}

static struct pbl_audio_stream prv_stream(void) {
  return (struct pbl_audio_stream){
    .rate = 16000U,
    .channels = 1U,
    .buf = s_ring,
    .period_frames = PERIOD_FRAMES,
    .periods = PERIODS,
    .period_done = prv_period_done,
  };
}

static void prv_assert_powered(void) {
  pbl_test_assert_eq(s_clk, 1);
  pbl_test_assert((HXT_CR1 & PMUC_HXT_CR1_BUF_AUD_EN) != 0U);
}

// Nothing streams
static void prv_assert_idle(void) {
  pbl_test_assert_eq(s_idle_blocks, 0);
  pbl_test_assert_eq(REG(PLL_CFG5) & BIAS_CLOCKS, 0U);
#if defined(CONFIG_VIBBLE_POWER_EXPERIMENTS)
  pbl_test_assert_eq(s_clk, 0);
  pbl_test_assert_eq(HXT_CR1 & PMUC_HXT_CR1_BUF_AUD_EN, 0U);
#else
  prv_assert_powered();
#endif
}

PBL_TEST_SETUP(sf32lb_audcodec) {
  memset(s_regs, 0, sizeof(s_regs));
  memset(s_pmuc, 0, sizeof(s_pmuc));
  memset(&s_codec_state, 0, sizeof(s_codec_state));
  memset(&s_codec_dai_state, 0, sizeof(s_codec_dai_state));
  memset(&s_codec_adc_dai_state, 0, sizeof(s_codec_adc_dai_state));
  memset(&s_codec_device_state, 0, sizeof(s_codec_device_state));
  memset(&s_codec_adc_device_state, 0, sizeof(s_codec_adc_device_state));
  memset(&s_speaker_device_state, 0, sizeof(s_speaker_device_state));
  memset(&s_speaker_audio_state, 0, sizeof(s_speaker_audio_state));
  memset(&s_mic_device_state, 0, sizeof(s_mic_device_state));
  memset(&s_mic_audio_state, 0, sizeof(s_mic_audio_state));
  s_clk = 0;
  s_idle_blocks = 0;
  s_dma_prep_ret = 0;

  pbl_test_assert_eq(pbl_device_init(&s_speaker.dev), 0);
  pbl_test_assert_eq(pbl_device_init(&s_mic.dev), 0);

  struct pbl_audio_stream stream = prv_stream();
  s_ring = pbl_audio_buf_alloc(pbl_audio_ring_bytes(&stream));
  pbl_test_assert(s_ring != nullptr);
}

PBL_TEST_TEARDOWN(sf32lb_audcodec) {
  (void)pbl_audio_stop(&s_speaker, PBL_AUDIO_PLAYBACK);
  (void)pbl_audio_stop(&s_mic, PBL_AUDIO_CAPTURE);
  pbl_audio_buf_free(s_ring);
}

PBL_TEST(sf32lb_audcodec, idle_after_init) {
  prv_assert_idle();
}

PBL_TEST(sf32lb_audcodec, playback_clocks_stop_with_the_stream) {
  const struct pbl_audio_stream stream = prv_stream();

  for (int i = 0; i < 2; i++) {
    pbl_test_assert_eq(pbl_audio_start(&s_speaker, PBL_AUDIO_PLAYBACK, &stream), 0);
    prv_assert_powered();
    pbl_test_assert_eq(REG(PLL_CFG4) & DAC_CLOCKS, DAC_CLOCKS);
    pbl_test_assert_eq(REG(PLL_CFG5) & BIAS_CLOCKS, BIAS_CLOCKS);

    pbl_test_assert_eq(pbl_audio_stop(&s_speaker, PBL_AUDIO_PLAYBACK), 0);
    pbl_test_assert_eq(REG(PLL_CFG4) & DAC_CLOCKS, 0U);
    prv_assert_idle();
  }
}

PBL_TEST(sf32lb_audcodec, the_codec_stays_on_while_the_other_direction_streams) {
  const struct pbl_audio_stream stream = prv_stream();

  pbl_test_assert_eq(pbl_audio_start(&s_speaker, PBL_AUDIO_PLAYBACK, &stream), 0);
  pbl_test_assert_eq(pbl_audio_start(&s_mic, PBL_AUDIO_CAPTURE, &stream), 0);
  prv_assert_powered();

  pbl_test_assert_eq(pbl_audio_stop(&s_speaker, PBL_AUDIO_PLAYBACK), 0);
  prv_assert_powered();
  pbl_test_assert_eq(REG(PLL_CFG4) & DAC_CLOCKS, 0U);
  pbl_test_assert_eq(REG(PLL_CFG6) & ADC_CLOCKS, ADC_CLOCKS);

  pbl_test_assert_eq(pbl_audio_stop(&s_mic, PBL_AUDIO_CAPTURE), 0);
  pbl_test_assert_eq(REG(PLL_CFG6) & ADC_CLOCKS, 0U);
  prv_assert_idle();
}

PBL_TEST(sf32lb_audcodec, idle_after_a_start_that_failed) {
  const struct pbl_audio_stream stream = prv_stream();

  s_dma_prep_ret = -EIO;

  pbl_test_assert_eq(pbl_audio_start(&s_speaker, PBL_AUDIO_PLAYBACK, &stream), -EIO);
  prv_assert_idle();
  pbl_test_assert_eq(pbl_audio_start(&s_mic, PBL_AUDIO_CAPTURE, &stream), -EIO);
  prv_assert_idle();
}
