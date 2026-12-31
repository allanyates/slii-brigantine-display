// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "pageWifi.h"
#include "display.h"
#include "pageWifiSta.h"
#include "pageDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################


// ####################################################################################################
// Constants
// ####################################################################################################


// ####################################################################################################
// Global Variables
// ####################################################################################################

TFT_eSprite displayWifi         = TFT_eSprite(&tft);
TFT_eSprite displayWifiNetworks = TFT_eSprite(&tft);
TFT_eSprite displayWifiSsid     = TFT_eSprite(&tft);


// ####################################################################################################
// Display Page Wi-Fi Configure
// ####################################################################################################

void display_page_wifi_configure(void) {

  displayWifiSsid.setColorDepth(1);
  displayWifiSsid.createSprite(DISPLAY_WIFI_SSID_WIDTH, DISPLAY_FONT_HEIGHT);
  displayWifiSsid.setTextDatum(TL_DATUM);
  displayWifiSsid.setFreeFont(DISPLAY_FONT);

  displayWifi.setColorDepth(1);
  displayWifi.createSprite(DISPLAY_WIFI_WIDTH, DISPLAY_FONT_HEIGHT);
  displayWifi.setTextDatum(TL_DATUM);
  displayWifi.setFreeFont(DISPLAY_FONT);

  displayWifiNetworks.setColorDepth(1);
  displayWifiNetworks.createSprite(DISPLAY_WIFI_TABLE_WIDTH, DISPLAY_WIFI_TABLE_HEIGHT);
  displayWifiNetworks.setTextDatum(TL_DATUM);
  displayWifiNetworks.setFreeFont(DISPLAY_FONT);


}