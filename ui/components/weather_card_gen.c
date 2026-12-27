/**
 * @file weather_card_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "weather_card_gen.h"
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
} weather_card_t;

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

static lv_anim_timeline_t * timeline_hover_create(lv_obj_t * obj);

static uint32_t weather_card_get_instance_event;
static void weather_card_get_instance_cb(lv_event_t * e);
static weather_card_t * weather_card_get_instance(lv_obj_t * obj);
static void weather_card_destroy_instance(weather_card_t * inst);
static void weather_card_delete_cb(lv_event_t * e);
/* Private event code for a condition trigger. One per XML element, never per
 * instance, so it cannot run away. */
static lv_event_code_t weather_card_play_timeline_event_trigger_code;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * weather_card_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    if(weather_card_get_instance_event == 0) weather_card_get_instance_event = lv_event_register_id();
    weather_card_t * inst = lv_malloc(sizeof(weather_card_t));
    lv_memzero(inst, sizeof(weather_card_t));

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * card_0 = card_create(parent);
        lv_obj_set_name_static(card_0, "weather_card_#");
        lv_obj_add_event_cb(card_0, weather_card_get_instance_cb, weather_card_get_instance_event, inst);
        lv_obj_set_flex_flow(card_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(card_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(card_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(card_0, LV_FLEX_ALIGN_CENTER, 0);

        if(weather_card_play_timeline_event_trigger_code == 0) weather_card_play_timeline_event_trigger_code = lv_event_register_id();
        lv_obj_t * image = lv_image_create(card_0);
        lv_obj_set_name(image, "image");
        lv_image_set_src(image, image_weather);

        lv_obj_t * box_0 = box_create(card_0);
        lv_obj_set_flex_flow(box_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_t * lv_label_0 = lv_label_create(box_0);
        lv_label_set_text(lv_label_0, "14°");
        lv_obj_add_style(lv_label_0, &style_title, 0);

        lv_obj_t * lv_label_1 = lv_label_create(box_0);
        lv_label_set_text(lv_label_1, "Cloudy");
        lv_obj_add_style(lv_label_1, &style_note, 0);


        /* create animation timeline(s) */
        lv_anim_timeline_t ** at_array = lv_malloc(sizeof(lv_anim_timeline_t *) * _WEATHER_CARD_TIMELINE_CNT);
        at_array[WEATHER_CARD_TIMELINE_HOVER] = timeline_hover_create(card_0);
        inst->timelines = at_array;

        lv_obj_add_play_timeline_event(card_0, weather_card_play_timeline_event_trigger_code, weather_card_get_timeline(card_0, WEATHER_CARD_TIMELINE_HOVER), 0, false);
        if(true) lv_obj_send_event(card_0, weather_card_play_timeline_event_trigger_code, NULL);

        the_root = card_0;
    }
    #endif

    if(the_root) lv_obj_add_event_cb(the_root, weather_card_delete_cb, LV_EVENT_DELETE, inst);
    else weather_card_destroy_instance(inst); /* no target matched, so nothing owns it */

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

lv_anim_timeline_t * weather_card_get_timeline(lv_obj_t * obj, weather_card_timeline_t timeline_id)
{
    if ((uint32_t)timeline_id >= _WEATHER_CARD_TIMELINE_CNT) {
        LV_LOG_WARN("weather_card has no timeline with %d ID", timeline_id);
        return NULL;
    }

    weather_card_t * inst = weather_card_get_instance(obj);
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

static lv_anim_timeline_t * timeline_hover_create(lv_obj_t * obj)
{
    lv_anim_timeline_t * at = lv_anim_timeline_create();
    lv_anim_timeline_set_repeat_count(at, LV_ANIM_REPEAT_INFINITE);
    lv_anim_timeline_t * at_to_merge = NULL;

    lv_anim_t a;
    uint32_t selector_and_prop;

    selector_and_prop = ((LV_STYLE_TRANSLATE_Y & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "image"));
    lv_anim_set_values(&a, -3, 3);
    lv_anim_set_duration(&a, 1500);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_timeline_add(at, 0, &a);

    selector_and_prop = ((LV_STYLE_TRANSLATE_Y & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "image"));
    lv_anim_set_values(&a, 3, -3);
    lv_anim_set_duration(&a, 1500);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_early_apply(&a, false);
    lv_anim_timeline_add(at, 1500, &a);

    return at;
}

static void weather_card_get_instance_cb(lv_event_t * e)
{
    void ** out = lv_event_get_param(e);
    *out = lv_event_get_user_data(e);
}

static weather_card_t * weather_card_get_instance(lv_obj_t * obj)
{
    weather_card_t * inst = NULL;
    for(lv_obj_t * o = obj; o && !inst; o = lv_obj_get_parent(o)) {
        lv_obj_send_event(o, weather_card_get_instance_event, &inst);
    }
    return inst;
}

static void weather_card_destroy_instance(weather_card_t * inst)
{
    if(inst->timelines) {
        for(uint32_t i = 0; i < 1; i++) lv_anim_timeline_delete(inst->timelines[i]);
        lv_free(inst->timelines);
    }
    lv_free(inst);
}

static void weather_card_delete_cb(lv_event_t * e)
{
    weather_card_destroy_instance(lv_event_get_user_data(e));
}

