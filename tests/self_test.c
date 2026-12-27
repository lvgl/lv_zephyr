/*
 * Copyright (c) 2026 LVGL
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Quick CI check, compiled when CONFIG_APP_SELF_TEST=y (tests/self_test.conf).
 * The thread starts by itself at boot, so main.c needs no changes.
 *
 * It waits for the example UI (ui/screens/home.xml), then checks that its
 * main parts are fully visible, that the slider updates its label, and that the
 * settings screen opens. With LV_Z_EXPECT_DARK=1 in the environment it also checks that LVGL's
 * default theme is dark, which tests/dark-theme.cmake turns on. Exits with 0 on pass and 1 on fail.
 */

#include <zephyr/kernel.h>
#include <lvgl.h>
#include <lvgl_zephyr.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Gives the UI time to be created and laid out, and to finish its animation */
#define START_DELAY_MS 1300

/* Longer than the animation between the screens */
#define SCREEN_CHANGE_MS 600

/* False if the object is missing, or if a parent or the display clips it */
static bool is_fully_visible(lv_obj_t *scr, const char *name)
{
	lv_obj_t *obj = lv_obj_find_by_name(scr, name);
	lv_area_t full;
	lv_area_t visible;

	if (obj == NULL) {
		return false;
	}

	lv_obj_get_coords(obj, &full);
	visible = full;
	return lv_obj_area_is_visible(obj, &visible) &&
	       lv_area_get_width(&visible) == lv_area_get_width(&full) &&
	       lv_area_get_height(&visible) == lv_area_get_height(&full);
}

static int check(void)
{
	lv_obj_t *scr = lv_screen_active();
	lv_obj_t *slider = lv_obj_find_by_name(scr, "light_slider");
	lv_obj_t *label = lv_obj_find_by_name(scr, "light_label");

	if (slider == NULL || label == NULL) {
		fprintf(stderr, "FAIL: no light_slider or light_label on the active screen\n");
		return 1;
	}

	lv_obj_update_layout(scr);

	/* Fails if ui.c picked a target that is too large for the display */
	static const char *const names[] = {"temperature_arc", "minus", "plus", "light_slider"};

	for (size_t i = 0; i < ARRAY_SIZE(names); i++) {
		if (!is_fully_visible(scr, names[i])) {
			fprintf(stderr, "FAIL: %s is missing or clipped\n", names[i]);
			return 1;
		}
	}

	/* What a drag does: change the value, then notify the binding */
	lv_slider_set_value(slider, 75, LV_ANIM_OFF);
	lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
	if (strcmp(lv_label_get_text(label), "75%") != 0) {
		fprintf(stderr, "FAIL: label is '%s' after setting the slider to 75\n",
			lv_label_get_text(label));
		return 1;
	}

	const char *dark = getenv("LV_Z_EXPECT_DARK");

	if (dark != NULL && strcmp(dark, "1") == 0) {
		/* The UI uses the simple theme. Switch to the default one, and see
		 * the color it gives to a new screen.
		 */
		lv_theme_t *ui_theme = lv_display_get_theme(NULL);

		lv_display_set_theme(NULL, lv_theme_default_get());
		lv_obj_t *new_scr = lv_obj_create(NULL);
		lv_color_t bg = lv_obj_get_style_bg_color(new_scr, LV_PART_MAIN);

		lv_obj_delete(new_scr);
		lv_display_set_theme(NULL, ui_theme);
		if (lv_color_brightness(bg) >= 128) {
			fprintf(stderr, "FAIL: the default theme is not dark\n");
			return 1;
		}
	}

	lv_obj_send_event(lv_obj_find_by_name(scr, "open_settings"), LV_EVENT_CLICKED, NULL);
	return 0;
}

static int check_settings(void)
{
	if (lv_obj_find_by_name(lv_screen_active(), "dark_mode_row") == NULL) {
		fprintf(stderr, "FAIL: the settings screen did not open\n");
		return 1;
	}

	printf("PASS: the example UI works on the %dx%d display\n",
	       lv_display_get_horizontal_resolution(NULL),
	       lv_display_get_vertical_resolution(NULL));
	return 0;
}

static void self_test_thread(void *a, void *b, void *c)
{
	k_msleep(START_DELAY_MS);

	lvgl_lock();
	int res = check();
	lvgl_unlock();

	if (res == 0) {
		k_msleep(SCREEN_CHANGE_MS);
		lvgl_lock();
		res = check_settings();
		lvgl_unlock();
	}

	exit(res);
}

K_THREAD_DEFINE(self_test_tid, 4096, self_test_thread, NULL, NULL, NULL, 5, 0, 0);
