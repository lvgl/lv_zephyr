/*
 * Copyright (c) 2025 Renesas Electronics Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_rx_icum

#include <errno.h>
#include <zephyr/devicetree.h>
#include <zephyr/spinlock.h>
#include <zephyr/sys/sys_io.h>
#include <zephyr/sys/util.h>
#include <zephyr/drivers/interrupt_controller/intc_rx_icu.h>

#define IR_BASE_ADDRESS    DT_INST_REG_ADDR_BY_NAME(0, IR)
#define IRQCR_BASE_ADDRESS DT_INST_REG_ADDR_BY_NAME(0, IRQCR)
#define SLIXR_BASE_ADDRESS DT_INST_REG_ADDR_BY_NAME(0, SLIXR)

#define IRQ_PIN_NUM 32U

/* IRQ0 to IRQ15 have fixed vectors 64 to 79 */
#define IRQ_PIN_FIXED_NUM    16U
#define IRQ_PIN_FIXED_VECTOR 64U

/* IRQ16 to IRQ31 reach vectors 128 to 143 when SLIXR0 to SLIXR15 hold 3FFh */
#define IRQ_PIN_SLI_VECTOR 128U
#define SLIXR_IRQ_PIN      0x3FFU

#define IRQCR_IRQMD_MSK   GENMASK(1, 0)
#define IRQCR_FCLKSEL_MSK GENMASK(6, 4)
#define IRQCR_FLTEN       BIT(7)

/* IRQCR.IRQMD codes, which are ordered differently from enum icu_irq_mode */
static const uint8_t irqmd_codes[] = {
	[ICU_LOW_LEVEL] = 3U,
	[ICU_FALLING] = 0U,
	[ICU_RISING] = 1U,
	[ICU_BOTH_EDGE] = 2U,
};

static struct k_spinlock lock;

static unsigned int irq_pin_vector(unsigned int pin_irqn)
{
	if (pin_irqn < IRQ_PIN_FIXED_NUM) {
		return IRQ_PIN_FIXED_VECTOR + pin_irqn;
	}

	return IRQ_PIN_SLI_VECTOR + (pin_irqn - IRQ_PIN_FIXED_NUM);
}

void rx_icu_clear_ir_flag(unsigned int irqn)
{
	sys_write8(0U, IR_BASE_ADDRESS + irqn);
}

int rx_icu_get_ir_flag(unsigned int irqn)
{
	return sys_read8(IR_BASE_ADDRESS + irqn);
}

int rx_icu_set_irq_control(unsigned int pin_irqn, enum icu_irq_mode mode)
{
	mem_addr_t irqcr = IRQCR_BASE_ADDRESS + pin_irqn;
	k_spinlock_key_t key;
	uint8_t val;

	if ((pin_irqn >= IRQ_PIN_NUM) || (mode >= ICU_MODE_NONE)) {
		return -EINVAL;
	}

	key = k_spin_lock(&lock);

	if (pin_irqn >= IRQ_PIN_FIXED_NUM) {
		mem_addr_t slixr = SLIXR_BASE_ADDRESS +
				   ((pin_irqn - IRQ_PIN_FIXED_NUM) * sizeof(uint16_t));

		sys_write16(SLIXR_IRQ_PIN, slixr);
	}

	val = sys_read8(irqcr);
	val = (val & ~IRQCR_IRQMD_MSK) | irqmd_codes[mode];
	sys_write8(val, irqcr);

	/* An edge seen under the previous detection mode must not fire once enabled */
	if (mode != ICU_LOW_LEVEL) {
		rx_icu_clear_ir_flag(irq_pin_vector(pin_irqn));
	}

	k_spin_unlock(&lock, key);

	return 0;
}

void rx_icu_set_irq_dig_filt(unsigned int pin_irqn, rx_irq_dig_filt_t dig_filt)
{
	mem_addr_t irqcr = IRQCR_BASE_ADDRESS + pin_irqn;
	k_spinlock_key_t key;
	uint8_t val;

	if (pin_irqn >= IRQ_PIN_NUM) {
		return;
	}

	key = k_spin_lock(&lock);

	/* The sampling clock may only change while the filter is disabled */
	val = sys_read8(irqcr) & ~IRQCR_FLTEN;
	sys_write8(val, irqcr);

	/* IRQ_CFG_PCLK_DIV1/8/32/64 are the FCLKSEL codes for PCLKB/1, /8, /32, /64 */
	val = (val & ~IRQCR_FCLKSEL_MSK) | FIELD_PREP(IRQCR_FCLKSEL_MSK, dig_filt.filt_clk_div);
	sys_write8(val, irqcr);

	if (dig_filt.filt_enable == ENABLE_DIG_FILT) {
		sys_write8(val | IRQCR_FLTEN, irqcr);
	}

	k_spin_unlock(&lock, key);
}
