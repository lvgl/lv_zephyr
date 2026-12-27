/**
 * @file settings_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "settings_gen.h"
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
} settings_t;

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

static lv_anim_timeline_t * timeline_show_create(lv_obj_t * obj);

static uint32_t settings_get_instance_event;
static void settings_get_instance_cb(lv_event_t * e);
static settings_t * settings_get_instance(lv_obj_t * obj);
static void settings_destroy_instance(settings_t * inst);
static void settings_delete_cb(lv_event_t * e);
static void settings_lv_obj_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * settings_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    if(settings_get_instance_event == 0) settings_get_instance_event = lv_event_register_id();
    settings_t * inst = lv_malloc(sizeof(settings_t));
    lv_memzero(inst, sizeof(settings_t));

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "settings_#");
        lv_obj_add_event_cb(lv_obj_0, settings_get_instance_cb, settings_get_instance_event, inst);
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_scrollable(lv_obj_0, false);
        lv_subject_add_observer_obj(dark_mode, settings_lv_obj_0_checked_binding_cb, lv_obj_0, NULL);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_add_style(lv_obj_0, &style_screen_dark, LV_STATE_CHECKED);
        lv_obj_t * header_0 = header_create(lv_obj_0, "Settings", "Tap a switch to change it");
        lv_obj_t * close_settings = icon_button_create(header_0, icon_close);
        lv_obj_set_name(close_settings, "close_settings");
        lv_obj_add_screen_create_event(close_settings, LV_EVENT_CLICKED, home_create, LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, 300, 0);

        lv_obj_t * dark_mode_row = setting_row_create(lv_obj_0, icon_moon, "Dark mode", "Easier on the eyes", dark_mode);
        lv_obj_set_name(dark_mode_row, "dark_mode_row");

        lv_obj_t * notifications_row = setting_row_create(lv_obj_0, icon_bell, "Notifications", "Tell me when it is warm", notifications);
        lv_obj_set_name(notifications_row, "notifications_row");

        lv_obj_t * auto_light_row = setting_row_create(lv_obj_0, icon_sun, "Auto light", "Follow the daylight", auto_light);
        lv_obj_set_name(auto_light_row, "auto_light_row");


        /* create animation timeline(s) */
        lv_anim_timeline_t ** at_array = lv_malloc(sizeof(lv_anim_timeline_t *) * _SETTINGS_TIMELINE_CNT);
        at_array[SETTINGS_TIMELINE_SHOW] = timeline_show_create(lv_obj_0);
        inst->timelines = at_array;

        lv_obj_add_play_timeline_event(lv_obj_0, LV_EVENT_SCREEN_LOAD_START, settings_get_timeline(lv_obj_0, SETTINGS_TIMELINE_SHOW), 0, false);

        the_root = lv_obj_0;
    }
    #endif

    if(the_root) lv_obj_add_event_cb(the_root, settings_delete_cb, LV_EVENT_DELETE, inst);
    else settings_destroy_instance(inst); /* no target matched, so nothing owns it */

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

lv_anim_timeline_t * settings_get_timeline(lv_obj_t * obj, settings_timeline_t timeline_id)
{
    if ((uint32_t)timeline_id >= _SETTINGS_TIMELINE_CNT) {
        LV_LOG_WARN("settings has no timeline with %d ID", timeline_id);
        return NULL;
    }

    settings_t * inst = settings_get_instance(obj);
    return inst ? inst->timelines[timeline_id] : NULL;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/


static lv_anim_timeline_t * timeline_show_create(lv_obj_t * obj)
{
    lv_anim_timeline_t * at = lv_anim_timeline_create();
    lv_anim_timeline_t * at_to_merge = NULL;

    lv_anim_t a;



    lv_obj_t * dark_mode_row = lv_obj_find_by_name(obj, "dark_mode_row");
    at_to_merge = setting_row_get_timeline(dark_mode_row, SETTING_ROW_TIMELINE_SHOW);
    lv_anim_timeline_merge(at, at_to_merge, 300);

    lv_obj_t * notifications_row = lv_obj_find_by_name(obj, "notifications_row");
    at_to_merge = setting_row_get_timeline(notifications_row, SETTING_ROW_TIMELINE_SHOW);
    lv_anim_timeline_merge(at, at_to_merge, 400);

    lv_obj_t * auto_light_row = lv_obj_find_by_name(obj, "auto_light_row");
    at_to_merge = setting_row_get_timeline(auto_light_row, SETTING_ROW_TIMELINE_SHOW);
    lv_anim_timeline_merge(at, at_to_merge, 500);

    return at;
}

static void settings_get_instance_cb(lv_event_t * e)
{
    void ** out = lv_event_get_param(e);
    *out = lv_event_get_user_data(e);
}

static settings_t * settings_get_instance(lv_obj_t * obj)
{
    settings_t * inst = NULL;
    for(lv_obj_t * o = obj; o && !inst; o = lv_obj_get_parent(o)) {
        lv_obj_send_event(o, settings_get_instance_event, &inst);
    }
    return inst;
}

static void settings_destroy_instance(settings_t * inst)
{
    if(inst->timelines) {
        for(uint32_t i = 0; i < 1; i++) lv_anim_timeline_delete(inst->timelines[i]);
        lv_free(inst->timelines);
    }
    lv_free(inst);
}

static void settings_delete_cb(lv_event_t * e)
{
    settings_destroy_instance(lv_event_get_user_data(e));
}

static void settings_lv_obj_0_checked_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_checked(obj, lv_subject_get_int(dark_mode) == 1);
}

