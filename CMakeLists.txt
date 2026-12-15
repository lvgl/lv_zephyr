# Copyright (c) 2026 LVGL
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

# Per-board defaults: boards/<board>.cmake sets variables (e.g. SHIELD) not already provided.
# Normalize the raw BOARD spec by stripping @<revision> and replacing / with _ to match the
# naming convention used for boards/<board>.conf and boards/<board>.overlay.
string(REGEX REPLACE "@[^/]*" "" _board_norm "${BOARD}")
string(REPLACE "/" "_" _board_norm "${_board_norm}")
include("${CMAKE_CURRENT_SOURCE_DIR}/boards/${_board_norm}.cmake" OPTIONAL)
unset(_board_norm)

# Board overlay loading order:
#   1. boards/pre-shield-overlays/<board>.overlay — via BOARD_EXTENSION_DIRS, applied before shield overlays
#   2. shield overlay                              — applied by west (--shield flag)
#   3. boards/<board>.overlay                      — auto-discovered by Zephyr, applied after shield overlays
list(APPEND BOARD_EXTENSION_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/boards/pre-shield-overlays)

# Shields of this repo, in boards/shields/ (e.g. the SparkFun COM-28379 display for the EK-RX74N).
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# LVGL options, written by the LVGL Editor. Zephyr merges it after prj.conf and
# boards/<board>.conf, and before any -DEXTRA_CONF_FILE given on the command line.
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/ui.conf)

# Drivers that Zephyr v4.5.0 lacks (Renesas RX: DMAC, SPI_B, GPIO pin interrupts), as a module of
# this repo. Each one stays out of the build unless the devicetree enables its hardware.
list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/modules/renesas_rx)
# Zephyr's XPT2046 touch driver, reading the position while pressed (modules/xpt2046/README.md).
list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/modules/xpt2046)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(lvgl_application)

set(LVGL_DIR ${ZEPHYR_LVGL_MODULE_DIR})

FILE(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})

target_sources_ifdef(CONFIG_APP_SELF_TEST app PRIVATE tests/self_test.c)

# The UI exported from the LVGL Editor ships a CMakeLists.txt that builds a
# `lib-ui` library. Use it when present; otherwise main.c runs the demo.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/ui/CMakeLists.txt)
  message(STATUS "Found exported UI project in: ${CMAKE_CURRENT_SOURCE_DIR}/ui")
  # The exported code includes LVGL as "lvgl.h" only with this define.
  zephyr_compile_definitions(LV_LVGL_H_INCLUDE_SIMPLE)
  add_subdirectory(ui)
  # zephyr_interface gives lib-ui LVGL's include paths and Zephyr's flags.
  target_link_libraries(lib-ui PUBLIC zephyr_interface)
  target_link_libraries(app PRIVATE lib-ui)
  target_compile_definitions(app PRIVATE HAS_UI=1)
else()
  # Only the demo needs these; with an exported UI they would just take flash.
  target_sources(app PRIVATE ${LVGL_DIR}/demos/lv_demos.c)
  target_sources_ifdef(CONFIG_LV_USE_DEMO_WIDGETS app PRIVATE
      ${LVGL_DIR}/demos/widgets/assets/img_clothes.c
      ${LVGL_DIR}/demos/widgets/assets/img_demo_widgets_avatar.c
      ${LVGL_DIR}/demos/widgets/assets/img_demo_widgets_needle.c
      ${LVGL_DIR}/demos/widgets/assets/img_lvgl_logo.c
      ${LVGL_DIR}/demos/widgets/lv_demo_widgets.c
      ${LVGL_DIR}/demos/widgets/lv_demo_widgets_analytics.c
      ${LVGL_DIR}/demos/widgets/lv_demo_widgets_components.c
      ${LVGL_DIR}/demos/widgets/lv_demo_widgets_profile.c
      ${LVGL_DIR}/demos/widgets/lv_demo_widgets_shop.c
  )
  if(CONFIG_LV_USE_DEMO_BENCHMARK)
    file(GLOB benchmark_sources ${LVGL_DIR}/demos/benchmark/*.c ${LVGL_DIR}/demos/benchmark/assets/*.c)
    target_sources(app PRIVATE ${benchmark_sources})
  endif()
endif()

# lv_fs_posix.c uses DT_DIR (a GNU/BSD extension). Zephyr sets
# -D_POSIX_C_SOURCE=200809L which hides it; _GNU_SOURCE restores it.
zephyr_compile_definitions_ifdef(CONFIG_LV_USE_FS_POSIX _GNU_SOURCE)

target_include_directories(app PRIVATE
    ${LVGL_DIR}/demos/
)
