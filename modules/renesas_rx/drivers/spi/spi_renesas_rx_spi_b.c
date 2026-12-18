/*
 * Copyright (c) 2026 Renesas Electronics Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_rx_spi_b

#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/drivers/clock_control/renesas_rx_cgc.h>
#include <zephyr/irq.h>

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
#include <zephyr/drivers/dma.h>
#endif

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
#include <zephyr/drivers/interrupt_controller/intc_renesas_rx_icum_grp_irq.h>
#endif

#include "r_spi_b.h"
#include "bsp_icu.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(rx_spi_b);

#include "spi_context.h"

/* Not in Zephyr v4.5.0: the first is only a hint to the compiler */
#define DEVICE_DT_INST_ASSUME_ANY(dev)

static inline void spi_context_clear_completion(struct spi_context *ctx)
{
#ifdef CONFIG_MULTITHREADING
	k_sem_reset(&ctx->sync);
#else
	atomic_set(&ctx->ready, 0);
#endif
}

#define ICU_EVENT_RSPI_SPRI(channel) CONCAT(ICU_EVENT_RSPI, channel, _SPRI)
#define ICU_EVENT_RSPI_SPTI(channel) CONCAT(ICU_EVENT_RSPI, channel, _SPTI)
#define ICU_EVENT_RSPI_SPCI(channel) CONCAT(ICU_EVENT_RSPI, channel, _SPCI)

#define SPI_CMD_FULL_DUPLEX (0x0)
#define SPI_CMD_TX_ONLY     (0x1)
#define SPI_CMD_RX_ONLY     (0x2)

struct rx_spi_b_config {
	const struct pinctrl_dev_config *pcfg;
	const struct device *clock_dev;
	const struct clock_control_rx_subsys_cfg clock_subsys;
	const struct device *spei_ctrl;
	uint8_t spei_num;
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
	void (*irq_config_func)(const struct device *dev);
	void (*spti_isr)(const struct device *dev);
	void (*spri_isr)(const struct device *dev);
	void (*spci_isr)(const struct device *dev);
#endif
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	const transfer_instance_t *dma_tx;
	const transfer_instance_t *dma_rx;
#endif
};

struct rx_spi_b_data {
	struct spi_context context;
	struct st_spi_b_instance_ctrl spi;
	uint8_t dfs;
	struct st_spi_cfg fsp_config;
	struct st_spi_b_extended_cfg fsp_config_extend;
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
	uint32_t data_len;
#endif
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	/* Segments are sent as bursts, without idle time between the frames */
	bool dma_burst;
	/* The last frame of the burst, which the CPU sends once the transmit DMA has ended */
	const void *dma_last_frame;
	uint8_t dma_last_size;
#endif
};

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
void spi_b_rxi_isr(void);
void spi_b_txi_isr(void);
void spi_b_tei_isr(void);
void spi_b_eri_isr(void);
#endif

#define SPI_B_RENESAS_RX_IRQ_GET(id, name, cell)                                                   \
	COND_CODE_1(DT_IRQ_HAS_NAME(id, name), (DT_IRQ_BY_NAME(id, name, cell)),                   \
		    ((IRQn_Type) FSP_INVALID_VECTOR))

#define SPI_B_GROUP_IRQ(id, name) DT_IRQ(DT_IRQ_INTC_BY_NAME(id, name), irq)

static bool rx_spi_b_transfer_ongoing(struct rx_spi_b_data *data)
{
#if defined(CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT)
	return (spi_context_tx_on(&data->context) || spi_context_rx_on(&data->context));
#else
	if (spi_context_total_tx_len(&data->context) < spi_context_total_rx_len(&data->context)) {
		return (spi_context_tx_on(&data->context) || spi_context_rx_on(&data->context));
	} else {
		return (spi_context_tx_on(&data->context) && spi_context_rx_on(&data->context));
	}
#endif
}

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
void spi_b_tx_dmac_callback(spi_b_instance_ctrl_t const *const p_ctrl);
void spi_b_rx_dmac_callback(spi_b_instance_ctrl_t const *const p_ctrl);

/*
 * A transfer instance of the FSP SPI_B module, carried out by a channel of the Zephyr DMA API.
 * The channel is triggered by the SPI's receive buffer full or transmit buffer empty interrupt.
 */
#define RX_SPI_B_FIFO_DEPTH 4

struct rx_spi_b_dma {
	const struct device *dev;
	const struct device *spi;
	uint32_t channel;
	uint8_t slot;
	bool rx;
};

/*
 * The controller holds the last frame of a burst until SSLKP is cleared, which takes effect for the
 * frames still to be written only: so SSLKP is cleared with the transmit FIFO empty, and the CPU
 * writes the last frame.
 */
static void rx_spi_b_dma_send_last(struct rx_spi_b_data *data)
{
	R_SPI_B0_Type *regs = data->spi.p_regs;
	uint32_t frame;

	switch (data->dma_last_size) {
	case 4:
		frame = *(const uint32_t *)data->dma_last_frame;
		break;
	case 2:
		frame = *(const uint16_t *)data->dma_last_frame;
		break;
	default:
		frame = *(const uint8_t *)data->dma_last_frame;
		break;
	}
	data->dma_last_frame = NULL;

	while (regs->SPTFSR_b.FREE != RX_SPI_B_FIFO_DEPTH) {
	}
	regs->SPCMD0_b.SSLKP = 0;
	regs->SPDR = frame;
}

static void rx_spi_b_dma_callback(const struct device *dma_dev, void *user_data, uint32_t channel,
				  int status)
{
	const struct rx_spi_b_dma *dma = user_data;
	struct rx_spi_b_data *data = dma->spi->data;

	ARG_UNUSED(dma_dev);
	ARG_UNUSED(channel);
	ARG_UNUSED(status);

	if (dma->rx) {
		spi_b_rx_dmac_callback(&data->spi);
	} else {
		if (data->dma_last_frame != NULL) {
			rx_spi_b_dma_send_last(data);
		}
		spi_b_tx_dmac_callback(&data->spi);
	}
}

