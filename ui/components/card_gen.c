/**
 * @file card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "card_gen.h"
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

static void card_box_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_card;
    static lv_style_t style_card_dark;

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_card_trans_props[] = {LV_STYLE_BG_COLOR, 0};
        static lv_style_transition_dsc_t style_card_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_card);
        lv_style_init(&style_card_dark);

        lv_style_set_bg_color(&style_card, COLOR_LIGHT_CARD);
        lv_style_set_bg_opa(&style_card, (255 * 100 / 100));
        lv_style_set_radius(&style_card, RADIUS);
        lv_style_set_pad_all(&style_card, GAP);
        lv_style_set_pad_gap(&style_card, GAP);
        lv_style_transition_dsc_init(&style_card_trans_dsc, style_card_trans_props, lv_anim_path_linear, 400, 0, NULL);
        lv_style_set_transition(&style_card, &style_card_trans_dsc);
        lv_style_set_bg_color(&style_card_dark, COLOR_DARK_CARD);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * box_0 = box_create(parent);
        lv_obj_set_name_static(box_0, "card_#");
        lv_subject_add_observer_obj(dark_mode, card_box_0_checked_binding_cb, box_0, NULL);

        lv_obj_add_style(box_0, &style_card, 0);
        lv_obj_add_style(box_0, &style_card_dark, LV_STATE_CHECKED);

        the_root = box_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void card_box_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_checked(obj, lv_subject_get_int(dark_mode) == 1);
}

