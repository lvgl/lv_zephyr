/**
 * @file header_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "header_gen.h"
#include "../ui.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * header_create(lv_obj_t * parent, const char * title, const char * note)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * box_0 = box_create(parent);
        lv_obj_set_name_static(box_0, "header_#");
        lv_obj_set_width(box_0, lv_pct(100));
        lv_obj_set_flex_flow(box_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(box_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_ext_draw_size(box_0, 8);
        lv_obj_set_overflow_visible(box_0, true);

        lv_obj_t * box_1 = box_create(box_0);
        lv_obj_set_flex_flow(box_1, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_grow(box_1, 1);
        lv_obj_t * lv_label_0 = lv_label_create(box_1);
        lv_label_set_text(lv_label_0, title);
        lv_obj_add_style(lv_label_0, &style_title, 0);

        lv_obj_t * lv_label_1 = lv_label_create(box_1);
        lv_label_set_text(lv_label_1, note);
        lv_obj_add_style(lv_label_1, &style_note, 0);

        the_root = box_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

