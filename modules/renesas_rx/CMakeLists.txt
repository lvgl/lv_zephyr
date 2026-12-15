# Copyright (c) 2026 LVGL
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_SOC_FAMILY_RENESAS_RX)
  zephyr_library()
  zephyr_library_sources_ifdef(CONFIG_RENESAS_RX_ICUM
    drivers/interrupt_controller/intc_renesas_rx_icum.c)
endif()
