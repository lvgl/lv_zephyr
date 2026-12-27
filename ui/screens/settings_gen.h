/**
 * @file settings_gen.h
 */

#ifndef LVGL_PRO_SETTINGS_GEN_H
#define LVGL_PRO_SETTINGS_GEN_H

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
    SETTINGS_TIMELINE_SHOW = 0,
    _SETTINGS_TIMELINE_CNT = 1
}settings_timeline_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/



lv_obj_t * settings_create(void);

/**
 * Get a timeline of a settings
 * @param obj          pointer to a settings component
 * @param timeline_id  ID of the timeline
 * @return             pointer to the timeline or NULL if not found
 */
lv_anim_timeline_t * settings_get_timeline(lv_obj_t * obj, settings_timeline_t timeline_id);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_SETTINGS_GEN_H*/