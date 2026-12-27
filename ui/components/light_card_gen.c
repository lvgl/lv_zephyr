/**
 * @file light_card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "light_card_gen.h"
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

static void light_card_light_label_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * light_card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_light;
    static lv_style_t style_knob;

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_knob_trans_props[] = {LV_STYLE_TRANSFORM_WIDTH, LV_STYLE_TRANSFORM_HEIGHT, 0};
        static lv_style_transition_dsc_t style_knob_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_light);
        lv_style_init(&style_knob);

        lv_style_set_bg_color(&style_light, COLOR_HEAT);
        lv_style_set_bg_opa(&style_light, (255 * 100 / 100));
        lv_style_set_radius(&style_light, 100);
        lv_style_set_bg_grad_dir(&style_light, LV_GRAD_DIR_HOR);
        lv_style_set_bg_grad_color(&style_light, COLOR_SUN);
        lv_style_set_bg_image_src(&style_light, image_stripes);
        lv_style_set_bg_image_tiled(&style_light, true);
        lv_style_set_bg_image_recolor(&style_light, lv_color_hex(0xffffff));
        lv_style_set_bg_image_recolor_opa(&style_light, (255 * 100 / 100));
        lv_style_set_bg_image_opa(&style_light, (255 * 25 / 100));
        lv_style_set_bg_color(&style_knob, lv_color_hex(0xffffff));
        lv_style_set_bg_opa(&style_knob, (255 * 100 / 100));
        lv_style_set_radius(&style_knob, 100);
        lv_style_set_border_color(&style_knob, COLOR_SUN);
        lv_style_set_border_width(&style_knob, 2);
        lv_style_set_pad_all(&style_knob, 5);
        lv_style_set_bg_image_src(&style_knob, icon_sun_knob);
        lv_style_set_bg_image_recolor(&style_knob, COLOR_SUN);
        lv_style_set_bg_image_recolor_opa(&style_knob, (255 * 100 / 100));
        lv_style_transition_dsc_init(&style_knob_trans_dsc, style_knob_trans_props, lv_anim_path_ease_out, 200, 0, NULL);
        lv_style_set_transition(&style_knob, &style_knob_trans_dsc);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * card_0 = card_create(parent);
        lv_obj_set_name_static(card_0, "light_card_#");
        lv_obj_set_width(card_0, 200);
        lv_obj_set_style_pad_hor(card_0, GAP + SLIDER_HEIGHT / 2, 0);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(card_0, LV_FLEX_ALIGN_SPACE_EVENLY, 0);

        lv_obj_t * box_0 = box_create(card_0);
        lv_obj_set_width(box_0, lv_pct(100));
        lv_obj_set_flex_flow(box_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(box_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_gap(box_0, 4, 0);
        lv_obj_t * lv_label_0 = lv_label_create(box_0);
        lv_label_set_text(lv_label_0, "Light");
        lv_obj_set_flex_grow(lv_label_0, 1);

        lv_obj_t * light_label = lv_label_create(box_0);
        lv_obj_set_name(light_label, "light_label");
        lv_subject_add_observer_obj(light_level, light_card_light_label_text_binding_cb, light_label, NULL);
        lv_obj_add_style(light_label, &style_note, 0);

        lv_obj_t * light_slider = lv_slider_create(card_0);
        lv_obj_set_name(light_slider, "light_slider");
        lv_obj_set_width(light_slider, lv_pct(100));
        lv_obj_set_height(light_slider, SLIDER_HEIGHT);
        lv_slider_bind_value(light_slider, light_level);
        lv_obj_add_style(light_slider, &style_track, 0);
        lv_obj_add_style(light_slider, &style_light, LV_PART_INDICATOR);
        lv_obj_add_style(light_slider, &style_knob, LV_PART_KNOB);
        lv_obj_add_style(light_slider, &style_grow, LV_PART_KNOB | LV_STATE_PRESSED);

        the_root = card_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void light_card_light_label_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    char eval_buf_1[LV_XML_EVAL_STRING_BUF_SIZE];
    lv_snprintf(eval_buf_1, sizeof(eval_buf_1), "%d%s", (int)(lv_subject_get_int(light_level)), "%");
    lv_label_set_text(obj, eval_buf_1);
}