static int rx_spi_b_dma_addr_adj(transfer_addr_mode_t mode, uint16_t *adj)
{
	switch (mode) {
	case TRANSFER_ADDR_MODE_FIXED:
		*adj = DMA_ADDR_ADJ_NO_CHANGE;
		return 0;
	case TRANSFER_ADDR_MODE_INCREMENTED:
		*adj = DMA_ADDR_ADJ_INCREMENT;
		return 0;
	case TRANSFER_ADDR_MODE_DECREMENTED:
		*adj = DMA_ADDR_ADJ_DECREMENT;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static fsp_err_t rx_spi_b_dma_open(transfer_ctrl_t *const p_ctrl, transfer_cfg_t const *const p_cfg)
{
	const struct rx_spi_b_dma *dma = p_ctrl;

	ARG_UNUSED(p_cfg);

	return device_is_ready(dma->dev) ? FSP_SUCCESS : FSP_ERR_NOT_OPEN;
}

static fsp_err_t rx_spi_b_dma_reconfigure(transfer_ctrl_t *const p_ctrl, transfer_info_t *p_info)
{
	struct rx_spi_b_dma *dma = p_ctrl;
	struct rx_spi_b_data *data = dma->spi->data;
	uint32_t size = BIT(p_info->transfer_settings_u.transfer_settings_word_b.size);
	uint32_t frames = p_info->length;

	if (!dma->rx) {
		data->dma_last_frame = NULL;
		if (data->dma_burst && (frames > 1U)) {
			frames--;
			data->dma_last_size = size;
			data->dma_last_frame = p_info->p_src;
			if (p_info->transfer_settings_u.transfer_settings_word_b.src_addr_mode ==
			    TRANSFER_ADDR_MODE_INCREMENTED) {
				data->dma_last_frame =
					(const uint8_t *)p_info->p_src + (frames * size);
			}
		}
	}

	struct dma_block_config block = {
		.source_address = (uint32_t)p_info->p_src,
		.dest_address = (uint32_t)p_info->p_dest,
		.block_size = frames * size,
	};
	struct dma_config config = {
		.dma_slot = dma->slot,
		.channel_direction = dma->rx ? PERIPHERAL_TO_MEMORY : MEMORY_TO_PERIPHERAL,
		.source_data_size = size,
		.dest_data_size = size,
		.block_count = 1,
		.head_block = &block,
		.user_data = dma,
		.dma_callback = rx_spi_b_dma_callback,
	};

	uint16_t src_adj;
	uint16_t dest_adj;

	if ((rx_spi_b_dma_addr_adj(p_info->transfer_settings_u.transfer_settings_word_b
					   .src_addr_mode,
				   &src_adj) < 0) ||
	    (rx_spi_b_dma_addr_adj(p_info->transfer_settings_u.transfer_settings_word_b
					   .dest_addr_mode,
				   &dest_adj) < 0)) {
		return FSP_ERR_UNSUPPORTED;
	}

	block.source_addr_adj = src_adj;
	block.dest_addr_adj = dest_adj;

	/* A channel left running by a transfer that failed cannot be configured */
	(void)dma_stop(dma->dev, dma->channel);

	if ((dma_config(dma->dev, dma->channel, &config) < 0) ||
	    (dma_start(dma->dev, dma->channel) < 0)) {
		LOG_ERR("DMA channel %u setup failed", dma->channel);
		return FSP_ERR_INVALID_ARGUMENT;
	}

	return FSP_SUCCESS;
}

static fsp_err_t rx_spi_b_dma_info_get(transfer_ctrl_t *const p_ctrl,
				       transfer_properties_t *const p_properties)
{
	ARG_UNUSED(p_ctrl);

	*p_properties = (transfer_properties_t){
		.transfer_length_max = UINT16_MAX,
	};

	return FSP_SUCCESS;
}

static fsp_err_t rx_spi_b_dma_close(transfer_ctrl_t *const p_ctrl)
{
	const struct rx_spi_b_dma *dma = p_ctrl;

	(void)dma_stop(dma->dev, dma->channel);

	return FSP_SUCCESS;
}

static const transfer_api_t rx_spi_b_dma_api = {
	.open = rx_spi_b_dma_open,
	.reconfigure = rx_spi_b_dma_reconfigure,
	.infoGet = rx_spi_b_dma_info_get,
	.close = rx_spi_b_dma_close,
};

static void rx_spi_b_dma_abort(struct rx_spi_b_data *data)
{
	const transfer_instance_t *const transfers[] = {
		data->fsp_config.p_transfer_tx,
		data->fsp_config.p_transfer_rx,
	};

	ARRAY_FOR_EACH(transfers, i) {
		if (transfers[i] != NULL) {
			(void)rx_spi_b_dma_close(transfers[i]->p_ctrl);
		}
	}
	data->dma_last_frame = NULL;
}
#endif /* CONFIG_SPI_RENESAS_RX_SPI_B_DMA */

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
/* Starts the transfer of the current buffers, as far as neither of them changes */
static fsp_err_t rx_spi_b_start_segment(struct rx_spi_b_data *data)
{
	spi_bit_width_t spi_width =
		(spi_bit_width_t)(SPI_WORD_SIZE_GET(data->context.config->operation) - 1);

	/* The total lengths are in bytes, data_len is in frames. */
	if (data->context.rx_len == 0) {
		data->data_len = spi_context_is_peripheral(&data->context)
					 ? spi_context_total_tx_len(&data->context) / data->dfs
					 : data->context.tx_len;
	} else if (data->context.tx_len == 0) {
		data->data_len = spi_context_is_peripheral(&data->context)
					 ? spi_context_total_rx_len(&data->context) / data->dfs
					 : data->context.rx_len;
	} else {
		data->data_len = spi_context_is_peripheral(&data->context)
					 ? MAX(spi_context_total_tx_len(&data->context),
					       spi_context_total_rx_len(&data->context)) /
						   data->dfs
					 : MIN(data->context.tx_len, data->context.rx_len);
	}

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	/* A DMA transfer count is 16 bits wide; the rest follows in another segment */
	if (data->fsp_config.p_transfer_tx != NULL) {
		data->data_len = MIN(data->data_len, UINT16_MAX);
	}

	if (data->dma_burst) {
		data->spi.p_regs->SPCMD0_b.SSLKP = (data->data_len > 1U) ? 1U : 0U;
	}
#endif

	if (data->context.rx_buf == NULL) {
		return R_SPI_B_Write(&data->spi, data->context.tx_buf, data->data_len, spi_width);
	}
	if (data->context.tx_buf == NULL) {
		return R_SPI_B_Read(&data->spi, data->context.rx_buf, data->data_len, spi_width);
	}
	return R_SPI_B_WriteRead(&data->spi, data->context.tx_buf, data->context.rx_buf,
				 data->data_len, spi_width);
}

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
/*
 * The DMA channels are set up by the FSP module at the start of a transfer, and the transmit
 * buffer empty interrupt that triggers the first frame comes only when SPE goes to 1. So the
 * controller is stopped, as at the end of a transfer, before the next segment starts.
 */
static void rx_spi_b_dma_next_segment(const struct device *dev)
{
	struct rx_spi_b_data *data = dev->data;

	R_BSP_IrqDisable(data->fsp_config.tei_irq);

	/* Clearing SPE raises a transmit buffer empty request */
	R_BSP_IrqDisable(data->fsp_config.txi_irq);
	data->spi.p_regs->SPCR_b.SPE = 0;
	R_BSP_IrqEnable(data->fsp_config.txi_irq);

	if (rx_spi_b_start_segment(data) != FSP_SUCCESS) {
		spi_context_cs_control(&data->context, false);
		spi_context_complete(&data->context, dev, -EIO);
	}
}
#endif

static void rx_spi_b_retransmit(struct rx_spi_b_data *data)
{
	spi_bit_width_t spi_width =
		(spi_bit_width_t)(SPI_WORD_SIZE_GET(data->context.config->operation) - 1);

	if (data->context.rx_len == 0) {
		data->data_len = data->context.tx_len;
		data->spi.p_tx_data = data->context.tx_buf;
		data->spi.p_rx_data = NULL;
	} else if (data->context.tx_len == 0) {
		data->data_len = data->context.rx_len;
		data->spi.p_tx_data = NULL;
		data->spi.p_rx_data = data->context.rx_buf;
	} else {
		data->data_len = MIN(data->context.tx_len, data->context.rx_len);
		data->spi.p_tx_data = data->context.tx_buf;
		data->spi.p_rx_data = data->context.rx_buf;
	}

	data->spi.bit_width = spi_width;
	data->spi.rx_count = 0;
	data->spi.tx_count = 0;
	data->spi.count = data->data_len;

	/*
	 * RSPIA only leaves the idle state (SPSR.IDLNF) once new data is written into
	 * SPDR while SPE is still set; clearing SPTEFC alone does not resume clocking.
	 * SPE is intentionally left enabled across segments here, so prime the shift
	 * register directly, mirroring what R_SPI_B_Write/Read/WriteRead does on the
	 * initial kick-off, otherwise the transfer silently stalls at the segment
	 * boundary and the caller eventually times out.
	 */
	if (data->spi.p_tx_data == NULL) {
		data->spi.p_regs->SPDR = 0;
	} else if (data->spi.bit_width > SPI_BIT_WIDTH_16_BITS) {
		data->spi.p_regs->SPDR = ((uint32_t *)data->spi.p_tx_data)[0];
	} else if (data->spi.bit_width > SPI_BIT_WIDTH_8_BITS) {
		data->spi.p_regs->SPDR = ((uint16_t *)data->spi.p_tx_data)[0];
	} else {
		data->spi.p_regs->SPDR = ((uint8_t *)data->spi.p_tx_data)[0];
	}
	data->spi.tx_count = 1;

	data->spi.p_regs->SPSCLR = R_SPI_B0_SPSCLR_SPTEFC_Msk;
}

static void rx_spi_b_spri_isr(const struct device *dev)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	const struct rx_spi_b_config *config = dev->config;
#ifndef CONFIG_SPI_PERIPHERAL
	config->spri_isr(dev);
#else
	struct rx_spi_b_data *data = dev->data;

	config->spri_isr(dev);
	if (spi_context_is_peripheral(&data->context) && data->spi.rx_count == data->spi.count) {

		if (data->context.rx_buf != NULL && data->context.tx_buf != NULL) {
			data->context.recv_frames = MIN(spi_context_total_tx_len(&data->context),
							spi_context_total_rx_len(&data->context)) /
						    data->dfs;
		} else if (data->context.tx_buf == NULL) {
			data->context.recv_frames = data->data_len;
		} else {
			/* Do nothing */
		}

		R_BSP_IrqDisable(data->fsp_config.tei_irq);

		R_BSP_IrqDisable(data->fsp_config.txi_irq);

		/* Disable the SPI Transfer. */
		data->spi.p_regs->SPCR_b.SPE = 0;

		/* Re-enable the TXI IRQ and clear the pending IRQ. */
		R_BSP_IrqEnable(data->fsp_config.txi_irq);

		spi_context_cs_control(&data->context, false);
		spi_context_complete(&data->context, dev, 0);
	}
#endif
}

static void rx_spi_b_spci_isr(const struct device *dev)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	struct rx_spi_b_data *data = dev->data;
	const struct rx_spi_b_config *config = dev->config;

	if (data->spi.rx_count == data->spi.count) {
		spi_context_update_rx(&data->context, data->dfs, data->data_len);
	}
	if (data->spi.tx_count == data->spi.count) {
		spi_context_update_tx(&data->context, data->dfs, data->data_len);
	}
	if (rx_spi_b_transfer_ongoing(data)) {
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
		if (data->fsp_config.p_transfer_tx != NULL) {
			rx_spi_b_dma_next_segment(dev);
			return;
		}
#endif
		rx_spi_b_retransmit(data);
	} else {
		config->spci_isr(dev);
	}
}

