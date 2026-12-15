/*
 * Copyright (c) 2026 LVGL
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/display.h>
#include <lvgl.h>
#include <lvgl_mem.h>
#include <lvgl_zephyr.h>
#include <stdio.h>

#if HAS_UI
/* Header exported by the LVGL Pro Editor into the ui/ folder */
#include "ui.h"
#else
#include <lv_demos.h>
#endif

#define LOG_LEVEL CONFIG_LOG_DEFAULT_LEVEL
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(app);

int main(void)
{
	const struct device *display_dev;
	int ret;

	display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	if (!device_is_ready(display_dev)) {
		LOG_ERR("Display device not ready, aborting");
		return 0;
	}

	/* LVGL is initialized by the Zephyr LVGL module before main() runs.
	 * The lock protects LVGL state from concurrent access, e.g. by the
	 * shell or a rendering workqueue.
	 */
	lvgl_lock();
#if HAS_UI
	/* Initialize the UI exported from the LVGL Pro Editor.
	 * "A:" is the path of the file-based assets (images, fonts), if any.
	 */
	ui_init("A:");

	/* Load one of your screens, e.g.:
	 *     lv_screen_load(screen_1_create());
	 */
#elif defined(CONFIG_LV_USE_DEMO_BENCHMARK)
	/* configs/benchmark.conf */
	lv_demo_benchmark();
#else
	/* No UI exported yet: run the widgets demo.
	 * Export your UI from the LVGL Pro Editor into ui/ to see it here.
	 */
	lv_demo_widgets();
#endif
#ifndef CONFIG_LV_Z_RUN_LVGL_ON_WORKQUEUE
	lv_timer_handler();
#endif
	lvgl_unlock();

	ret = display_blanking_off(display_dev);
	if (ret < 0 && ret != -ENOSYS) {
		LOG_ERR("Failed to turn blanking off (error %d)", ret);
		return 0;
	}

#ifdef CONFIG_LV_Z_MEM_POOL_SYS_HEAP
	lvgl_print_heap_info(false);
#else
	printf("lvgl in malloc mode\n");
#endif

	while (1) {
#ifdef CONFIG_LV_Z_RUN_LVGL_ON_WORKQUEUE
		/* LVGL is driven by a dedicated workqueue */
		k_msleep(10);
#else
		uint32_t sleep_ms;

		lvgl_lock();
		sleep_ms = lv_timer_handler();
		lvgl_unlock();

		k_msleep(MIN(sleep_ms, 10));
#endif
	}

	return 0;
}
