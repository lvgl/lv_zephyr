/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_rx_dmac

#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/renesas_rx_cgc.h>
#include <zephyr/drivers/dma.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/sys_io.h>
#include <zephyr/sys/util.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(dma_renesas_rx_dmac, CONFIG_DMA_LOG_LEVEL);

#define DMAC_CH_STRIDE 0x40

#define DMAC_DMSAR 0x00
#define DMAC_DMDAR 0x04
#define DMAC_DMCRA 0x08
#define DMAC_DMTMD 0x10
#define DMAC_DMINT 0x13
#define DMAC_DMAMD 0x14
#define DMAC_DMCNT 0x1c
#define DMAC_DMREQ 0x1d
#define DMAC_DMSTS 0x1e
#define DMAC_DMCSL 0x1f

#define DMAC_DMAST 0x00
#define DMAC_DMIST 0x04

#define DMAC_DMTMD_DCTG_PERIPHERAL BIT(0)
#define DMAC_DMTMD_SZ              GENMASK(9, 8)
#define DMAC_DMTMD_DTS_NONE        BIT(13)

#define DMAC_DMINT_DTIE BIT(4)

#define DMAC_DMAMD_DM GENMASK(7, 6)
#define DMAC_DMAMD_SM GENMASK(15, 14)

#define DMAC_ADDR_FIXED     0U
#define DMAC_ADDR_INCREMENT 2U
#define DMAC_ADDR_DECREMENT 3U

#define DMAC_DMCNT_DTE BIT(0)

#define DMAC_DMREQ_SWREQ BIT(0)
#define DMAC_DMREQ_CLRS  BIT(4)

#define DMAC_DMSTS_DTIF BIT(4)
#define DMAC_DMSTS_ACT  BIT(7)

#define DMAC_DMAST_DMST BIT(0)

#define DMAC_MAX_COUNT UINT16_MAX

#define DMAC_STOP_TIMEOUT_US 1000

/* Channels 4 to 7 share one interrupt */
#define DMAC_SHARED_IRQ_FIRST_CH 4

struct dma_rx_dmac_config {
	mem_addr_t channels;
	mem_addr_t common;
	mem_addr_t dmrsr;
	const struct device *clock_dev;
	struct clock_control_rx_subsys_cfg clock_subsys;
	void (*irq_config)(void);
	uint8_t num_channels;
};

struct dma_rx_dmac_channel {
	dma_callback_t callback;
	void *user_data;
	uint32_t data_size;
	enum dma_channel_direction dir;
	uint8_t slot;
	bool peripheral;
	/* dma_start() enabled the trigger interrupt, which was disabled before */
	bool disable_slot;
};

struct dma_rx_dmac_data {
	struct dma_context ctx;
	struct dma_rx_dmac_channel *chan;
};

static inline mem_addr_t dmac_ch_reg(const struct dma_rx_dmac_config *cfg, uint32_t channel,
				     mem_addr_t offset)
{
	return cfg->channels + (channel * DMAC_CH_STRIDE) + offset;
}