static void rx_spi_b_spti_isr(const struct device *dev)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	const struct rx_spi_b_config *config = dev->config;

	config->spti_isr(dev);
}

static void rx_spi_b_callback(spi_callback_args_t *p_args)
{
	struct device *dev = (struct device *)p_args->p_context;
	struct rx_spi_b_data *data = dev->data;

	switch (p_args->event) {
	case SPI_EVENT_TRANSFER_COMPLETE:
		spi_context_cs_control(&data->context, false);
		spi_context_complete(&data->context, dev, 0);
		break;
	case SPI_EVENT_ERR_MODE_FAULT:    /* Mode fault error */
	case SPI_EVENT_ERR_READ_OVERFLOW: /* Read overflow error */
	case SPI_EVENT_ERR_PARITY:        /* Parity error */
	case SPI_EVENT_ERR_OVERRUN:       /* Overrun error */
	case SPI_EVENT_ERR_FRAMING:       /* Framing error */
	case SPI_EVENT_ERR_MODE_UNDERRUN: /* Underrun error */
		spi_context_cs_control(&data->context, false);
		spi_context_complete(&data->context, dev, -EIO);
		break;
	default:
		break;
	}
}
#endif

#ifndef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
static void rx_spi_b_transceive_peripheral(struct rx_spi_b_data *data)
{
	R_SPI_B0_Type *p_spi_reg = data->spi.p_regs;

	if (p_spi_reg->SPSR_b.SPTEF && spi_context_tx_on(&data->context)) {
		uint32_t tx;

		if (data->context.tx_buf != NULL) {
			if (data->dfs > 2) {
				tx = *(const uint32_t *)(data->context.tx_buf);
			} else if (data->dfs > 1) {
				tx = *(const uint16_t *)(data->context.tx_buf);
			} else {
				tx = *(const uint8_t *)(data->context.tx_buf);
			}
		} else {
			tx = 0;
		}
		/* Clear Transmit Empty flag */
		p_spi_reg->SPSCLR = R_SPI_B0_SPSCLR_SPTEFC_Msk;

		p_spi_reg->SPDR = tx;

		spi_context_update_tx(&data->context, data->dfs, 1);
	} else {
		p_spi_reg->SPCR_b.SPTIE = 0;
	}

	if (p_spi_reg->SPSR_b.SPRF && spi_context_rx_buf_on(&data->context)) {
		uint32_t rx;

		rx = p_spi_reg->SPDR;
		/* Clear Receive Full flag */
		p_spi_reg->SPSCLR = R_SPI_B0_SPSCLR_SPRFC_Msk;
		if (data->dfs > 2) {
			UNALIGNED_PUT(rx, (uint32_t *)data->context.rx_buf);
		} else if (data->dfs > 1) {
			UNALIGNED_PUT(rx, (uint16_t *)data->context.rx_buf);
		} else {
			UNALIGNED_PUT(rx, (uint8_t *)data->context.rx_buf);
		}
		spi_context_update_rx(&data->context, data->dfs, 1);
	}
}

