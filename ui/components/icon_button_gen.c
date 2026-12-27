/**
 * @file icon_button_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "icon_button_gen.h"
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

lv_obj_t * icon_button_create(lv_obj_t * parent, const void * icon)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_button;
    static lv_style_t style_button_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_button_trans_props[] = {LV_STYLE_BG_OPA, LV_STYLE_TRANSFORM_WIDTH, LV_STYLE_TRANSFORM_HEIGHT, 0};
        static lv_style_transition_dsc_t style_button_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_button);
        lv_style_init(&style_button_pressed);

        lv_style_set_bg_color(&style_button, COLOR_ACCENT);
        lv_style_set_bg_opa(&style_button, (255 * 15 / 100));
        lv_style_set_radius(&style_button, 100);
        lv_style_set_shadow_width(&style_button, 0);
        lv_style_transition_dsc_init(&style_button_trans_dsc, style_button_trans_props, lv_anim_path_ease_out, 400, 0, NULL);
        lv_style_set_transition(&style_button, &style_button_trans_dsc);
        lv_style_set_bg_opa(&style_button_pressed, (255 * 50 / 100));

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * lv_button_0 = lv_button_create(parent);
        lv_obj_set_name_static(lv_button_0, "icon_button_#");
        lv_obj_set_width(lv_button_0, BUTTON_SIZE);
        lv_obj_set_height(lv_button_0, BUTTON_SIZE);

        lv_obj_add_style(lv_button_0, &style_button, 0);
        lv_obj_add_style(lv_button_0, &style_button_pressed, LV_STATE_PRESSED);
        lv_obj_add_style(lv_button_0, &style_grow, LV_STATE_PRESSED);
        lv_obj_t * lv_image_0 = lv_image_create(lv_button_0);
        lv_image_set_src(lv_image_0, icon);
        lv_obj_set_align(lv_image_0, LV_ALIGN_CENTER);
        lv_obj_add_style(lv_image_0, &style_icon, 0);

        the_root = lv_button_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

