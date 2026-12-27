/**
 * @file temperature_card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "temperature_card_gen.h"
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

static void temperature_card_temperature_arc_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void temperature_card_lv_label_0_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void temperature_card_target_label_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void temperature_card_lv_label_1_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void temperature_card_set_subject_cb(lv_event_t * e);
static void temperature_card_set_subject_cb_2(lv_event_t * e);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * temperature_card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_dial;
    static lv_style_t style_dial_value;
    static lv_style_t style_dial_value_heat;
    static lv_style_t style_dial_knob;
    static lv_style_t style_dial_knob_heat;
    static lv_style_t style_number;

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_dial_value_trans_props[] = {LV_STYLE_RECOLOR_OPA, 0};
        static lv_style_transition_dsc_t style_dial_value_trans_dsc;
        static const lv_style_prop_t style_dial_knob_trans_props[] = {LV_STYLE_BORDER_COLOR, 0};
        static lv_style_transition_dsc_t style_dial_knob_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_dial);
        lv_style_init(&style_dial_value);
        lv_style_init(&style_dial_value_heat);
        lv_style_init(&style_dial_knob);
        lv_style_init(&style_dial_knob_heat);
        lv_style_init(&style_number);

        lv_style_set_arc_color(&style_dial, COLOR_TRACK);
        lv_style_set_arc_opa(&style_dial, (255 * 30 / 100));
        lv_style_set_arc_width(&style_dial, LINE_WIDTH);
        lv_style_set_arc_rounded(&style_dial, true);
        lv_style_set_arc_color(&style_dial_value, COLOR_ACCENT);
        lv_style_set_arc_width(&style_dial_value, LINE_WIDTH);
        lv_style_set_arc_rounded(&style_dial_value, true);
        lv_style_set_recolor(&style_dial_value, COLOR_HEAT);
        lv_style_set_recolor_opa(&style_dial_value, (255 * 0 / 100));
        lv_style_transition_dsc_init(&style_dial_value_trans_dsc, style_dial_value_trans_props, lv_anim_path_linear, 400, 0, NULL);
        lv_style_set_transition(&style_dial_value, &style_dial_value_trans_dsc);
        lv_style_set_recolor_opa(&style_dial_value_heat, (255 * 100 / 100));
        lv_style_set_bg_color(&style_dial_knob, lv_color_hex(0xffffff));
        lv_style_set_bg_opa(&style_dial_knob, (255 * 100 / 100));
        lv_style_set_radius(&style_dial_knob, 100);
        lv_style_set_border_color(&style_dial_knob, COLOR_ACCENT);
        lv_style_set_border_width(&style_dial_knob, 3);
        lv_style_set_pad_all(&style_dial_knob, 3);
        lv_style_transition_dsc_init(&style_dial_knob_trans_dsc, style_dial_knob_trans_props, lv_anim_path_linear, 400, 0, NULL);
        lv_style_set_transition(&style_dial_knob, &style_dial_knob_trans_dsc);
        lv_style_set_border_color(&style_dial_knob_heat, COLOR_HEAT);
        lv_style_set_text_font(&style_number, font_number);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * card_0 = card_create(parent);
        lv_obj_set_name_static(card_0, "temperature_card_#");
        lv_obj_set_style_flex_main_place(card_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(card_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(card_0, LV_FLEX_ALIGN_CENTER, 0);

        lv_obj_t * temperature_arc = lv_arc_create(card_0);
        lv_obj_set_name(temperature_arc, "temperature_arc");
        lv_obj_set_width(temperature_arc, DIAL_SIZE);
        lv_obj_set_height(temperature_arc, DIAL_SIZE);
        lv_arc_set_min_value(temperature_arc, 16);
        lv_arc_set_max_value(temperature_arc, 30);
        lv_arc_bind_value(temperature_arc, target_temp);
        lv_obj_set_ext_draw_size(temperature_arc, 8);
        lv_obj_set_overflow_visible(temperature_arc, true);
        lv_subject_add_observer_obj(target_temp, temperature_card_temperature_arc_checked_binding_cb, temperature_arc, NULL);
        lv_subject_add_observer_obj(room_temp, temperature_card_temperature_arc_checked_binding_cb, temperature_arc, NULL);
        lv_obj_add_style(temperature_arc, &style_dial, 0);
        lv_obj_add_style(temperature_arc, &style_dial_value, LV_PART_INDICATOR);
        lv_obj_add_style(temperature_arc, &style_dial_value_heat, LV_PART_INDICATOR | LV_STATE_CHECKED);
        lv_obj_add_style(temperature_arc, &style_dial_knob, LV_PART_KNOB);
        lv_obj_add_style(temperature_arc, &style_dial_knob_heat, LV_PART_KNOB | LV_STATE_CHECKED);
        lv_obj_t * box_0 = box_create(temperature_arc);
        lv_obj_set_align(box_0, LV_ALIGN_CENTER);
        lv_obj_set_width(box_0, lv_pct(100));
        lv_obj_set_flex_flow(box_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_cross_place(box_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(box_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_gap(box_0, 4, 0);
        lv_obj_t * lv_label_0 = lv_label_create(box_0);
        lv_subject_add_observer_obj(target_temp, temperature_card_lv_label_0_text_binding_cb, lv_label_0, NULL);
        lv_subject_add_observer_obj(room_temp, temperature_card_lv_label_0_text_binding_cb, lv_label_0, NULL);
        lv_obj_add_style(lv_label_0, &style_note, 0);

        lv_obj_t * target_label = lv_label_create(box_0);
        lv_obj_set_name(target_label, "target_label");
        lv_subject_add_observer_obj(target_temp, temperature_card_target_label_text_binding_cb, target_label, NULL);
        lv_obj_add_style(target_label, &style_number, 0);

        lv_obj_t * lv_label_1 = lv_label_create(box_0);
        lv_subject_add_observer_obj(room_temp, temperature_card_lv_label_1_text_binding_cb, lv_label_1, NULL);
        lv_obj_add_style(lv_label_1, &style_note, 0);

        lv_obj_t * box_1 = box_create(temperature_arc);
        lv_obj_set_align(box_1, LV_ALIGN_BOTTOM_MID);
        lv_obj_set_flex_flow(box_1, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_gap(box_1, GAP, 0);
        lv_obj_set_ext_draw_size(box_1, 8);
        lv_obj_set_overflow_visible(box_1, true);
        lv_obj_t * minus = icon_button_create(box_1, icon_minus);
        lv_obj_set_name(minus, "minus");
        lv_obj_add_event_cb(minus, temperature_card_set_subject_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t * plus = icon_button_create(box_1, icon_plus);
        lv_obj_set_name(plus, "plus");
        lv_obj_add_event_cb(plus, temperature_card_set_subject_cb_2, LV_EVENT_CLICKED, NULL);

        the_root = card_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void temperature_card_temperature_arc_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_checked(obj, lv_subject_get_int(target_temp) > lv_subject_get_int(room_temp));
}

static void temperature_card_lv_label_0_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_label_set_text(obj, lv_subject_get_int(target_temp) > lv_subject_get_int(room_temp) ? "Heating" : "Idle");
}

static void temperature_card_target_label_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    char eval_buf_1[LV_XML_EVAL_STRING_BUF_SIZE];
    lv_snprintf(eval_buf_1, sizeof(eval_buf_1), "%d%s", (int)(lv_subject_get_int(target_temp)), "°");
    lv_label_set_text(obj, eval_buf_1);
}

static void temperature_card_lv_label_1_text_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    char eval_buf_1[LV_XML_EVAL_STRING_BUF_SIZE];
    lv_snprintf(eval_buf_1, sizeof(eval_buf_1), "%s%d%s", "Room ", (int)(lv_subject_get_int(room_temp)), "°");
    lv_label_set_text(obj, eval_buf_1);
}

static void temperature_card_set_subject_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_subject_set_int(target_temp, lv_subject_get_int(target_temp) - 1);
}

static void temperature_card_set_subject_cb_2(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_subject_set_int(target_temp, lv_subject_get_int(target_temp) + 1);
}