static void rx_spi_b_transceive_controller(struct rx_spi_b_data *data)
{
	R_SPI_B0_Type *p_spi_reg = data->spi.p_regs;
	uint32_t tx;
	uint32_t rx;

	/* Tx transfer*/
	if (spi_context_tx_buf_on(&data->context)) {
		if (data->dfs > 2) {
			tx = *(const uint32_t *)(data->context.tx_buf);
		} else if (data->dfs > 1) {
			tx = *(const uint16_t *)(data->context.tx_buf);
		} else {
			tx = *(const uint8_t *)(data->context.tx_buf);
		}
	} else {
		tx = 0U;
	}

	while (!p_spi_reg->SPSR_b.SPTEF) {
	}
	p_spi_reg->SPDR = tx;

	/* Clear Transmit Empty flag */
	p_spi_reg->SPSCLR = R_SPI_B0_SPSCLR_SPTEFC_Msk;
	spi_context_update_tx(&data->context, data->dfs, 1);
	/* Rx receive */

	if (spi_context_rx_on(&data->context)) {
		while (!p_spi_reg->SPSR_b.SPRF) {
		}
		rx = p_spi_reg->SPDR;
		/* Clear Receive Full flag */
		p_spi_reg->SPSCLR = R_SPI_B0_SPSCLR_SPRFC_Msk;
		if (data->dfs > 2) {
			UNALIGNED_PUT(rx, (uint32_t *)data->context.rx_buf);
		} else if (data->dfs > 1) {
			UNALIGNED_PUT(rx, (uint16_t *)data->context.rx_buf);
		} else {
			UNALIGNED_PUT(rx, (uint8_t *)data->context.rx_buf);
		}
		spi_context_update_rx(&data->context, data->dfs, 1);
	}
}

static void rx_spi_b_transceive_data(struct rx_spi_b_data *data)
{
	uint16_t operation = data->context.config->operation;

	if (SPI_OP_MODE_GET(operation) == SPI_OP_MODE_CONTROLLER) {
		rx_spi_b_transceive_controller(data);
	} else {
		rx_spi_b_transceive_peripheral(data);
	}
}
#endif

static spi_b_clock_source_t rx_spi_b_clock_name(const struct device *clock_dev)
{
	const char *clock_dev_name = clock_dev->name;

	if (strcmp(clock_dev_name, "spiclk") == 0 || strcmp(clock_dev_name, "scispiclk") == 0) {
		return SPI_B_CLOCK_SOURCE_SCISPICLK;
	}

	return SPI_B_CLOCK_SOURCE_PCLK;
}