static int dmac_addr_mode(uint16_t adj, uint32_t *mode)
{
	switch (adj) {
	case DMA_ADDR_ADJ_INCREMENT:
		*mode = DMAC_ADDR_INCREMENT;
		return 0;
	case DMA_ADDR_ADJ_DECREMENT:
		*mode = DMAC_ADDR_DECREMENT;
		return 0;
	case DMA_ADDR_ADJ_NO_CHANGE:
		*mode = DMAC_ADDR_FIXED;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static bool dmac_busy(const struct dma_rx_dmac_config *cfg, uint32_t channel)
{
	return ((sys_read8(dmac_ch_reg(cfg, channel, DMAC_DMCNT)) & DMAC_DMCNT_DTE) != 0U) ||
	       ((sys_read8(dmac_ch_reg(cfg, channel, DMAC_DMSTS)) & DMAC_DMSTS_ACT) != 0U);
}

static int dma_rx_dmac_config(const struct device *dev, uint32_t channel,
			      struct dma_config *config)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;
	struct dma_block_config *block = config->head_block;
	struct dma_rx_dmac_channel *chan;
	uint32_t sm;
	uint32_t dm;
	uint32_t count;
	uint16_t dmtmd;

	if (channel >= cfg->num_channels) {
		return -EINVAL;
	}

	if ((config->block_count != 1U) || (block == NULL) || config->cyclic ||
	    config->source_chaining_en || config->dest_chaining_en) {
		LOG_ERR("Only single block transfers are supported");
		return -ENOTSUP;
	}

	if ((config->source_data_size != config->dest_data_size) ||
	    !IN_RANGE(config->source_data_size, 1U, 8U) ||
	    !IS_POWER_OF_TWO(config->source_data_size)) {
		LOG_ERR("Unsupported data size %u/%u", config->source_data_size,
			config->dest_data_size);
		return -ENOTSUP;
	}

	count = block->block_size / config->source_data_size;
	if ((count == 0U) || (count > DMAC_MAX_COUNT) ||
	    ((block->block_size % config->source_data_size) != 0U)) {
		LOG_ERR("Unsupported block size %u", block->block_size);
		return -EINVAL;
	}

	if ((dmac_addr_mode(block->source_addr_adj, &sm) < 0) ||
	    (dmac_addr_mode(block->dest_addr_adj, &dm) < 0)) {
		return -ENOTSUP;
	}

	if (dmac_busy(cfg, channel)) {
		return -EBUSY;
	}

	chan = &data->chan[channel];
	chan->dir = config->channel_direction;
	chan->peripheral = (config->channel_direction != MEMORY_TO_MEMORY);
	chan->slot = config->dma_slot;
	chan->data_size = config->source_data_size;
	chan->callback = config->dma_callback;
	chan->user_data = config->user_data;

	dmtmd = DMAC_DMTMD_DTS_NONE |
		FIELD_PREP(DMAC_DMTMD_SZ, LOG2(chan->data_size));
	if (chan->peripheral) {
		dmtmd |= DMAC_DMTMD_DCTG_PERIPHERAL;
		sys_write8(chan->slot, cfg->dmrsr + (channel * sizeof(uint32_t)));
	}

	sys_write16(dmtmd, dmac_ch_reg(cfg, channel, DMAC_DMTMD));
	sys_write16(FIELD_PREP(DMAC_DMAMD_SM, sm) | FIELD_PREP(DMAC_DMAMD_DM, dm),
		    dmac_ch_reg(cfg, channel, DMAC_DMAMD));
	sys_write32(block->source_address, dmac_ch_reg(cfg, channel, DMAC_DMSAR));
	sys_write32(block->dest_address, dmac_ch_reg(cfg, channel, DMAC_DMDAR));
	sys_write32(count, dmac_ch_reg(cfg, channel, DMAC_DMCRA));
	sys_write8(0U, dmac_ch_reg(cfg, channel, DMAC_DMCSL));
	/* A peripheral channel's completion also releases its trigger interrupt */
	sys_write8(((chan->callback != NULL) || chan->peripheral) ? DMAC_DMINT_DTIE : 0U,
		   dmac_ch_reg(cfg, channel, DMAC_DMINT));

	return 0;
}

static void dmac_release_trigger(struct dma_rx_dmac_channel *chan)
{
	if (chan->disable_slot) {
		chan->disable_slot = false;
		irq_disable(chan->slot);
	}
}

static int dma_rx_dmac_reload(const struct device *dev, uint32_t channel, uint32_t src,
			      uint32_t dst, size_t size)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;
	uint32_t data_size;
	uint32_t count;

	if (channel >= cfg->num_channels) {
		return -EINVAL;
	}

	data_size = data->chan[channel].data_size;
	if (data_size == 0U) {
		/* Not configured yet */
		return -EINVAL;
	}

	count = size / data_size;
	if ((count == 0U) || (count > DMAC_MAX_COUNT) || ((size % data_size) != 0U)) {
		return -EINVAL;
	}

	if (dmac_busy(cfg, channel)) {
		return -EBUSY;
	}

	sys_write32(src, dmac_ch_reg(cfg, channel, DMAC_DMSAR));
	sys_write32(dst, dmac_ch_reg(cfg, channel, DMAC_DMDAR));
	sys_write32(count, dmac_ch_reg(cfg, channel, DMAC_DMCRA));

	return 0;
}

