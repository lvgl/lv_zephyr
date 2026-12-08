/*
 * Copyright (c) 2026 LVGL
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Quick CI check, compiled when CONFIG_APP_SELF_TEST=y (tests/self_test.conf).
 * The thread starts by itself at boot, so main.c needs no changes.
 *
 * It waits for the widgets demo, then checks that its tabview is on the
 * active screen and fills the display. With LV_Z_EXPECT_DARK=1 in the
 * environment it also checks that the screen uses the dark theme, which
 * tests/dark-theme.cmake turns on. Exits with 0 on pass and 1 on fail.
 */

#include <zephyr/kernel.h>
#include <lvgl.h>
#include <lvgl_zephyr.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Gives the demo time to be created and laid out */
#define START_DELAY_MS 500

static lv_obj_t *find_tabview(lv_obj_t *parent)
{
	uint32_t cnt = lv_obj_get_child_count(parent);

	for (uint32_t i = 0; i < cnt; i++) {
		lv_obj_t *child = lv_obj_get_child(parent, i);

		if (lv_obj_check_type(child, &lv_tabview_class)) {
			return child;
		}
	}

	return NULL;
}

static int check(void)
{
	lv_obj_t *scr = lv_screen_active();
	lv_obj_t *tv = find_tabview(scr);

	if (tv == NULL) {
		fprintf(stderr, "FAIL: no tabview on the active screen\n");
		return 1;
	}

	lv_obj_update_layout(scr);
	int32_t w = lv_obj_get_width(tv);
	int32_t h = lv_obj_get_height(tv);
	int32_t hor_res = lv_display_get_horizontal_resolution(NULL);
	int32_t ver_res = lv_display_get_vertical_resolution(NULL);

	if (w != hor_res || h != ver_res) {
		fprintf(stderr, "FAIL: tabview is %dx%d, display is %dx%d\n",
			w, h, hor_res, ver_res);
		return 1;
	}

	const char *dark = getenv("LV_Z_EXPECT_DARK");

	if (dark != NULL && strcmp(dark, "1") == 0) {
		lv_color_t bg = lv_obj_get_style_bg_color(scr, LV_PART_MAIN);

		if (lv_color_brightness(bg) >= 128) {
			fprintf(stderr, "FAIL: screen background is not dark\n");
			return 1;
		}
	}

	printf("PASS: tabview fills the %dx%d display\n", hor_res, ver_res);
	return 0;
}

static void self_test_thread(void *a, void *b, void *c)
{
	k_msleep(START_DELAY_MS);

	lvgl_lock();
	int res = check();
	lvgl_unlock();

	exit(res);
}

K_THREAD_DEFINE(self_test_tid, 4096, self_test_thread, NULL, NULL, NULL, 5, 0, 0);