static int rx_spi_b_configure(const struct device *dev, const struct spi_config *config)
{
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	const struct rx_spi_b_config *cfg = dev->config;
#endif
	struct rx_spi_b_data *data = dev->data;
	fsp_err_t err;
	uint8_t word_size = SPI_WORD_SIZE_GET(config->operation);

	if (spi_context_configured(&data->context, config)) {
		/* Nothing to do */
		return 0;
	}

	if ((config->operation & SPI_FRAME_FORMAT_TI) == SPI_FRAME_FORMAT_TI) {
		return -ENOTSUP;
	}

	if (word_size < 4 || word_size > 32) {
		LOG_ERR("Unsupported SPI word size: %u", word_size);
		return -ENOTSUP;
	}

	if (data->spi.open != 0U) {
		err = R_SPI_B_Close(&data->spi);
		if (err != FSP_SUCCESS) {
			LOG_ERR("Failed to close SPI channel: %d", err);
			return -EIO;
		}
	}
	data->context.config = NULL;

	if ((config->operation & SPI_OP_MODE_PERIPHERAL) != 0U) {
		data->fsp_config.operating_mode = SPI_MODE_SLAVE;
	} else {
		data->fsp_config.operating_mode = SPI_MODE_MASTER;
	}

	if ((SPI_MODE_GET(config->operation) & SPI_MODE_CPOL) != 0U) {
		data->fsp_config.clk_polarity = SPI_CLK_POLARITY_HIGH;
	} else {
		data->fsp_config.clk_polarity = SPI_CLK_POLARITY_LOW;
	}

	if ((SPI_MODE_GET(config->operation) & SPI_MODE_CPHA) != 0U) {
		data->fsp_config.clk_phase = SPI_CLK_PHASE_EDGE_EVEN;
	} else {
		data->fsp_config.clk_phase = SPI_CLK_PHASE_EDGE_ODD;
	}

	if ((config->operation & SPI_TRANSFER_LSB) != 0U) {
		data->fsp_config.bit_order = SPI_BIT_ORDER_LSB_FIRST;
	} else {
		data->fsp_config.bit_order = SPI_BIT_ORDER_MSB_FIRST;
	}

	if (config->frequency > 0) {
		err = R_SPI_B_CalculateBitrate(config->frequency,
					       data->fsp_config_extend.clock_source,
					       &data->fsp_config_extend.spck_div);
		if (err != FSP_SUCCESS) {
			LOG_ERR("Failed to calculate bitrate: %d", err);
			return -EINVAL;
		}
	}

	data->fsp_config_extend.spi_comm = SPI_B_COMMUNICATION_FULL_DUPLEX;

	if (spi_cs_is_gpio(config) || !IS_ENABLED(CONFIG_SPI_RENESAS_RX_SPI_B_USE_HW_SS)) {
		data->fsp_config_extend.spi_clksyn = SPI_B_SSL_MODE_CLK_SYN;
	} else {
		data->fsp_config_extend.spi_clksyn = SPI_B_SSL_MODE_SPI;
		data->fsp_config_extend.ssl_select = SPI_B_SSL_SELECT_SSL0;
	}

	data->fsp_config.p_extend = &data->fsp_config_extend;

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	/* A peripheral mode transfer ends in the receive interrupt, which the DMA would take */
	if (SPI_OP_MODE_GET(config->operation) == SPI_OP_MODE_CONTROLLER) {
		data->fsp_config.p_transfer_tx = cfg->dma_tx;
		data->fsp_config.p_transfer_rx = cfg->dma_rx;
	} else {
		data->fsp_config.p_transfer_tx = NULL;
		data->fsp_config.p_transfer_rx = NULL;
	}
#endif

	err = R_SPI_B_Open(&data->spi, &data->fsp_config);
	if (err != FSP_SUCCESS) {
		LOG_ERR("R_SPI_B_Open error: %d", err);
		return -EINVAL;
	}

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
	/*
	 * Frames outside a burst are separated by ~2.5 RSPCK of delays, and without the delays
	 * CPHA = 0 frames lose their first bit. So DMA transfers run as bursts (SSLKP = 1) without
	 * the delay between frames. Only in clock synchronous mode: SSLKP also keeps the hardware
	 * SSL asserted, which the end of every burst would drop.
	 */
	data->dma_burst = (data->fsp_config.p_transfer_tx != NULL) &&
			  (data->fsp_config_extend.spi_clksyn == SPI_B_SSL_MODE_CLK_SYN);
	if (data->dma_burst) {
		data->spi.p_regs->SPCR_b.SCKDDIS = 1;
	}
#endif

	/* Internal loopback: the receiver reads the transmitted data instead of the MISO pin */
	if ((config->operation & SPI_MODE_LOOP) != 0U) {
		data->spi.p_regs->SPPCR_b.SPLP2 = 1;
	}

	data->context.config = config;

	return 0;
}

