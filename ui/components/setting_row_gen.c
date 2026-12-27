/**
 * @file setting_row_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "setting_row_gen.h"
#include "../ui.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

typedef struct {
    /* Index is the <COMP>_TIMELINE_* enum. Kept here rather than the root's
     * user_data, which stays free for the user. */
    lv_anim_timeline_t ** timelines;
} setting_row_t;

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

static lv_anim_timeline_t * timeline_show_create(lv_obj_t * obj);

static uint32_t setting_row_get_instance_event;
static void setting_row_get_instance_cb(lv_event_t * e);
static setting_row_t * setting_row_get_instance(lv_obj_t * obj);
static void setting_row_destroy_instance(setting_row_t * inst);
static void setting_row_delete_cb(lv_event_t * e);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * setting_row_create(lv_obj_t * parent, const void * icon, const char * title, const char * note, lv_subject_t * subject)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_switch;
    static lv_style_t style_switch_off;
    static lv_style_t style_switch_knob;

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_switch_off_trans_props[] = {LV_STYLE_BG_OPA, 0};
        static lv_style_transition_dsc_t style_switch_off_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_switch);
        lv_style_init(&style_switch_off);
        lv_style_init(&style_switch_knob);

        lv_style_set_anim_duration(&style_switch, 250);
        lv_style_set_bg_color(&style_switch_off, COLOR_ACCENT);
        lv_style_set_bg_opa(&style_switch_off, (255 * 0 / 100));
        lv_style_set_radius(&style_switch_off, 100);
        lv_style_transition_dsc_init(&style_switch_off_trans_dsc, style_switch_off_trans_props, lv_anim_path_linear, 250, 0, NULL);
        lv_style_set_transition(&style_switch_off, &style_switch_off_trans_dsc);
        lv_style_set_bg_color(&style_switch_knob, lv_color_hex(0xffffff));
        lv_style_set_bg_opa(&style_switch_knob, (255 * 100 / 100));
        lv_style_set_radius(&style_switch_knob, 100);
        lv_style_set_pad_all(&style_switch_knob, -3);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    if(setting_row_get_instance_event == 0) setting_row_get_instance_event = lv_event_register_id();
    setting_row_t * inst = lv_malloc(sizeof(setting_row_t));
    lv_memzero(inst, sizeof(setting_row_t));

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * card_0 = card_create(parent);
        lv_obj_set_name_static(card_0, "setting_row_#");
        lv_obj_add_event_cb(card_0, setting_row_get_instance_cb, setting_row_get_instance_event, inst);
        lv_obj_set_width(card_0, lv_pct(100));
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(card_0, LV_FLEX_ALIGN_CENTER, 0);

        lv_obj_t * lv_image_0 = lv_image_create(card_0);
        lv_image_set_src(lv_image_0, icon);
        lv_obj_add_style(lv_image_0, &style_icon, 0);

        lv_obj_t * box_0 = box_create(card_0);
        lv_obj_set_flex_flow(box_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_grow(box_0, 1);
        lv_obj_t * lv_label_0 = lv_label_create(box_0);
        lv_label_set_text(lv_label_0, title);

        lv_obj_t * lv_label_1 = lv_label_create(box_0);
        lv_label_set_text(lv_label_1, note);
        lv_obj_add_style(lv_label_1, &style_note, 0);

        lv_obj_t * toggle = lv_switch_create(card_0);
        lv_obj_set_name(toggle, "toggle");
        lv_obj_set_width(toggle, SWITCH_WIDTH);
        lv_obj_set_height(toggle, SWITCH_HEIGHT);
        lv_obj_bind_checked(toggle, subject);
        lv_obj_add_style(toggle, &style_track, 0);
        lv_obj_add_style(toggle, &style_switch, 0);
        lv_obj_add_style(toggle, &style_switch_off, LV_PART_INDICATOR);
        lv_obj_add_style(toggle, &style_accent, LV_PART_INDICATOR | LV_STATE_CHECKED);
        lv_obj_add_style(toggle, &style_switch_knob, LV_PART_KNOB);


        /* create animation timeline(s) */
        lv_anim_timeline_t ** at_array = lv_malloc(sizeof(lv_anim_timeline_t *) * _SETTING_ROW_TIMELINE_CNT);
        at_array[SETTING_ROW_TIMELINE_SHOW] = timeline_show_create(card_0);
        inst->timelines = at_array;

        the_root = card_0;
    }
    #endif

    if(the_root) lv_obj_add_event_cb(the_root, setting_row_delete_cb, LV_EVENT_DELETE, inst);
    else setting_row_destroy_instance(inst); /* no target matched, so nothing owns it */

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

lv_anim_timeline_t * setting_row_get_timeline(lv_obj_t * obj, setting_row_timeline_t timeline_id)
{
    if ((uint32_t)timeline_id >= _SETTING_ROW_TIMELINE_CNT) {
        LV_LOG_WARN("setting_row has no timeline with %d ID", timeline_id);
        return NULL;
    }

    setting_row_t * inst = setting_row_get_instance(obj);
    return inst ? inst->timelines[timeline_id] : NULL;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/* Helper function to execute animations */
static void int_anim_exec_cb(lv_anim_t * a, int32_t v)
{
    uint32_t data = (lv_uintptr_t)lv_anim_get_user_data(a);
    lv_style_prop_t prop = data >> 24;
    lv_style_selector_t selector = data & 0x00ffffff;

    lv_style_value_t style_value;
    style_value.num = v;
    lv_obj_set_local_style_prop(a->var, prop, style_value, selector);
}

static lv_anim_timeline_t * timeline_show_create(lv_obj_t * obj)
{
    lv_anim_timeline_t * at = lv_anim_timeline_create();
    lv_anim_timeline_t * at_to_merge = NULL;

    lv_anim_t a;
    uint32_t selector_and_prop;

    selector_and_prop = ((LV_STYLE_TRANSLATE_X & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, 60, 0);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_timeline_add(at, 0, &a);

    selector_and_prop = ((LV_STYLE_OPA & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, 0, 255);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_timeline_add(at, 0, &a);

    return at;
}

static void setting_row_get_instance_cb(lv_event_t * e)
{
    void ** out = lv_event_get_param(e);
    *out = lv_event_get_user_data(e);
}

static setting_row_t * setting_row_get_instance(lv_obj_t * obj)
{
    setting_row_t * inst = NULL;
    for(lv_obj_t * o = obj; o && !inst; o = lv_obj_get_parent(o)) {
        lv_obj_send_event(o, setting_row_get_instance_event, &inst);
    }
    return inst;
}

static void setting_row_destroy_instance(setting_row_t * inst)
{
    if(inst->timelines) {
        for(uint32_t i = 0; i < 1; i++) lv_anim_timeline_delete(inst->timelines[i]);
        lv_free(inst->timelines);
    }
    lv_free(inst);
}

static void setting_row_delete_cb(lv_event_t * e)
{
    setting_row_destroy_instance(lv_event_get_user_data(e));
}

