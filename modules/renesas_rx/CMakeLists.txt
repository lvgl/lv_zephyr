# Copyright (c) 2026 LVGL
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_SOC_FAMILY_RENESAS_RX)
  zephyr_include_directories(include)

  zephyr_library()
  zephyr_library_sources_ifdef(CONFIG_DMA_RENESAS_RX drivers/dma/dma_renesas_rx.c)
  zephyr_library_sources_ifdef(CONFIG_GPIO_RX_IOPORT_IRQ drivers/gpio/gpio_renesas_rx_ioport_irq.c)
  zephyr_library_sources_ifdef(CONFIG_RENESAS_RX_ICUM
    drivers/interrupt_controller/intc_renesas_rx_icum.c)
  zephyr_library_sources_ifdef(CONFIG_RENESAS_RX_ICUM_GRP_IRQ
    drivers/interrupt_controller/intc_renesas_rx_icum_grp_irq.c)
  zephyr_library_sources_ifdef(CONFIG_SPI_RENESAS_RX_SPI_B
    drivers/spi/spi_renesas_rx_spi_b.c
    hal/r_spi_b/r_spi_b.c)

  # spi_context.h is private to Zephyr's SPI drivers
  zephyr_library_include_directories(hal/r_spi_b ${ZEPHYR_BASE}/drivers/spi)
endif()
