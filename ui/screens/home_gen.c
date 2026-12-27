/**
 * @file home_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "home_gen.h"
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
} home_t;

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

static lv_anim_timeline_t * timeline_show_create(lv_obj_t * obj);

static uint32_t home_get_instance_event;
static void home_get_instance_cb(lv_event_t * e);
static home_t * home_get_instance(lv_obj_t * obj);
static void home_destroy_instance(home_t * inst);
static void home_delete_cb(lv_event_t * e);
static void home_lv_obj_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * home_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    if(home_get_instance_event == 0) home_get_instance_event = lv_event_register_id();
    home_t * inst = lv_malloc(sizeof(home_t));
    lv_memzero(inst, sizeof(home_t));

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "home_#");
        lv_obj_add_event_cb(lv_obj_0, home_get_instance_cb, home_get_instance_event, inst);
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_scrollable(lv_obj_0, false);
        lv_subject_add_observer_obj(dark_mode, home_lv_obj_0_checked_binding_cb, lv_obj_0, NULL);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_add_style(lv_obj_0, &style_screen_dark, LV_STATE_CHECKED);
        lv_obj_t * header_0 = header_create(lv_obj_0, "Living room", "LVGL on Zephyr");
        lv_obj_t * open_settings = icon_button_create(header_0, icon_settings);
        lv_obj_set_name(open_settings, "open_settings");
        lv_obj_add_screen_create_event(open_settings, LV_EVENT_CLICKED, settings_create, LV_SCREEN_LOAD_ANIM_MOVE_LEFT, 300, 0);

        lv_obj_t * box_0 = box_create(lv_obj_0);
        lv_obj_set_width(box_0, lv_pct(100));
        lv_obj_set_flex_grow(box_0, 1);
        lv_obj_add_style(box_0, &style_body, 0);
        lv_obj_t * dial = temperature_card_create(box_0);
        lv_obj_set_name(dial, "dial");
        lv_obj_set_width(dial, lv_pct(100));
        lv_obj_set_height(dial, lv_pct(100));
        lv_obj_set_flex_grow(dial, 3);

        lv_obj_t * side = box_create(box_0);
        lv_obj_set_name(side, "side");
        lv_obj_set_width(side, lv_pct(100));
        lv_obj_set_height(side, lv_pct(100));
        lv_obj_set_flex_grow(side, 2);
        lv_obj_add_style(side, &style_side, 0);
        lv_obj_t * weather_card_0 = weather_card_create(side);
        lv_obj_set_width(weather_card_0, lv_pct(100));
        lv_obj_set_height(weather_card_0, lv_pct(100));
        lv_obj_set_flex_grow(weather_card_0, 1);

        lv_obj_t * light_card_0 = light_card_create(side);
        lv_obj_set_width(light_card_0, lv_pct(100));
        lv_obj_set_height(light_card_0, lv_pct(100));
        lv_obj_set_flex_grow(light_card_0, 1);


        /* create animation timeline(s) */
        lv_anim_timeline_t ** at_array = lv_malloc(sizeof(lv_anim_timeline_t *) * _HOME_TIMELINE_CNT);
        at_array[HOME_TIMELINE_SHOW] = timeline_show_create(lv_obj_0);
        inst->timelines = at_array;

        lv_obj_add_play_timeline_event(lv_obj_0, LV_EVENT_SCREEN_LOAD_START, home_get_timeline(lv_obj_0, HOME_TIMELINE_SHOW), 0, false);

        the_root = lv_obj_0;
    }
    #endif

    if(the_root) lv_obj_add_event_cb(the_root, home_delete_cb, LV_EVENT_DELETE, inst);
    else home_destroy_instance(inst); /* no target matched, so nothing owns it */

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

lv_anim_timeline_t * home_get_timeline(lv_obj_t * obj, home_timeline_t timeline_id)
{
    if ((uint32_t)timeline_id >= _HOME_TIMELINE_CNT) {
        LV_LOG_WARN("home has no timeline with %d ID", timeline_id);
        return NULL;
    }

    home_t * inst = home_get_instance(obj);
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

    selector_and_prop = ((LV_STYLE_TRANSLATE_Y & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "dial"));
    lv_anim_set_values(&a, 40, 0);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_timeline_add(at, 300, &a);

    selector_and_prop = ((LV_STYLE_OPA & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "dial"));
    lv_anim_set_values(&a, 0, 255);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_timeline_add(at, 300, &a);

    selector_and_prop = ((LV_STYLE_TRANSLATE_Y & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "side"));
    lv_anim_set_values(&a, 40, 0);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_timeline_add(at, 450, &a);

    selector_and_prop = ((LV_STYLE_OPA & 0xff) << 24) | 0;
    lv_anim_init(&a);
    lv_anim_set_custom_exec_cb(&a, int_anim_exec_cb);
    lv_anim_set_var(&a, lv_obj_find_by_name(obj, "side"));
    lv_anim_set_values(&a, 0, 255);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_user_data(&a, (void *)((uintptr_t)selector_and_prop));
    lv_anim_timeline_add(at, 450, &a);

    return at;
}

static void home_get_instance_cb(lv_event_t * e)
{
    void ** out = lv_event_get_param(e);
    *out = lv_event_get_user_data(e);
}

static home_t * home_get_instance(lv_obj_t * obj)
{
    home_t * inst = NULL;
    for(lv_obj_t * o = obj; o && !inst; o = lv_obj_get_parent(o)) {
        lv_obj_send_event(o, home_get_instance_event, &inst);
    }
    return inst;
}

static void home_destroy_instance(home_t * inst)
{
    if(inst->timelines) {
        for(uint32_t i = 0; i < 1; i++) lv_anim_timeline_delete(inst->timelines[i]);
        lv_free(inst->timelines);
    }
    lv_free(inst);
}

static void home_delete_cb(lv_event_t * e)
{
    home_destroy_instance(lv_event_get_user_data(e));
}

static void home_lv_obj_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_checked(obj, lv_subject_get_int(dark_mode) == 1);
}

