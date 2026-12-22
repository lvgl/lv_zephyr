# Copyright (c) 2026 LVGL
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_INPUT_XPT2046_POLLING)
  zephyr_library()
  zephyr_library_sources(drivers/input/input_xpt2046.c)
endif()
