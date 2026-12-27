/**
 * @file ui.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "ui.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static uint32_t find_target(void);

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void ui_init(const char * asset_path)
{
    LV_LOG("Initializing custom C code using LVGL v%d.%d.%d", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);

    /* Skip it if the target was already set, at compile time or with ui_set_target() */
    if(ui_get_target() == UI_TARGET_ALL) ui_set_target(find_target());

    ui_init_gen(asset_path);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/**
 * Find the target in project.xml that fits the display best.
 */
static uint32_t find_target(void)
{
    int32_t w = lv_display_get_horizontal_resolution(NULL);
    int32_t h = lv_display_get_vertical_resolution(NULL);

    if(w <= 320 || h <= 240) return UI_TARGET_SMALL;
    if(w == h) return UI_TARGET_SQUARE;
    if(h > w) return UI_TARGET_LARGE_PORTRAIT;
    if(h >= 600) return UI_TARGET_LARGE_LANDSCAPE;
    if(h >= 480) return UI_TARGET_MEDIUM;
    return UI_TARGET_SMALL;     /* Wide but low, such as 480x272 */
}
