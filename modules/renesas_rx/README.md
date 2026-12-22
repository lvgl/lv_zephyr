# Renesas RX drivers

Drivers for the EK-RX74N and the EK-RX74M that Zephyr v4.5.0 (the revision this repo pins) doesn't have, as a Zephyr
module. The app's `CMakeLists.txt` adds it with `ZEPHYR_EXTRA_MODULES`, for every board. A driver is
built only when the devicetree enables its hardware, so other boards get nothing from it.
A board's overlay adds the nodes with `#include <lvgl/r5k574ncx.dtsi>` (RX74N) or
`#include <lvgl/r5k574mcx.dtsi>` (RX74M).

| Driver | Kconfig | Devicetree | Upstream |
|---|---|---|---|
| DMA controller (DMACAa) | `DMA_RENESAS_RX` | `&dmac` | ours, not submitted yet |
| SPI_B (RSPIA), with DMA | `SPI_RENESAS_RX_SPI_B` | `&spi0` to `&spi2` | Renesas's zephyr#126774, with our changes on top |
| FSP `r_spi_b` module (`hal/r_spi_b`) | with SPI_B | | hal_renesas aff227d |
| ICUm group interrupts (SPI error interrupt) | `RENESAS_RX_ICUM_GRP_IRQ` | `&group_irq_*` | in Zephyr after v4.5.0 |
| GPIO with pin interrupts | `GPIO_RX_IOPORT_IRQ` | `&ioport0` to `&ioportg` | ours, not submitted yet |
| ICUm IRQn pin interrupts | `RENESAS_RX_ICUM` | `&icu`; the pins' `&port_irq0` to `&port_irq31` go through it | ours, not submitted yet |

Where the copies differ from Zephyr's code, to run out of tree on v4.5.0:

- **GPIO:** the ports have their own compatible, `renesas,rx-gpio-ioport-rx74x`: Zephyr refuses two
  bindings with the same compatible, and Zephyr's own `renesas,rx-gpio-ioport` binding lacks the pin
  interrupt properties. `r5k574ncx.dtsi` sets it on every port, so Zephyr's driver
  (`GPIO_RX_IOPORT`) drops out of the build.
- **SPI_B:** `ISR_CALL` sets `g_current_isr_number` itself instead of using the hal's
  `BSP_ICU_IRQ_HANDLER`, which at v4.5.0's hal_renesas revision re-enables interrupts inside the ISR.
  `DEVICE_DT_INST_ASSUME_ANY()` and `spi_context_clear_completion()`, which v4.5.0 lacks, are defined
  in the driver. `spi2` (RSPIA2) isn't in #126774.
- **Group interrupts:** the driver defines `g_bsp_group_irq_callback_list`, which v4.5.0's hal reads
  but doesn't define.
- **FSP `r_spi_b`:** the four files from hal_renesas aff227d are built here, so hal_renesas stays at
  v4.5.0's revision for every board.

When Zephyr is upgraded, remove each driver that Zephyr then has. A binding defined twice stops the
build (`both ... and ... have 'compatible: ...'`), and so does a function defined twice at link time.
