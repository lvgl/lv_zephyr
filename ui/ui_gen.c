/**
 * @file ui_gen.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "ui.h"

#if defined(LV_USE_XML) && LV_USE_XML
#endif /* LV_USE_XML */

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void check_font(lv_font_t ** font, const char * name);

/**********************
 *  STATIC VARIABLES
 **********************/

static uint32_t ui_target = UI_COMPILE_TARGET;

/*----------------
 * Translations
 *----------------*/

/**********************
 *  GLOBAL VARIABLES
 **********************/

/*--------------------
 *  Permanent screens
 *-------------------*/

/*----------------
 * Fonts
 *----------------*/

lv_font_t * font_small;
extern lv_font_t font_small_small_square_data;
lv_font_t * font_body;
extern lv_font_t font_body_small_square_data;
lv_font_t * font_title;
extern lv_font_t font_title_small_square_data;
lv_font_t * font_number;
extern lv_font_t font_number_small_square_data;
extern lv_font_t font_small_medium_large_portrait_data;
extern lv_font_t font_body_medium_large_portrait_data;
extern lv_font_t font_title_medium_large_portrait_data;
extern lv_font_t font_number_medium_large_portrait_data;
extern lv_font_t font_small_large_landscape_data;
extern lv_font_t font_body_large_landscape_data;
extern lv_font_t font_title_large_landscape_data;
extern lv_font_t font_number_large_landscape_data;

/*----------------
 * Images
 *----------------*/


/* Targets: any */
const void * image_stripes = NULL;
extern const void * image_stripes_data;
/* Targets: small, square, medium, large_portrait */
const void * icon_settings = NULL;
extern const void * icon_settings_small_square_medium_large_portrait_data;
const void * icon_close = NULL;
extern const void * icon_close_small_square_medium_large_portrait_data;
const void * icon_plus = NULL;
extern const void * icon_plus_small_square_medium_large_portrait_data;
const void * icon_minus = NULL;
extern const void * icon_minus_small_square_medium_large_portrait_data;
const void * icon_sun = NULL;
extern const void * icon_sun_small_square_medium_large_portrait_data;
const void * icon_moon = NULL;
extern const void * icon_moon_small_square_medium_large_portrait_data;
const void * icon_bell = NULL;
extern const void * icon_bell_small_square_medium_large_portrait_data;
/* Targets: large_landscape */
extern const void * icon_settings_large_landscape_data;
extern const void * icon_close_large_landscape_data;
extern const void * icon_plus_large_landscape_data;
extern const void * icon_minus_large_landscape_data;
extern const void * icon_sun_large_landscape_data;
extern const void * icon_moon_large_landscape_data;
extern const void * icon_bell_large_landscape_data;
const void * icon_sun_knob = NULL;
extern const void * icon_sun_knob_large_landscape_data;
const void * image_weather = NULL;
extern const void * image_weather_large_landscape_data;
/* Targets: small, square */
extern const void * icon_sun_knob_small_square_data;
extern const void * image_weather_small_square_data;
/* Targets: medium, large_portrait */
extern const void * icon_sun_knob_medium_large_portrait_data;
extern const void * image_weather_medium_large_portrait_data;

/*----------------
 * Global styles
 *----------------*/

lv_style_t style_screen;
lv_style_t style_screen_dark;
lv_style_t style_title;
lv_style_t style_note;
lv_style_t style_icon;
lv_style_t style_track;
lv_style_t style_accent;
lv_style_t style_grow;
lv_style_t style_body;
lv_style_t style_side;

/*----------------
 * Subjects
 *----------------*/