static int rx_spi_b_transceive_common(const struct device *dev, const struct spi_config *config,
				      const struct spi_buf_set *tx_bufs,
				      const struct spi_buf_set *rx_bufs, bool asynchronous,
				      spi_callback_t cb, void *userdata)
{
	struct rx_spi_b_data *data = dev->data;
	R_SPI_B0_Type *p_spi_reg;
	int ret = 0;

	if (!tx_bufs && !rx_bufs) {
		return 0;
	}

#ifndef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
	if (asynchronous) {
		return -ENOTSUP;
	}
#endif

	spi_context_lock(&data->context, asynchronous, cb, userdata, config);
	ret = rx_spi_b_configure(dev, config);
	if (ret) {
		goto end_transceive;
	}

	data->dfs = ((SPI_WORD_SIZE_GET(config->operation) - 1) / 8) + 1;
	p_spi_reg = data->spi.p_regs;
	/* Set buffers info */
	spi_context_buffers_setup(&data->context, tx_bufs, rx_bufs, data->dfs);
	spi_context_cs_control(&data->context, true);
	if ((!spi_context_tx_buf_on(&data->context)) && (!spi_context_rx_buf_on(&data->context))) {
		/* If current buffer has no data, do nothing */
		spi_context_cs_control(&data->context, false);
		goto end_transceive;
	}
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
	fsp_err_t fsp_ret = rx_spi_b_start_segment(data);

	if (fsp_ret != FSP_SUCCESS) {
		LOG_ERR("SPI transfer start failed: %d", fsp_ret);
		spi_context_cs_control(&data->context, false);
		ret = -EIO;
		goto end_transceive;
	}

	ret = spi_context_wait_for_completion(&data->context);
	if (ret != 0) {
		/*
		 * Abort the transfer and drop a completion a late ISR may still signal. As in
		 * the FSP's own stops: clearing SPE raises a transmit request, which
		 * R_BSP_IrqEnable() clears again with any receive request left, and the idle
		 * interrupt stays off until the next transfer enables it.
		 */
		R_BSP_IrqDisable(data->fsp_config.tei_irq);
		R_BSP_IrqDisable(data->fsp_config.txi_irq);
		R_BSP_IrqDisable(data->fsp_config.rxi_irq);
		p_spi_reg->SPCR_b.SPE = 0;
		R_BSP_IrqEnable(data->fsp_config.rxi_irq);
		R_BSP_IrqEnable(data->fsp_config.txi_irq);
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
		/* The DMA must not reach the caller's buffers once the call has returned */
		rx_spi_b_dma_abort(data);
#endif
		spi_context_clear_completion(&data->context);
		spi_context_cs_control(&data->context, false);
	}

#else
	p_spi_reg->SPCR_b.CMMD = SPI_CMD_FULL_DUPLEX; /* tx - rx*/
	if (!spi_context_rx_on(&data->context)) {
		p_spi_reg->SPCR_b.CMMD = SPI_CMD_TX_ONLY; /* tx only */
	}

	/* Clear FIFOs */
	p_spi_reg->SPFCLR = 1;

	p_spi_reg->SPCR_b.SPE = 1;
	p_spi_reg->SPCMD0 = (p_spi_reg->SPCMD0 & ~R_SPI_B0_SPCMD0_SPB_Msk) |
			    ((uint32_t)(SPI_WORD_SIZE_GET(data->context.config->operation) - 1)
			     << R_SPI_B0_SPCMD0_SPB_Pos);
	do {
		rx_spi_b_transceive_data(data);
	} while (rx_spi_b_transfer_ongoing(data));

	/* Wait for transmision complete */
	while (p_spi_reg->SPSR_b.IDLNF) {
	}

	/* Disable the SPI Transfer. */
	p_spi_reg->SPCR_b.SPE = 0;

	spi_context_cs_control(&data->context, false);
#endif
#ifdef CONFIG_SPI_PERIPHERAL
	if (spi_context_is_peripheral(&data->context) && !ret) {
		ret = data->context.recv_frames;
	}
#endif /* CONFIG_SPI_PERIPHERAL */

end_transceive:
	spi_context_release(&data->context, ret);
	return ret;
}

static int rx_spi_b_transceive(const struct device *dev, const struct spi_config *config,
			       const struct spi_buf_set *tx_bufs, const struct spi_buf_set *rx_bufs)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	return rx_spi_b_transceive_common(dev, config, tx_bufs, rx_bufs, false, NULL, NULL);
}

#ifdef CONFIG_SPI_ASYNC
static int rx_spi_b_transceive_async(const struct device *dev, const struct spi_config *config,
				     const struct spi_buf_set *tx_bufs,
				     const struct spi_buf_set *rx_bufs, spi_callback_t cb,
				     void *userdata)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	return rx_spi_b_transceive_common(dev, config, tx_bufs, rx_bufs, true, cb, userdata);
}
#endif

static int rx_spi_b_release(const struct device *dev, const struct spi_config *config)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	struct rx_spi_b_data *data = dev->data;

	spi_context_unlock_unconditionally(&data->context);

	return 0;
}

static int rx_spi_b_init(const struct device *dev)
{
	DEVICE_DT_INST_ASSUME_ANY(dev);

	const struct rx_spi_b_config *config = dev->config;
	struct rx_spi_b_data *data = dev->data;
	int ret;

	if (!device_is_ready(config->clock_dev)) {
		return -ENODEV;
	}

	data->fsp_config_extend.clock_source = rx_spi_b_clock_name(config->clock_dev);

	/* Configure dt provided device signals when available */
	ret = pinctrl_apply_state(config->pcfg, PINCTRL_STATE_DEFAULT);
	if (ret < 0) {
		return ret;
	}

	ret = spi_context_cs_configure_all(&data->context);
	if (ret < 0) {
		return ret;
	}

	spi_context_unlock_unconditionally(&data->context);
#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
	config->irq_config_func(dev);
#endif

	return 0;
}

