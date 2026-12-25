/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include <pbl/drivers/audio/sf32lb52.h>
#include <pbl/kernel/idle.h>
#include <pbl/kernel/time.h>
#include <pbl/kernel/work.h>

#include <pbl_test.h>

#define PERIOD_FRAMES 8U
#define PERIODS       2U
#define RATE          16000U

#define REGS_SIZE         0x100U
#define REG(regs, offset) ((regs)[(offset) / sizeof(uint32_t)])

static uint32_t s_regs[REGS_SIZE / sizeof(uint32_t)];
static int s_clk;
static int s_idle_blocks;
static int s_ldo;
static int s_dma_terminates;
static pbl_dma_callback_t s_dma_cb;
static void *s_dma_arg;
static struct pbl_work *s_work;

static void *s_ring;

struct pbl_workq pbl_sys_workq;

void pbl_work_init(struct pbl_work *work, pbl_work_fn_t fn) {
  *work = (struct pbl_work){.fn = fn};
}

bool pbl_work_submit(struct pbl_workq *q, struct pbl_work *work) {
  s_work = work;
  return true;
}

static void prv_run_work(void) {
  if (s_work != nullptr) {
    struct pbl_work *work = s_work;

    s_work = nullptr;
    work->fn(work);
  }
}

void pbl_irq_lock(void) {
}

void pbl_irq_unlock(void) {
}

void pbl_irq_enable(pbl_irq_t irq) {
}

void pbl_irq_disable(pbl_irq_t irq) {
}

void pbl_irq_clear_pending(pbl_irq_t irq) {
}

void pbl_mutex_init(struct pbl_mutex *mutex) {
}

int pbl_mutex_lock_lr(struct pbl_mutex *mutex, pbl_timeout_t timeout, uintptr_t lr) {
  return 0;
}

void pbl_mutex_unlock(struct pbl_mutex *mutex) {
}

uint64_t pbl_uptime_ticks(void) {
  return 0U;
}

uint64_t pbl_uptime_ms(void) {
  return 0U;
}

uint32_t arch_cycle_get_32(void) {
  return 0U;
}