lv_subject_t * room_temp;
lv_subject_t * target_temp;
lv_subject_t * light_level;
lv_subject_t * dark_mode;
lv_subject_t * notifications;
lv_subject_t * auto_light;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void ui_init_gen(const char * asset_path)
{
    /* When running from the editor the theme set from the XML should overwrite this */
#if !defined(LV_EDITOR_PREVIEW)
#if LV_USE_THEME_SIMPLE
    lv_display_t * disp = lv_display_get_default();
    lv_theme_t * th = lv_theme_simple_init(disp);
    lv_display_set_theme(disp, th);
#else
    LV_LOG_WARN("Simple theme is selected in project.xml but LV_USE_THEME_SIMPLE is disabled");
#endif
#endif /*LV_EDITOR_PREVIEW*/


    /*----------------
     * Fonts
     *----------------*/

    /* Targets: small, square */

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_SMALL | UI_TARGET_SQUARE)
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) {
        if (!font_small) {
            /* font_small */
            /* get font 'font_small' from a C array */
            font_small = &font_small_small_square_data;

        }
        if (!font_body) {
            /* font_body */
            /* get font 'font_body' from a C array */
            font_body = &font_body_small_square_data;

        }
        if (!font_title) {
            /* font_title */
            /* get font 'font_title' from a C array */
            font_title = &font_title_small_square_data;

        }
        if (!font_number) {
            /* font_number */
            /* get font 'font_number' from a C array */
            font_number = &font_number_small_square_data;

        }
    }
    #endif
    /* Targets: medium, large_portrait */

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) {
        if (!font_small) {
            /* font_small */
            /* get font 'font_small' from a C array */
            font_small = &font_small_medium_large_portrait_data;

        }
        if (!font_body) {
            /* font_body */
            /* get font 'font_body' from a C array */
            font_body = &font_body_medium_large_portrait_data;

        }
        if (!font_title) {
            /* font_title */
            /* get font 'font_title' from a C array */
            font_title = &font_title_medium_large_portrait_data;

        }
        if (!font_number) {
            /* font_number */
            /* get font 'font_number' from a C array */
            font_number = &font_number_medium_large_portrait_data;

        }
    }
    #endif
    /* Targets: large_landscape */

    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_LARGE_LANDSCAPE)
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) {
        if (!font_small) {
            /* font_small */
            /* get font 'font_small' from a C array */
            font_small = &font_small_large_landscape_data;

        }
        if (!font_body) {
            /* font_body */
            /* get font 'font_body' from a C array */
            font_body = &font_body_large_landscape_data;

        }
        if (!font_title) {
            /* font_title */
            /* get font 'font_title' from a C array */
            font_title = &font_title_large_landscape_data;

        }
        if (!font_number) {
            /* font_number */
            /* get font 'font_number' from a C array */
            font_number = &font_number_large_landscape_data;

        }
    }
    #endif

    /*----------------
     * Images
     *----------------*/


    /* Targets: any */
    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_ALL)
    if (ui_check_target(UI_TARGET_ALL)) {
        /* image_stripes */
        if (!image_stripes) {
            image_stripes = &image_stripes_data;
        }
    }
    #endif
    /* Targets: small, square, medium, large_portrait */
    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_SMALL | UI_TARGET_SQUARE | UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE | UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) {
        /* icon_settings */
        if (!icon_settings) {
            icon_settings = &icon_settings_small_square_medium_large_portrait_data;
        }
        /* icon_close */
        if (!icon_close) {
            icon_close = &icon_close_small_square_medium_large_portrait_data;
        }
        /* icon_plus */
        if (!icon_plus) {
            icon_plus = &icon_plus_small_square_medium_large_portrait_data;
        }
        /* icon_minus */
        if (!icon_minus) {
            icon_minus = &icon_minus_small_square_medium_large_portrait_data;
        }
        /* icon_sun */
        if (!icon_sun) {
            icon_sun = &icon_sun_small_square_medium_large_portrait_data;
        }
        /* icon_moon */
        if (!icon_moon) {
            icon_moon = &icon_moon_small_square_medium_large_portrait_data;
        }
        /* icon_bell */
        if (!icon_bell) {
            icon_bell = &icon_bell_small_square_medium_large_portrait_data;
        }
    }
    #endif
    /* Targets: large_landscape */
    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_LARGE_LANDSCAPE)
    if (ui_check_target(UI_TARGET_LARGE_LANDSCAPE)) {
        /* icon_settings */
        if (!icon_settings) {
            icon_settings = &icon_settings_large_landscape_data;
        }
        /* icon_close */
        if (!icon_close) {
            icon_close = &icon_close_large_landscape_data;
        }
        /* icon_plus */
        if (!icon_plus) {
            icon_plus = &icon_plus_large_landscape_data;
        }
        /* icon_minus */
        if (!icon_minus) {
            icon_minus = &icon_minus_large_landscape_data;
        }
        /* icon_sun */
        if (!icon_sun) {
            icon_sun = &icon_sun_large_landscape_data;
        }
        /* icon_moon */
        if (!icon_moon) {
            icon_moon = &icon_moon_large_landscape_data;
        }
        /* icon_bell */
        if (!icon_bell) {
            icon_bell = &icon_bell_large_landscape_data;
        }
        /* icon_sun_knob */
        if (!icon_sun_knob) {
            icon_sun_knob = &icon_sun_knob_large_landscape_data;
        }
        /* image_weather */
        if (!image_weather) {
            image_weather = &image_weather_large_landscape_data;
        }
    }
    #endif
    /* Targets: small, square */
    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_SMALL | UI_TARGET_SQUARE)
    if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_SQUARE)) {
        /* icon_sun_knob */
        if (!icon_sun_knob) {
            icon_sun_knob = &icon_sun_knob_small_square_data;
        }
        /* image_weather */
        if (!image_weather) {
            image_weather = &image_weather_small_square_data;
        }
    }
    #endif
    /* Targets: medium, large_portrait */
    #if UI_CHECK_COMPILE_TARGET(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)
    if (ui_check_target(UI_TARGET_MEDIUM | UI_TARGET_LARGE_PORTRAIT)) {
        /* icon_sun_knob */
        if (!icon_sun_knob) {
            icon_sun_knob = &icon_sun_knob_medium_large_portrait_data;
        }
        /* image_weather */
        if (!image_weather) {
            image_weather = &image_weather_medium_large_portrait_data;
        }
    }
    #endif

    /*----------------
     * Global styles
     *----------------*/

    static bool style_inited = false;

    if (!style_inited) {
        static const lv_style_prop_t style_screen_trans_props[] = {LV_STYLE_BG_COLOR, LV_STYLE_TEXT_COLOR, 0};
        static lv_style_transition_dsc_t style_screen_trans_dsc;


        /*Init all styles*/
        lv_style_init(&style_screen);
        lv_style_init(&style_screen_dark);
        lv_style_init(&style_title);
        lv_style_init(&style_note);
        lv_style_init(&style_icon);
        lv_style_init(&style_track);
        lv_style_init(&style_accent);
        lv_style_init(&style_grow);
        lv_style_init(&style_body);
        lv_style_init(&style_side);

        lv_style_set_bg_color(&style_screen, COLOR_LIGHT_BG);
        lv_style_set_text_color(&style_screen, COLOR_LIGHT_TEXT);
        lv_style_set_text_font(&style_screen, font_body);
        lv_style_set_pad_all(&style_screen, GAP);
        lv_style_set_pad_gap(&style_screen, GAP);
        lv_style_transition_dsc_init(&style_screen_trans_dsc, style_screen_trans_props, lv_anim_path_linear, 400, 0, NULL);
        lv_style_set_transition(&style_screen, &style_screen_trans_dsc);
        lv_style_set_bg_color(&style_screen_dark, COLOR_DARK_BG);
        lv_style_set_text_color(&style_screen_dark, COLOR_DARK_TEXT);
        lv_style_set_text_font(&style_title, font_title);
        lv_style_set_text_font(&style_note, font_small);
        lv_style_set_text_opa(&style_note, (255 * 65 / 100));
        lv_style_set_image_recolor(&style_icon, COLOR_ACCENT);
        lv_style_set_image_recolor_opa(&style_icon, (255 * 100 / 100));
        lv_style_set_bg_color(&style_track, COLOR_TRACK);
        lv_style_set_bg_opa(&style_track, (255 * 30 / 100));
        lv_style_set_radius(&style_track, 100);
        lv_style_set_bg_color(&style_accent, COLOR_ACCENT);
        lv_style_set_bg_opa(&style_accent, (255 * 100 / 100));
        lv_style_set_radius(&style_accent, 100);
        lv_style_set_transform_width(&style_grow, 2);
        lv_style_set_transform_height(&style_grow, 2);

        #if UI_CHECK_COMPILE_TARGET(UI_TARGET_SMALL | UI_TARGET_MEDIUM | UI_TARGET_LARGE_LANDSCAPE)
        if (ui_check_target(UI_TARGET_SMALL | UI_TARGET_MEDIUM | UI_TARGET_LARGE_LANDSCAPE)) {
            lv_style_set_flex_flow(&style_body, LV_FLEX_FLOW_ROW);
            lv_style_set_pad_gap(&style_body, GAP);
            lv_style_set_flex_flow(&style_side, LV_FLEX_FLOW_COLUMN);
            lv_style_set_pad_gap(&style_side, GAP);

        }
        #endif
        #if UI_CHECK_COMPILE_TARGET(UI_TARGET_SQUARE | UI_TARGET_LARGE_PORTRAIT)
        if (ui_check_target(UI_TARGET_SQUARE | UI_TARGET_LARGE_PORTRAIT)) {
            lv_style_set_flex_flow(&style_body, LV_FLEX_FLOW_COLUMN);
            lv_style_set_pad_gap(&style_body, GAP);
            lv_style_set_flex_flow(&style_side, LV_FLEX_FLOW_ROW);
            lv_style_set_pad_gap(&style_side, GAP);

        }
        #endif
        style_inited = true;
    }

    /*----------------
     * Subjects
     *----------------*/
    room_temp = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_int(room_temp, 20);
    target_temp = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_min_value_int(target_temp, 16);
    lv_subject_set_max_value_int(target_temp, 30);
    lv_subject_set_int(target_temp, 23);
    light_level = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_min_value_int(light_level, 0);
    lv_subject_set_max_value_int(light_level, 100);
    lv_subject_set_int(light_level, 60);
    dark_mode = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_min_value_int(dark_mode, 0);
    lv_subject_set_max_value_int(dark_mode, 1);
    lv_subject_set_int(dark_mode, 0);
    notifications = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_min_value_int(notifications, 0);
    lv_subject_set_max_value_int(notifications, 1);
    lv_subject_set_int(notifications, 1);
    auto_light = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_min_value_int(auto_light, 0);
    lv_subject_set_max_value_int(auto_light, 1);
    lv_subject_set_int(auto_light, 0);

    /*----------------
     * Translations
     *----------------*/

