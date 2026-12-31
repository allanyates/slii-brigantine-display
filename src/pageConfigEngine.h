// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef DISPLAY_PAGE_CONFIG_ENGINE_H
#define DISPLAY_PAGE_CONFIG_ENGINE_H


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DISPLAY_CONFIG_ENGINE_ARROW_X             10
#define DISPLAY_CONFIG_ENGINE_ARROW_Y             10

#define DISPLAY_CONFIG_ENGINE_HM_HEADER_RUN_X     (DISPLAY_LCD_WIDTH / 4)
#define DISPLAY_CONFIG_ENGINE_HM_HEADER_SET_X     ((DISPLAY_LCD_WIDTH * 3) / 4)
#define DISPLAY_CONFIG_ENGINE_HOUR_METER_RUN_X    (DISPLAY_CONFIG_ENGINE_HM_HEADER_RUN_X - (DISPLAY_ENGINE_HOUR_METER_WIDTH / 2))
#define DISPLAY_CONFIG_ENGINE_HOUR_METER_SET_X    (DISPLAY_CONFIG_ENGINE_HM_HEADER_SET_X - (DISPLAY_ENGINE_HOUR_METER_WIDTH / 2))

#define DISPLAY_CONFIG_ENGINE_HEADER_RUN_Y        (DISPLAY_HEADER_LINE_Y               + 15)
#define DISPLAY_CONFIG_ENGINE_HEADER_SET_Y        (DISPLAY_CONFIG_ENGINE_HEADER_RUN_Y)
#define DISPLAY_CONFIG_ENGINE_HOUR_METER_RUN_Y    (DISPLAY_CONFIG_ENGINE_HEADER_RUN_Y  + 30)
#define DISPLAY_CONFIG_ENGINE_HOUR_METER_SET_Y    (DISPLAY_CONFIG_ENGINE_HOUR_METER_RUN_Y)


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

void display_page_config_engine(const bool newPage);
void touch_page_config_fire    (const uint32_t xS,const uint32_t yS);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif