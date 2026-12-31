// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <esp_wifi_ap_get_sta_list.h>
#include "pageWifiSta.h"
#include "pageWifi.h"
#include "display.h"
#include "pageDisplayUtilities.h"
#include "pageDisplay.h"
#include "wifiDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageWifiStaHeaderText[] = "Wi-Fi Station";
const char wifiStaConnectedText[]  = "Connected";
const char wifiStaFaultText[]      = "Fault";

const char *wifiStatusName[] = {
  "Idle",
  "No SSID",
  "Scan Complete",
  "Connected",
  "Connect Failed",
  "Connection Lost",
  "Disconnected"
};


// ####################################################################################################
// Global Variables
// ####################################################################################################

static IPAddress   wifiLocalIpPrevDisplay;
static bool        internetConnectedPrevDisplay;
static bool        wifiScanResultsDisplayed;
static char        wifiSsidPrevDisplay[LOG_BUF_LEN];
static bool        wifiScanRunning;
static uint32_t    wifiScanRunMillis;
static char        wifiApIpPrevDisplay[20];
static wl_status_t wifiStatusPrevDisplay;
static uint32_t    wifiRssiPrevDisplay;
static wifiJoinState_t wifiJoinPrevDisplay;
static volatile bool   wifiSelectTouched;


// ####################################################################################################
// Display Page Wi-Fi Station
// ####################################################################################################