static DEVICE_API(spi, rx_spi_b_driver_api) = {
	.transceive = rx_spi_b_transceive,
#ifdef CONFIG_SPI_ASYNC
	.transceive_async = rx_spi_b_transceive_async,
#endif
	.release = rx_spi_b_release,
};

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT
#define RX_SPI_B_IRQ_CONFIG_INIT(index)                                                            \
                                                                                                   \
	static void rx_spi_b_spti_isr_##index(const struct device *dev)                            \
	{                                                                                          \
		ARG_UNUSED(dev);                                                                   \
		ISR_CALL(DT_INST_IRQ_BY_NAME(index, spti, irq), spi_b_txi_isr);                    \
	}                                                                                          \
                                                                                                   \
	static void rx_spi_b_spri_isr_##index(const struct device *dev)                            \
	{                                                                                          \
		ARG_UNUSED(dev);                                                                   \
		ISR_CALL(DT_INST_IRQ_BY_NAME(index, spri, irq), spi_b_rxi_isr);                    \
	}                                                                                          \
                                                                                                   \
	static void rx_spi_b_spci_isr_##index(const struct device *dev)                            \
	{                                                                                          \
		ARG_UNUSED(dev);                                                                   \
		ISR_CALL(DT_INST_IRQ_BY_NAME(index, spci, irq), spi_b_tei_isr);                    \
	}                                                                                          \
                                                                                                   \
	static void rx_spi_b_spei_isr_##index(void)                                                \
	{                                                                                          \
		spi_b_eri_isr();                                                                   \
	}                                                                                          \
                                                                                                   \
	static void rx_spi_b_irq_config_func##index(const struct device *dev)                      \
	{                                                                                          \
		const struct rx_spi_b_config *cfg = dev->config;                                   \
		struct rx_spi_b_data *data = dev->data;                                            \
                                                                                                   \
		int num_irq = DT_INST_IRQ_BY_NAME(index, spri, irq);                               \
		if (128 <= num_irq && num_irq < 144) {                                             \
			R_ICU->SLIXR[num_irq - 128].SLIXR =                                        \
				ICU_EVENT_RSPI_SPRI(DT_INST_PROP(index, channel));                 \
		} else if (144 <= num_irq && num_irq <= 255) {                                     \
			R_ICU->SLIR[num_irq - 144].SLIR =                                          \
				ICU_EVENT_RSPI_SPRI(DT_INST_PROP(index, channel));                 \
		} else {                                                                           \
			LOG_ERR("Invalid IRQ number for SPRI: %d", num_irq);                       \
		}                                                                                  \
                                                                                                   \
		num_irq = DT_INST_IRQ_BY_NAME(index, spti, irq);                                   \
		if (128 <= num_irq && num_irq < 144) {                                             \
			R_ICU->SLIXR[num_irq - 128].SLIXR =                                        \
				ICU_EVENT_RSPI_SPTI(DT_INST_PROP(index, channel));                 \
		} else if (144 <= num_irq && num_irq <= 255) {                                     \
			R_ICU->SLIR[num_irq - 144].SLIR =                                          \
				ICU_EVENT_RSPI_SPTI(DT_INST_PROP(index, channel));                 \
		} else {                                                                           \
			LOG_ERR("Invalid IRQ number for SPTI: %d", num_irq);                       \
		}                                                                                  \
                                                                                                   \
		num_irq = DT_INST_IRQ_BY_NAME(index, spci, irq);                                   \
		if (128 <= num_irq && num_irq < 144) {                                             \
			R_ICU->SLIXR[num_irq - 128].SLIXR =                                        \
				ICU_EVENT_RSPI_SPCI(DT_INST_PROP(index, channel));                 \
		} else if (144 <= num_irq) {                                                       \
			R_ICU->SLIR[num_irq - 144].SLIR =                                          \
				ICU_EVENT_RSPI_SPCI(DT_INST_PROP(index, channel));                 \
		} else {                                                                           \
			LOG_ERR("Invalid IRQ number for SPCI: %d", num_irq);                       \
		}                                                                                  \
                                                                                                   \
		IRQ_CONNECT(DT_INST_IRQ_BY_NAME(index, spri, irq),                                 \
			    DT_INST_IRQ_BY_NAME(index, spri, priority), rx_spi_b_spri_isr,         \
			    DEVICE_DT_INST_GET(index), 0);                                         \
		IRQ_CONNECT(DT_INST_IRQ_BY_NAME(index, spti, irq),                                 \
			    DT_INST_IRQ_BY_NAME(index, spti, priority), rx_spi_b_spti_isr,         \
			    DEVICE_DT_INST_GET(index), 0);                                         \
		IRQ_CONNECT(DT_INST_IRQ_BY_NAME(index, spci, irq),                                 \
			    DT_INST_IRQ_BY_NAME(index, spci, priority), rx_spi_b_spci_isr,         \
			    DEVICE_DT_INST_GET(index), 0);                                         \
                                                                                                   \
		irq_enable(DT_INST_IRQ_BY_NAME(index, spri, irq));                                 \
		irq_enable(DT_INST_IRQ_BY_NAME(index, spti, irq));                                 \
		irq_enable(DT_INST_IRQ_BY_NAME(index, spci, irq));                                 \
                                                                                                   \
		int err = rx_icum_grp_irq_callback_set(cfg->spei_ctrl, cfg->spei_num,              \
						       rx_spi_b_spei_isr_##index,                  \
						       (void *)&data->spi);                        \
		if (err != 0) {                                                                    \
			LOG_ERR("Failed to set callback for group interrupt SPEI: %d", err);       \
		}                                                                                  \
		err = rx_icum_grp_irq_enable(cfg->spei_ctrl, cfg->spei_num);                       \
		if (err != 0) {                                                                    \
			LOG_ERR("Failed to allow interrupt request for SPEI: %d", err);            \
		}                                                                                  \
	}
#else
#define RX_SPI_B_IRQ_CONFIG_INIT(index)
#endif

/*
 * The FSP handlers find their instance by R_FSP_CurrentIrqGet(). BSP_ICU_IRQ_HANDLER of the
 * hal_renesas revision of Zephyr v4.5.0 also re-enables interrupts, which a Zephyr ISR must not.
 */
#define ISR_CALL(num, isr)                                                                         \
	do {                                                                                       \
		uint32_t previous = g_current_isr_number;                                          \
                                                                                                   \
		g_current_isr_number = (num);                                                      \
		isr();                                                                             \
		g_current_isr_number = previous;                                                   \
	} while (false)

#if defined(CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT)
#define RX_SPI_B_IRQ_CONFIG_FUNC(index)                                                            \
	.irq_config_func = rx_spi_b_irq_config_func##index, .spti_isr = rx_spi_b_spti_isr_##index, \
	.spri_isr = rx_spi_b_spri_isr_##index, .spci_isr = rx_spi_b_spci_isr_##index,              \
	.spei_ctrl = DEVICE_DT_GET(DT_IRQ_INTC_BY_NAME(DT_DRV_INST(index), spei)),                 \
	.spei_num = DT_IRQ_BY_NAME(DT_DRV_INST(index), spei, irq),
