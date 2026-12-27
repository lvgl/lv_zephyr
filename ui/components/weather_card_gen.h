/**
 * @file weather_card_gen.h
 */

#ifndef LVGL_PRO_WEATHER_CARD_GEN_H
#define LVGL_PRO_WEATHER_CARD_GEN_H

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
    WEATHER_CARD_TIMELINE_HOVER = 0,
    _WEATHER_CARD_TIMELINE_CNT = 1
}weather_card_timeline_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

lv_obj_t * weather_card_create(lv_obj_t * parent);

/**
 * Get a timeline of a weather_card
 * @param obj          pointer to a weather_card component
 * @param timeline_id  ID of the timeline
 * @return             pointer to the timeline or NULL if not found
 */
lv_anim_timeline_t * weather_card_get_timeline(lv_obj_t * obj, weather_card_timeline_t timeline_id);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_WEATHER_CARD_GEN_H*/