static int dma_rx_dmac_start(const struct device *dev, uint32_t channel)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;
	struct dma_rx_dmac_channel *chan;

	if (channel >= cfg->num_channels) {
		return -EINVAL;
	}

	chan = &data->chan[channel];

	sys_write8(0U, dmac_ch_reg(cfg, channel, DMAC_DMSTS));
	sys_write8(DMAC_DMCNT_DTE, dmac_ch_reg(cfg, channel, DMAC_DMCNT));

	if (chan->peripheral) {
		/*
		 * The channel sees the trigger's requests only while that interrupt is enabled;
		 * irq_enable() also clears a request left from before. Once the channel stops,
		 * the requests go to the CPU, so an interrupt that was disabled is disabled
		 * again then: on completion, by the channel's interrupt. A trigger request
		 * between the last transfer and that interrupt still reaches the CPU first if
		 * the trigger's priority is higher than the DMAC's, or equal with a smaller
		 * vector number; such a trigger needs a handler of its own.
		 */
		if (!irq_is_enabled(chan->slot)) {
			chan->disable_slot = true;
		}
		irq_enable(chan->slot);
	} else {
		sys_write8(DMAC_DMREQ_SWREQ | DMAC_DMREQ_CLRS,
			   dmac_ch_reg(cfg, channel, DMAC_DMREQ));
	}

	return 0;
}

static int dma_rx_dmac_stop(const struct device *dev, uint32_t channel)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;

	if (channel >= cfg->num_channels) {
		return -EINVAL;
	}

	sys_write8(0U, dmac_ch_reg(cfg, channel, DMAC_DMCNT));
	sys_write8(0U, dmac_ch_reg(cfg, channel, DMAC_DMREQ));
	dmac_release_trigger(&data->chan[channel]);

	/* A transfer already started finishes its current data first */
	if (!WAIT_FOR((sys_read8(dmac_ch_reg(cfg, channel, DMAC_DMSTS)) & DMAC_DMSTS_ACT) == 0U,
		      DMAC_STOP_TIMEOUT_US, NULL)) {
		return -EBUSY;
	}

	return 0;
}

static int dma_rx_dmac_get_status(const struct device *dev, uint32_t channel,
				  struct dma_status *status)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;
	struct dma_rx_dmac_channel *chan;
	uint32_t remaining;

	if (channel >= cfg->num_channels) {
		return -EINVAL;
	}

	chan = &data->chan[channel];
	remaining = sys_read32(dmac_ch_reg(cfg, channel, DMAC_DMCRA)) & DMAC_MAX_COUNT;

	*status = (struct dma_status){
		.busy = dmac_busy(cfg, channel),
		.dir = chan->dir,
		.pending_length = remaining * chan->data_size,
	};

	if (!status->busy) {
		status->pending_length = 0U;
	}

	return 0;
}

static void dmac_channel_isr(const struct device *dev, uint32_t channel)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	struct dma_rx_dmac_data *data = dev->data;
	struct dma_rx_dmac_channel *chan = &data->chan[channel];
	mem_addr_t dmsts = dmac_ch_reg(cfg, channel, DMAC_DMSTS);

	if ((sys_read8(dmsts) & DMAC_DMSTS_DTIF) == 0U) {
		return;
	}

	sys_write8(sys_read8(dmsts) & ~DMAC_DMSTS_DTIF, dmsts);
	dmac_release_trigger(chan);

	if (chan->callback != NULL) {
		chan->callback(dev, chan->user_data, channel, DMA_STATUS_COMPLETE);
	}
}

static void dmac_isr(const struct device *dev, uint32_t channel)
{
	const struct dma_rx_dmac_config *cfg = dev->config;

	if (channel < DMAC_SHARED_IRQ_FIRST_CH) {
		dmac_channel_isr(dev, channel);
		return;
	}

	for (uint32_t ch = DMAC_SHARED_IRQ_FIRST_CH; ch < cfg->num_channels; ch++) {
		if ((sys_read8(cfg->common + DMAC_DMIST) & BIT(ch)) != 0U) {
			dmac_channel_isr(dev, ch);
		}
	}
}

static bool dma_rx_dmac_chan_filter(const struct device *dev, int channel, void *filter_param)
{
	ARG_UNUSED(dev);

	if (filter_param == NULL) {
		return true;
	}

	return channel == *(int *)filter_param;
}

static DEVICE_API(dma, dma_rx_dmac_api) = {
	.config = dma_rx_dmac_config,
	.reload = dma_rx_dmac_reload,
	.start = dma_rx_dmac_start,
	.stop = dma_rx_dmac_stop,
	.get_status = dma_rx_dmac_get_status,
	.chan_filter = dma_rx_dmac_chan_filter,
};