void display_page_wifista(const bool newPage) {

  int8_t      wifiScanStatus;
  uint8_t     i;
  char        buffer[LOG_BUF_LEN];
  wl_status_t tempWifiStatus;
  IPAddress   tempWifiLocalIp;
  int32_t     tempRssi;
  bool        wifiLocalIpUpdate;
  char        tempWifiSsid[WIFI_SSID_MAX_LEN];
  uint16_t    networkRow;
  uint8_t     maxNetworks;
  uint8_t     textWidth;
  uint8_t     networkSsidWidth;

  wifiLocalIpUpdate = false;

  if (newPage) {

    display_draw_header(pageWifiStaHeaderText);
    display_draw_button_menu_inactive();

    tft.setFreeFont(DISPLAY_FONT);
    tft.drawString("Status:",  DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_1_Y);
    tft.drawString("RSSI:",    DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_2_Y);
    tft.drawString("SSID:",    DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_3_Y);

    tft.drawString("Local IP:", DISPLAY_WIFI_COL_3_X, DISPLAY_WIFI_ROW_1_Y);
    tft.drawString("AP IP:",   DISPLAY_WIFI_COL_3_X, DISPLAY_WIFI_ROW_2_Y);
    if (clockMode == CLOCK_MASTER) {
      tft.drawString("Internet:", DISPLAY_WIFI_COL_3_X, DISPLAY_WIFI_ROW_3_Y);
    }

    tft.drawString("Networks available (max 9 displayed)", DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_4_Y);
    tft.drawLine(DISPLAY_HEADER_LINE_START_X, DISPLAY_WIFI_LINE_2_Y, DISPLAY_HEADER_LINE_END_X, DISPLAY_WIFI_LINE_2_Y, TFT_WHITE);

    displayWifiNetworks.fillSprite(0);
    displayWifiNetworks.drawString("Scanning...", 0, 0);
    displayWifiNetworks.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayWifiNetworks.pushSprite(DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_5_Y);
    wifiScanRunning = false;

  }

  // Network selection is for the clock master; slaves only ever join the master
  if (clockMode == CLOCK_MASTER) {
    if (newPage) {
      display_draw_button("Select", DISPLAY_BUTTON_SAVE_X, DISPLAY_BUTTON_SAVE_Y, BUTTON_STATE_INACTIVE);
    }
    wifiJoinState_t joinState = wifi_join_state();
    if ((joinState != wifiJoinPrevDisplay) || newPage) {
      wifiJoinPrevDisplay = joinState;
      static const char *joinText[] = { "", "Joining...", "Joined", "Bad password?", "Not found", "Join failed" };
      displayWifi.fillSprite(0);
      displayWifi.drawString(joinText[joinState], 0, 0);
      displayWifi.setBitmapColor((joinState == WIFI_JOIN_OK) ? TFT_GREEN :
                                 (joinState == WIFI_JOIN_CONNECTING) ? TFT_WHITE : TFT_RED, TFT_BLACK);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_4_Y);
    }
  }

  if (wifiSelectTouched) {
    wifiSelectTouched = false;
    display_draw_button("Select", DISPLAY_BUTTON_SAVE_X, DISPLAY_BUTTON_SAVE_Y, BUTTON_STATE_ACTIVE);
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  tempWifiStatus = WiFi.status();
  if ((tempWifiStatus != wifiStatusPrevDisplay) || newPage) {
    wifiLocalIpUpdate     = true;
    wifiStatusPrevDisplay = tempWifiStatus;
    displayWifi.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", wifiStatusName[tempWifiStatus]);
    displayWifi.drawString(buffer, 0, 0);
    if (tempWifiStatus == WL_CONNECTED) {
      displayWifi.setBitmapColor(TFT_GREEN, TFT_BLACK);
    }
    else {
      displayWifi.setBitmapColor(TFT_RED, TFT_BLACK);
    }
    displayWifi.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_1_Y);
  }

  if (tempWifiStatus == WL_CONNECTED) {

    if (clockMode == CLOCK_MASTER) {

      if ((internetConnected != internetConnectedPrevDisplay) || wifiLocalIpUpdate || newPage) {
        internetConnectedPrevDisplay = internetConnected;
        if (internetConnected) {
          displayWifi.fillSprite(0);
          displayWifi.drawString(wifiStaConnectedText, 0, 0);
          displayWifi.setBitmapColor(TFT_GREEN, TFT_BLACK);
          displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_3_Y);
        }
        else {
          displayWifi.fillSprite(0);
          displayWifi.drawString(wifiStaFaultText, 0, 0);
          displayWifi.setBitmapColor(TFT_RED, TFT_BLACK);
          displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_3_Y);
        }
      }
    }

    tempWifiLocalIp = WiFi.localIP();
    if ((tempWifiLocalIp != wifiLocalIpPrevDisplay) || wifiLocalIpUpdate || newPage) {
      wifiLocalIpPrevDisplay = tempWifiLocalIp;
      displayWifi.fillSprite(0);
      snprintf(buffer, sizeof(buffer), "%s", WiFi.localIP().toString().c_str());
      displayWifi.drawString(buffer, 0, 0);
      displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_1_Y);
    }

    tempRssi = WiFi.RSSI();
    if ((tempRssi != wifiRssiPrevDisplay) || wifiLocalIpUpdate || newPage) {
      wifiRssiPrevDisplay = tempRssi;
      displayWifi.fillSprite(0);
      snprintf(buffer, sizeof(buffer), "%3ld", tempRssi);
      displayWifi.drawString(buffer, 0, 0);
      displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_2_Y);
    }

    snprintf(tempWifiSsid, sizeof(tempWifiSsid), "%s", WiFi.SSID().c_str());
    if (strcmp(tempWifiSsid, wifiSsidPrevDisplay) || wifiLocalIpUpdate || newPage) {
      strncpy(wifiSsidPrevDisplay, tempWifiSsid, sizeof(wifiSsidPrevDisplay));
      displayWifiSsid.fillSprite(0);
      displayWifiSsid.drawString(tempWifiSsid, 0, 0);
      displayWifiSsid.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifiSsid.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_3_Y);
    }

    if (strcmp(WiFi.gatewayIP().toString().c_str(), wifiApIpPrevDisplay) || wifiLocalIpUpdate || newPage) {
      strncpy(wifiApIpPrevDisplay, softAccessPointIP, sizeof(wifiApIpPrevDisplay));
      displayWifi.fillSprite(0);
      displayWifi.drawString(WiFi.gatewayIP().toString().c_str(), 0, 0);
      displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_2_Y);
    }

  }
  else {
    if (wifiLocalIpUpdate || newPage) {
      displayWifi.fillSprite(0);
      displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_2_Y);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_1_Y);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_2_Y);
      displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X, DISPLAY_WIFI_ROW_3_Y);
      displayWifiSsid.fillSprite(0);
      displayWifiSsid.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifiSsid.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_3_Y);
    }
  }

  wifiLocalIpUpdate = false;

  if (!wifiScanRunning && !wifi_join_busy()) {   // A scan would upset a join in progress
    if ((millis() > (wifiScanRunMillis + WIFI_SCAN_INTERVAL_MS)) || newPage) {
      wifiScanRunMillis        = millis();
      wifiScanRunning          = true;
      wifiScanResultsDisplayed = false;
      WiFi.scanNetworks(true);              // Background scan
    }
  }

  wifiScanStatus = WiFi.scanComplete();

  if (wifiScanStatus == WIFI_SCAN_RUNNING) {
    // Do nothing
  }
  else if (wifiScanStatus == WIFI_SCAN_FAILED) {
    // Try scan again immediately
    wifiScanRunMillis = 0;
    wifiScanRunning   = false;
  }
  else if (!wifiScanResultsDisplayed) {

    wifiScanRunning          = false;
    wifiScanResultsDisplayed = true;

    displayWifiNetworks.fillSprite(0);
    displayWifiNetworks.setTextDatum(TL_DATUM);

    if (wifiScanStatus == 0) {
      displayWifiNetworks.drawString("No Networks Available", 0, 0);
      displayWifiNetworks.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifiNetworks.pushSprite(DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_5_Y);
    }
    else {
      networkRow = 0;
      maxNetworks = wifiScanStatus;
      if (maxNetworks > DISPLAY_WIFI_NETWORK_MAX) {
        maxNetworks = DISPLAY_WIFI_NETWORK_MAX;
      }
      networkSsidWidth = 0;
      tft.setFreeFont(DISPLAY_FONT);
      for (i = 0; i < maxNetworks; i++) {
        textWidth = tft.textWidth(WiFi.SSID(i).c_str());
        if (textWidth > networkSsidWidth) {
          networkSsidWidth = textWidth;
        }
      }
      for (i = 0; i < maxNetworks; i++) {
        displayWifiNetworks.drawString(WiFi.SSID(i).c_str(), 0, networkRow);
        snprintf(buffer, sizeof(buffer), "%ld", WiFi.RSSI(i));
        displayWifiNetworks.drawString(buffer, networkSsidWidth + 5, networkRow);
        if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) {
          displayWifiNetworks.drawString(displayValueOpen,networkSsidWidth + 40, networkRow);
        }
        networkRow += DISPLAY_LINE_INTERVAL;
      }
      displayWifiNetworks.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayWifiNetworks.pushSprite(DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_5_Y);
    }
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_WIFISTA_STATION
// ####################################################################################################

void touch_page_wifi_station(const uint32_t xS,const uint32_t yS) {

  if ((clockMode == CLOCK_MASTER) && !wifi_join_busy() &&
      (xS > DISPLAY_BUTTON_SAVE_X) && (xS < (DISPLAY_BUTTON_SAVE_X + DISPLAY_BUTTON_WIDTH)) &&
      (yS > DISPLAY_BUTTON_SAVE_Y)) {
    message_log(INFO, "...Wi-Fi select touched");
    wifiSelectTouched = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_WIFI_SELECT;
  }

}