uint32_t pbl_cycles_per_sec(void) {
  return 1000000U;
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

int pbl_reset_reset(const struct pbl_reset *rst) {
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
  s_dma_cb = callback;
  s_dma_arg = arg;
  return 0;
}

int pbl_dma_terminate(const struct pbl_dma_chan *chan) {
  s_dma_terminates++;
  return 0;
}

int pbl_dma_tx_status(const struct pbl_dma_chan *chan, size_t *residue) {
  *residue = 0U;
  return 0;
}

static int prv_dmic_prepare(const struct pbl_audio_codec *codec, enum pbl_audio_dir dir) {
  s_ldo++;
  return 0;
}

static int prv_dmic_unprepare(const struct pbl_audio_codec *codec, enum pbl_audio_dir dir) {
  s_ldo--;
  return 0;
}

static const struct pbl_audio_codec_ops s_dmic_ops = {
  .prepare = prv_dmic_prepare,
  .unprepare = prv_dmic_unprepare,
};

PBL_DEVICE_STATE_DEFINE(s_dmic);
static const struct pbl_audio_codec s_dmic = {
  .dev = PBL_DEVICE_INIT(s_dmic, "dmic", nullptr, nullptr),
  .ops = &s_dmic_ops,
};

PBL_AUDIO_DAI_STATE_DEFINE(s_pdm);
static struct pbl_audio_sf32lb52_pdm_state s_pdm_state;
static const struct pbl_dma_chan s_dma_chan = {0};
static const struct pbl_clk s_clk_obj = {0};
static const struct pbl_reset s_rst_obj = {0};
static const struct pbl_audio_sf32lb52_pdm s_pdm = {
  .dai = PBL_AUDIO_DAI_INIT(s_pdm, "pdm", nullptr, &pbl_audio_sf32lb52_pdm_ops),
  .base = (uintptr_t)s_regs,
  .irq = 1,
  .clk = s_clk_obj,
  .rst = s_rst_obj,
  .dma = &s_dma_chan,
  .pinctrl = nullptr,
  .state = &s_pdm_state,
};

PBL_AUDIO_CARD_DEFINE(s_card, "card", &s_pdm.dai, &s_dmic, nullptr, PBL_AUDIO_FMT_PDM, 0);
PBL_DEVICE_DEPENDS(s_card, &s_card.dev, &s_dmic.dev);

static int s_periods_elapsed;

static void prv_period_done(const struct pbl_audio *audio, enum pbl_audio_dir dir, void *period,
                            const struct pbl_audio_pos *pos, void *arg) {
  s_periods_elapsed++;
}

static struct pbl_audio_stream prv_stream(void) {
  return (struct pbl_audio_stream){
    .rate = RATE,
    .channels = 1U,
    .buf = s_ring,
    .period_frames = PERIOD_FRAMES,
    .periods = PERIODS,
    .period_done = prv_period_done,
  };
}

PBL_TEST_SETUP(sf32lb52_pdm) {
  memset(s_regs, 0, sizeof(s_regs));
  memset(&s_pdm_state, 0, sizeof(s_pdm_state));
  memset(&s_pdm_dai_state, 0, sizeof(s_pdm_dai_state));
  memset(&s_pdm_device_state, 0, sizeof(s_pdm_device_state));
  memset(&s_card_device_state, 0, sizeof(s_card_device_state));
  memset(&s_card_audio_state, 0, sizeof(s_card_audio_state));
  memset(&s_dmic_device_state, 0, sizeof(s_dmic_device_state));
  s_clk = 0;
  s_idle_blocks = 0;
  s_ldo = 0;
  s_dma_terminates = 0;
  s_dma_cb = nullptr;
  s_dma_arg = nullptr;
  s_work = nullptr;
  s_periods_elapsed = 0;

  pbl_test_assert_eq(pbl_device_init(&s_card.dev), 0);

  struct pbl_audio_stream stream = prv_stream();
  s_ring = pbl_audio_buf_alloc(pbl_audio_ring_bytes(&stream));
  pbl_test_assert(s_ring != nullptr);
}

PBL_TEST_TEARDOWN(sf32lb52_pdm) {
  (void)pbl_audio_stop(&s_card, PBL_AUDIO_CAPTURE);
  pbl_audio_buf_free(s_ring);
  pbl_test_assert_eq(s_clk, 0);
  pbl_test_assert_eq(s_idle_blocks, 0);
  pbl_test_assert_eq(s_ldo, 0);
}

PBL_TEST(sf32lb52_pdm, dma_error_stops_stream_and_releases_resources) {
  const struct pbl_audio_stream stream = prv_stream();

  pbl_test_assert_eq(pbl_audio_start(&s_card, PBL_AUDIO_CAPTURE, &stream), 0);
  pbl_test_assert(pbl_audio_is_running(&s_card, PBL_AUDIO_CAPTURE));
  pbl_test_assert_eq(s_clk, 1);
  pbl_test_assert_eq(s_idle_blocks, 1);
  pbl_test_assert_eq(s_ldo, 1);
  pbl_test_assert(s_dma_cb != nullptr);

  // The DMA reports a transfer error from its interrupt: stop is deferred to the system work
  // queue, so the interrupt does not touch the audio mutex
  s_dma_cb(s_dma_arg, -EIO);
  pbl_test_assert(pbl_audio_is_running(&s_card, PBL_AUDIO_CAPTURE));
  pbl_test_assert(s_work != nullptr);

  prv_run_work();

  pbl_test_assert(!pbl_audio_is_running(&s_card, PBL_AUDIO_CAPTURE));
  pbl_test_assert_eq(s_clk, 0);
  pbl_test_assert_eq(s_idle_blocks, 0);
  pbl_test_assert_eq(s_ldo, 0);
  pbl_test_assert(s_dma_terminates > 0);
  pbl_test_assert_eq(s_periods_elapsed, 0);
}
