// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_UTILITIES_H
#define DISPLAY_UTILITIES_H


// ####################################################################################################
// Header Includes
// ####################################################################################################

#include "display.h"
#include "engine.h"


// ####################################################################################################
// Definitions
// ####################################################################################################


// ####################################################################################################
// Constants
// ####################################################################################################


// ####################################################################################################
// Global Variables
// ####################################################################################################


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void tab_one_select(const bool select);
void tab_two_select(const bool select);
void tab_three_select(const bool select);
void display_draw_button(const char *text, const uint16_t x, const uint16_t y,const buttonState_t state);
void display_draw_button2(const char *text, const char *text2, const uint16_t x, const uint16_t y, const buttonState_t state);
void display_draw_button_page(const char *text, const uint16_t x, const uint16_t y,const buttonState_t state);
void display_draw_button2_page(const char *text1, const char *text2, const uint16_t x, const uint16_t y, const buttonState_t state);
void display_draw_button3_page(const char *text1, const char *text2, const char *text3, const uint16_t x, const uint16_t y, const buttonState_t state);
void display_draw_button_raw(const char *text, const uint16_t x, const uint16_t y,const buttonState_t state,  const uint16_t h, const uint16_t w, const bool large);
void display_draw_button2_raw(const char *text1, const char *text2, const uint16_t x, const uint16_t y,const buttonState_t state, const uint16_t h, const uint16_t w,bool large);
void save_display_config(void);
void display_config_label2(const char *text1,const char *text2,const uint16_t x, const uint16_t y);
void display_draw_button3_raw(const char *text1, const char *text2, const char *text3, const uint16_t x,
                              const uint16_t y,  const buttonState_t state, const uint16_t h, const uint16_t w, const bool large);
void display_draw_button_raw_colour(const char *text, const uint16_t x, const uint16_t y,
                                    const uint16_t h, const uint16_t w, const uint16_t colour, const bool large);
void display_config_button_pulse(const char *text, const uint16_t x, const uint16_t y, bool *flag);
void display_format_seconds(const uint32_t totalSeconds, char *timeFormatted, const uint8_t sizeString);
void display_draw_header(const char *headerText);
void display_draw_button_menu_inactive();
void display_draw_button_menu_active();
void display_draw_tabs(const char *text1, const char *text2, const char *text3, const tabsButtonCount_t tabs);
void display_draw_tab_area_clear(void);
void tab_select_render(void);
void display_full_brightness(void);
void display_config_labelh2(const char *text1,const char *text2,const uint16_t x, const uint16_t y);
void display_config_button(const char *text, const uint16_t x, const uint16_t y, const buttonMode_t mode, const engineArrowMode_t arrowMode);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif