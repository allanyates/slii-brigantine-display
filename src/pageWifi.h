// ####################################################################################################
// Header Guard
// ####################################################################################################

#ifndef PAGE_WIFI_H
#define PAGE_WIFI_H

// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <TFT_eSPI.h>


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DISPLAY_WIFI_ROW_1_Y        (DISPLAY_HEADER_LINE_Y + DISPLAY_HEADER_LINE_SPACE_BELOW)
#define DISPLAY_WIFI_ROW_2_Y        (DISPLAY_WIFI_ROW_1_Y  + DISPLAY_LINE_INTERVAL)
#define DISPLAY_WIFI_ROW_3_Y        (DISPLAY_WIFI_ROW_2_Y  + DISPLAY_LINE_INTERVAL)
#define DISPLAY_WIFI_ROW_4_Y        (DISPLAY_WIFI_ROW_3_Y  + DISPLAY_LINE_INTERVAL + 5)
#define DISPLAY_WIFI_LINE_2_Y       (DISPLAY_WIFI_ROW_4_Y  + 20)
#define DISPLAY_WIFI_ROW_5_Y        (DISPLAY_WIFI_LINE_2_Y + DISPLAY_LINE_INTERVAL - 15)
#define DISPLAY_WIFI_ROW_6_Y        (DISPLAY_WIFI_ROW_5_Y  + DISPLAY_LINE_INTERVAL)
#define DISPLAY_WIFI_COL_1_X        0
#define DISPLAY_WIFI_COL_2_X        65
#define DISPLAY_WIFI_COL_3_X        275
#define DISPLAY_WIFI_COL_4_X        345
#define DISPLAY_WIFI_LINE_START_X   0
#define DISPLAY_WIFI_LINE_END_X     DISPLAY_LCD_WIDTH
#define DISPLAY_WIFI_NETWORK_MAX    9
#define DISPLAY_WIFI_SSID_WIDTH     200
#define DISPLAY_WIFI_WIDTH          125
#define DISPLAY_WIFI_TABLE_WIDTH    (DISPLAY_BUTTON_SAVE_X - DISPLAY_BUTTON_SPACING)   // Clear of the Select button
#define DISPLAY_WIFI_TABLE_HEIGHT   (DISPLAY_LCD_HEIGHT - DISPLAY_WIFI_LINE_2_Y)


// ####################################################################################################
// Constants
// ####################################################################################################

#define WIFI_SCAN_INTERVAL_MS     10000


// ####################################################################################################
// External Global Variables
// ####################################################################################################

extern TFT_eSprite displayWifi;
extern TFT_eSprite displayWifiNetworks;
extern TFT_eSprite displayWifiSsid;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_wifi_configure(void);


// ####################################################################################################
// Header Guard
// ####################################################################################################

#endif