// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_PAGE_ENGINE_H
#define DISPLAY_PAGE_ENGINE_H


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DISPLAY_ENGINE_LINE_Y         DISPLAY_HEADER_LINE_Y
#define DISPLAY_ENGINE_ROW_1_Y        DISPLAY_ENGINE_LINE_Y  + DISPLAY_HEADER_LINE_SPACE_BELOW
#define DISPLAY_ENGINE_ROW_2_Y        DISPLAY_ENGINE_ROW_1_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_3_Y        DISPLAY_ENGINE_ROW_2_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_4_Y        DISPLAY_ENGINE_ROW_3_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_5_Y        DISPLAY_ENGINE_ROW_4_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_6_Y        DISPLAY_ENGINE_ROW_5_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_7_Y        DISPLAY_ENGINE_ROW_6_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_8_Y        DISPLAY_ENGINE_ROW_7_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_9_Y        DISPLAY_ENGINE_ROW_8_Y + DISPLAY_LINE_INTERVAL
#define DISPLAY_ENGINE_ROW_A_Y        DISPLAY_ENGINE_ROW_9_Y + DISPLAY_LINE_INTERVAL


// ####################################################################################################
// Constants
// ####################################################################################################


// ####################################################################################################
// Type Definitions
// ####################################################################################################


// ####################################################################################################
// Global Variables
// ####################################################################################################


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_engine               (const bool newPage);
void touch_page_engine                 (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine          (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_one  (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_two  (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_three(const uint32_t xS,const uint32_t yS);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif