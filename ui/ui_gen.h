/**
 * @file ui_gen.h
 */

#ifndef LVGL_PRO_UI_GEN_H
#define LVGL_PRO_UI_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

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



/* Prototypes for target functions, needed by responsive const definitions */

void ui_set_target(uint32_t target);
uint32_t ui_get_target(void);
bool ui_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define UI_TARGET_UNDEFINED        (0 << 1)
#define UI_TARGET_SMALL            (1 << 1)
#define UI_TARGET_SQUARE           (1 << 2)
#define UI_TARGET_MEDIUM           (1 << 3)
#define UI_TARGET_LARGE_PORTRAIT   (1 << 4)
#define UI_TARGET_LARGE_LANDSCAPE  (1 << 5)
#define UI_TARGET_ALL              0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef UI_COMPILE_TARGET
#define UI_COMPILE_TARGET UI_TARGET_ALL
#endif

#define UI_CHECK_COMPILE_TARGET(target) (UI_COMPILE_TARGET & (target) ? 1 : 0)

static inline int32_t gap() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 8;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 16;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 24;

    return 0;
}

#define GAP gap()
static inline int32_t radius() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 12;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 20;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 28;

    return 0;
}

#define RADIUS radius()
static inline int32_t button_size() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 32;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 56;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 80;

    return 0;
}

#define BUTTON_SIZE button_size()
static inline int32_t dial_size() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 150;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 290;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 380;

    return 0;
}

#define DIAL_SIZE dial_size()
static inline int32_t line_width() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 8;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 16;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 22;

    return 0;
}

#define LINE_WIDTH line_width()
static inline int32_t slider_height() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 14;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 22;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 32;

    return 0;
}

#define SLIDER_HEIGHT slider_height()
static inline int32_t switch_width() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 48;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 56;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 88;

    return 0;
}

#define SWITCH_WIDTH switch_width()
static inline int32_t switch_height() {
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) return 28;
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) return 32;
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) return 48;

    return 0;
}

#define SWITCH_HEIGHT switch_height()
#define COLOR_ACCENT (lv_color_hex(0x5B6CF0))
#define COLOR_HEAT (lv_color_hex(0xFF7A45))
#define COLOR_SUN (lv_color_hex(0xFFB938))
#define COLOR_TRACK (lv_color_hex(0x8A94A6))
#define COLOR_LIGHT_BG (lv_color_hex(0xEEF1F7))
#define COLOR_LIGHT_CARD (lv_color_hex(0xFFFFFF))
#define COLOR_LIGHT_TEXT (lv_color_hex(0x1B2030))
#define COLOR_DARK_BG (lv_color_hex(0x11141C))
#define COLOR_DARK_CARD (lv_color_hex(0x1D2230))
#define COLOR_DARK_TEXT (lv_color_hex(0xE8EBF3))


#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**
 * Animation path of a style transition with a `bezier(…)` easing. The control
 * points come from the transition descriptor's `user_data`, as a transition
 * descriptor cannot store animation parameters itself.
 */
static inline int32_t ui_style_transition_bezier_path_helper(const lv_anim_t * a)
{
    const lv_anim_bezier3_para_t * para = (const lv_anim_bezier3_para_t *)lv_anim_get_user_data(a);
    if(para == NULL) return lv_anim_path_linear(a);

    lv_anim_t a_tmp = *a;
    lv_anim_set_bezier3_param(&a_tmp, para->x1, para->y1, para->x2, para->y2);
    return lv_anim_path_custom_bezier3(&a_tmp);
}

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

/*----------------
 * Global styles
 *----------------*/

extern lv_style_t style_screen;
extern lv_style_t style_screen_dark;
extern lv_style_t style_title;
extern lv_style_t style_note;
extern lv_style_t style_icon;
extern lv_style_t style_track;
extern lv_style_t style_accent;
extern lv_style_t style_grow;
extern lv_style_t style_body;
extern lv_style_t style_side;

/*----------------
 * Fonts
 *----------------*/

/* Targets: small, square */
extern lv_font_t * font_small;
extern lv_font_t * font_body;
extern lv_font_t * font_title;
extern lv_font_t * font_number;
/* Targets: medium, large_portrait */




/* Targets: large_landscape */






/*----------------
 * Images
 *----------------*/


/* Targets: any */
extern const void * image_stripes;
/* Targets: small, square, medium, large_portrait */
extern const void * icon_settings;
extern const void * icon_close;
extern const void * icon_plus;
extern const void * icon_minus;
extern const void * icon_sun;
extern const void * icon_moon;
extern const void * icon_bell;
/* Targets: large_landscape */
extern const void * icon_settings;
extern const void * icon_close;
extern const void * icon_plus;
extern const void * icon_minus;
extern const void * icon_sun;
extern const void * icon_moon;
extern const void * icon_bell;
extern const void * icon_sun_knob;
extern const void * image_weather;
/* Targets: small, square */
extern const void * icon_sun_knob;
extern const void * image_weather;
/* Targets: medium, large_portrait */
extern const void * icon_sun_knob;
extern const void * image_weather;

/*----------------
 * Subjects
 *----------------*/

extern lv_subject_t * room_temp;
extern lv_subject_t * target_temp;
extern lv_subject_t * light_level;
extern lv_subject_t * dark_mode;
extern lv_subject_t * notifications;
extern lv_subject_t * auto_light;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

/*----------------
 * Easing Callbacks
 *----------------*/

/**
 * Initialize the component library
 */

void ui_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/box_gen.h"
#include "components/card_gen.h"
#include "components/header_gen.h"
#include "components/icon_button_gen.h"
#include "components/light_card_gen.h"
#include "components/setting_row_gen.h"
#include "components/temperature_card_gen.h"
#include "components/weather_card_gen.h"
#include "screens/home_gen.h"
#include "screens/settings_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_UI_GEN_H*/