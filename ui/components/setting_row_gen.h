/**
 * @file setting_row_gen.h
 */

#ifndef LVGL_PRO_SETTING_ROW_GEN_H
#define LVGL_PRO_SETTING_ROW_GEN_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif

#if defined(LV_USE_XML) && LV_USE_XML
    #include "lv_xml/lv_xml.h"
#endif

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

typedef enum {
    SETTING_ROW_TIMELINE_SHOW = 0,
    _SETTING_ROW_TIMELINE_CNT = 1
}setting_row_timeline_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

lv_obj_t * setting_row_create(lv_obj_t * parent, const void * icon, const char * title, const char * note, lv_subject_t * subject);

/**
 * Get a timeline of a setting_row
 * @param obj          pointer to a setting_row component
 * @param timeline_id  ID of the timeline
 * @return             pointer to the timeline or NULL if not found
 */
lv_anim_timeline_t * setting_row_get_timeline(lv_obj_t * obj, setting_row_timeline_t timeline_id);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_SETTING_ROW_GEN_H*/