#if defined(LV_USE_XML) && LV_USE_XML
    /* Register widgets */

    /* Check all fonts / default if needed. This prevents fonts that are used in one target but
       defined in another from causing assertion failures during rendering of the Preview. */
    check_font(&font_small, "font_small");
    check_font(&font_body, "font_body");
    check_font(&font_title, "font_title");
    check_font(&font_number, "font_number");

    /* Register fonts */
    lv_xml_register_font(NULL, "font_small", font_small);
    lv_xml_register_font(NULL, "font_body", font_body);
    lv_xml_register_font(NULL, "font_title", font_title);
    lv_xml_register_font(NULL, "font_number", font_number);

    /* Register subjects */
    lv_xml_register_subject(NULL, "room_temp", room_temp);
    lv_xml_register_subject(NULL, "target_temp", target_temp);
    lv_xml_register_subject(NULL, "light_level", light_level);
    lv_xml_register_subject(NULL, "dark_mode", dark_mode);
    lv_xml_register_subject(NULL, "notifications", notifications);
    lv_xml_register_subject(NULL, "auto_light", auto_light);

    /* Register callbacks */

    /* Register easing callbacks */

    /* Register images */
    lv_xml_register_image(NULL, "image_stripes", image_stripes);
    lv_xml_register_image(NULL, "icon_settings", icon_settings);
    lv_xml_register_image(NULL, "icon_close", icon_close);
    lv_xml_register_image(NULL, "icon_plus", icon_plus);
    lv_xml_register_image(NULL, "icon_minus", icon_minus);
    lv_xml_register_image(NULL, "icon_sun", icon_sun);
    lv_xml_register_image(NULL, "icon_moon", icon_moon);
    lv_xml_register_image(NULL, "icon_bell", icon_bell);
    lv_xml_register_image(NULL, "icon_sun_knob", icon_sun_knob);
    lv_xml_register_image(NULL, "image_weather", image_weather);
#endif

#if !defined(LV_USE_XML) || LV_USE_XML == 0
    /*--------------------
     *  Permanent screens
     *-------------------*/
    /* If XML is enabled it's assumed that the permanent screens are created
     * manually from XML using lv_xml_create() */
#endif
}

void ui_set_target(uint32_t target)
{
    ui_target = target;
}

uint32_t ui_get_target(void)
{
    return ui_target;
}

bool ui_check_target(uint32_t target)
{
    return (ui_target & target) ? true : false;
}

/* Callbacks */

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void check_font(lv_font_t ** font, const char * name)
{
    if (!(*font)) {
        *font = (lv_font_t *)LV_FONT_DEFAULT;
        LV_LOG_WARN("font `%s` was not set. Using `LV_FONT_DEFAULT` instead", name);
    }
}