#else
#define RX_SPI_B_IRQ_CONFIG_FUNC(index)
#endif

#if defined(CONFIG_SPI_RENESAS_RX_SPI_B_INTERRUPT)
#define RX_SPI_B_FSP_CONFIG_IRQ(index)                                                             \
	.rxi_irq = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spri, irq),                        \
	.txi_irq = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spti, irq),                        \
	.tei_irq = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spci, irq),                        \
	.eri_irq = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spei, irq) << 8 |                  \
		   SPI_B_GROUP_IRQ(DT_DRV_INST(index), spei),                                      \
	.rxi_ipl = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spri, priority),                   \
	.txi_ipl = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spti, priority),                   \
	.tei_ipl = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spci, priority),                   \
	.eri_ipl = SPI_B_RENESAS_RX_IRQ_GET(DT_DRV_INST(index), spei, priority),                   \
	.p_context = (void *)DEVICE_DT_GET(DT_DRV_INST(index)), .p_callback = rx_spi_b_callback,
#else
#define RX_SPI_B_FSP_CONFIG_IRQ(index)
#endif

#ifdef CONFIG_SPI_RENESAS_RX_SPI_B_DMA
#define RX_SPI_B_DMA_DEFINE(index, dir, irq_name, is_rx)                                           \
	static transfer_info_t rx_spi_b_##dir##_info_##index;                                      \
	static const transfer_cfg_t rx_spi_b_##dir##_cfg_##index = {                               \
		.p_info = &rx_spi_b_##dir##_info_##index,                                          \
	};                                                                                         \
	static struct rx_spi_b_dma rx_spi_b_##dir##_dma_##index = {                                \
		.dev = DEVICE_DT_GET(DT_INST_DMAS_CTLR_BY_NAME(index, dir)),                       \
		.spi = DEVICE_DT_INST_GET(index),                                                  \
		.channel = DT_INST_DMAS_CELL_BY_NAME(index, dir, channel),                         \
		.slot = DT_INST_IRQ_BY_NAME(index, irq_name, irq),                                 \
		.rx = is_rx,                                                                       \
	};                                                                                         \
	static const transfer_instance_t rx_spi_b_##dir##_transfer_##index = {                     \
		.p_ctrl = &rx_spi_b_##dir##_dma_##index,                                           \
		.p_cfg = &rx_spi_b_##dir##_cfg_##index,                                            \
		.p_api = &rx_spi_b_dma_api,                                                        \
	};

#define RX_SPI_B_DMA_INIT(index)                                                                   \
	BUILD_ASSERT(DT_INST_DMAS_HAS_NAME(index, rx) == DT_INST_DMAS_HAS_NAME(index, tx),       \
		     "SPI_B needs both rx and tx DMA channels, or neither");                       \
	IF_ENABLED(DT_INST_DMAS_HAS_NAME(index, tx),                                               \
		   (RX_SPI_B_DMA_DEFINE(index, tx, spti, false)                                    \
		    RX_SPI_B_DMA_DEFINE(index, rx, spri, true)))

#define RX_SPI_B_DMA_CONFIG(index)                                                                 \
	IF_ENABLED(DT_INST_DMAS_HAS_NAME(index, tx),                                               \
		   (.dma_tx = &rx_spi_b_tx_transfer_##index,                                       \
		    .dma_rx = &rx_spi_b_rx_transfer_##index,))
#else
#define RX_SPI_B_DMA_INIT(index)
#define RX_SPI_B_DMA_CONFIG(index)
#endif

#define RX_SPI_B_INIT(index)                                                                       \
                                                                                                   \
	PINCTRL_DT_INST_DEFINE(index);                                                             \
	RX_SPI_B_IRQ_CONFIG_INIT(index)                                                            \
	RX_SPI_B_DMA_INIT(index)                                                                   \
                                                                                                   \
	static const struct rx_spi_b_config rx_spi_b_config_##index = {                            \
		.pcfg = PINCTRL_DT_INST_DEV_CONFIG_GET(index),                                     \
		.clock_dev = DEVICE_DT_GET(DT_INST_CLOCKS_CTLR(index)),                            \
		.clock_subsys =                                                                    \
			{                                                                          \
				.mstp = (uint32_t)DT_INST_CLOCKS_CELL_BY_NAME(index, spiclk,       \
									      mstp),               \
				.stop_bit = DT_INST_CLOCKS_CELL_BY_NAME(index, spiclk, stop_bit),  \
			},                                                                         \
		RX_SPI_B_IRQ_CONFIG_FUNC(index) RX_SPI_B_DMA_CONFIG(index)};                       \
                                                                                                   \
	static struct rx_spi_b_data rx_spi_b_data_##index = {                                      \
		SPI_CONTEXT_CS_GPIOS_INITIALIZE(DT_DRV_INST(index), context)                       \
			SPI_CONTEXT_INIT_LOCK(rx_spi_b_data_##index, context),                     \
		SPI_CONTEXT_INIT_SYNC(rx_spi_b_data_##index, context),                             \
		.fsp_config = {.channel = DT_INST_PROP(index, channel),                            \
			       RX_SPI_B_FSP_CONFIG_IRQ(index)},                                    \
	};                                                                                         \
                                                                                                   \
	static int rx_spi_b_init##index(const struct device *dev)                                  \
	{                                                                                          \
		int err = rx_spi_b_init(dev);                                                      \
		if (err != 0) {                                                                    \
			return err;                                                                \
		}                                                                                  \
                                                                                                   \
		return 0;                                                                          \
	}                                                                                          \
                                                                                                   \
	SPI_DEVICE_DT_INST_DEFINE(index, rx_spi_b_init##index, NULL, &rx_spi_b_data_##index,       \
				  &rx_spi_b_config_##index, POST_KERNEL, CONFIG_SPI_INIT_PRIORITY, \
				  &rx_spi_b_driver_api);

DT_INST_FOREACH_STATUS_OKAY(RX_SPI_B_INIT)