static int dma_rx_dmac_init(const struct device *dev)
{
	const struct dma_rx_dmac_config *cfg = dev->config;
	int ret;

	if (!device_is_ready(cfg->clock_dev)) {
		return -ENODEV;
	}

	ret = clock_control_on(cfg->clock_dev, (clock_control_subsys_t)&cfg->clock_subsys);
	if (ret < 0) {
		return ret;
	}

	for (uint32_t ch = 0; ch < cfg->num_channels; ch++) {
		sys_write8(0U, dmac_ch_reg(cfg, ch, DMAC_DMCNT));
	}

	sys_write8(DMAC_DMAST_DMST, cfg->common + DMAC_DMAST);

	cfg->irq_config();

	return 0;
}

#define DMA_RX_DMAC_IRQ(n, name, channel)                                                          \
	IRQ_CONNECT(DT_INST_IRQ_BY_NAME(n, name, irq), DT_INST_IRQ_BY_NAME(n, name, priority),    \
		    dmac_isr_##n##_##channel, DEVICE_DT_INST_GET(n), 0);                           \
	irq_enable(DT_INST_IRQ_BY_NAME(n, name, irq));

#define DMA_RX_DMAC_ISR(n, channel)                                                                \
	static void dmac_isr_##n##_##channel(const void *arg)                                      \
	{                                                                                          \
		dmac_isr((const struct device *)arg, channel);                                     \
	}

#define DMA_RX_DMAC_INIT(n)                                                                        \
	DMA_RX_DMAC_ISR(n, 0)                                                                      \
	DMA_RX_DMAC_ISR(n, 1)                                                                      \
	DMA_RX_DMAC_ISR(n, 2)                                                                      \
	DMA_RX_DMAC_ISR(n, 3)                                                                      \
	DMA_RX_DMAC_ISR(n, 4)                                                                      \
	static void dma_rx_dmac_irq_config_##n(void)                                               \
	{                                                                                          \
		DMA_RX_DMAC_IRQ(n, ch0, 0)                                                         \
		DMA_RX_DMAC_IRQ(n, ch1, 1)                                                         \
		DMA_RX_DMAC_IRQ(n, ch2, 2)                                                         \
		DMA_RX_DMAC_IRQ(n, ch3, 3)                                                         \
		DMA_RX_DMAC_IRQ(n, ch4_7, 4)                                                       \
	}                                                                                          \
	static const struct dma_rx_dmac_config dma_rx_dmac_config_##n = {                          \
		.channels = DT_INST_REG_ADDR_BY_NAME(n, channels),                                 \
		.common = DT_INST_REG_ADDR_BY_NAME(n, common),                                     \
		.dmrsr = DT_INST_REG_ADDR_BY_NAME(n, dmrsr),                                       \
		.clock_dev = DEVICE_DT_GET(DT_INST_CLOCKS_CTLR(n)),                                \
		.clock_subsys =                                                                    \
			{                                                                          \
				.mstp = DT_INST_CLOCKS_CELL(n, mstp),                              \
				.stop_bit = DT_INST_CLOCKS_CELL(n, stop_bit),                      \
			},                                                                         \
		.irq_config = dma_rx_dmac_irq_config_##n,                                          \
		.num_channels = DT_INST_PROP(n, dma_channels),                                     \
	};                                                                                         \
	static struct dma_rx_dmac_channel dma_rx_dmac_channels_##n[DT_INST_PROP(n, dma_channels)]; \
	ATOMIC_DEFINE(dma_rx_dmac_atomic_##n, DT_INST_PROP(n, dma_channels));                      \
	static struct dma_rx_dmac_data dma_rx_dmac_data_##n = {                                    \
		.ctx =                                                                             \
			{                                                                          \
				.magic = DMA_MAGIC,                                                \
				.dma_channels = DT_INST_PROP(n, dma_channels),                     \
				.atomic = dma_rx_dmac_atomic_##n,                                  \
			},                                                                         \
		.chan = dma_rx_dmac_channels_##n,                                                  \
	};                                                                                         \
	DEVICE_DT_INST_DEFINE(n, dma_rx_dmac_init, NULL, &dma_rx_dmac_data_##n,                    \
			      &dma_rx_dmac_config_##n, POST_KERNEL, CONFIG_DMA_INIT_PRIORITY,      \
			      &dma_rx_dmac_api);

DT_INST_FOREACH_STATUS_OKAY(DMA_RX_DMAC_INIT)
