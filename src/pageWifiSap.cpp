// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <esp_wifi.h>
#include "display.h"
#include "pageWifiSap.h"
#include "pageDisplayUtilities.h"
#include "pageDisplay.h"
#include "pageWifi.h"
#include "wifiDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DISPLAY_STNS_CONNECTED_IP_X      0
#define DISPLAY_STNS_CONNECTED_RSSI_X  110
#define DISPLAY_STNS_CONNECTED_HOST_X  150


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageWifiSapHeaderText[]       = "Wi-Fi Soft Access Point";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static uint8_t     wifiStaListNumPrevDisplay;
static uint32_t    wifiStaListNumMillis;
static uint8_t     stationListNumPrevDisplay;


// ####################################################################################################
// Display Page Wi-Fi Soft Access Point
// ####################################################################################################

void display_page_wifisap(const bool newPage) {

  uint8_t                i;
  uint8_t                j;
  char                   buffer[LOG_BUF_LEN];
  uint8_t                tempStationListNum;
  wifi_sta_list_t        wifi_sta_list;
  wifi_sta_mac_ip_list_t wifi_sta_ip_mac_list;
  uint8_t                maxClients;
  uint8_t                clientRow;

  if (newPage) {

    display_draw_header(pageWifiSapHeaderText);
    display_draw_button_menu_inactive();

    tft.setFreeFont(DISPLAY_FONT);
    tft.drawString("SSID:",     DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_1_Y);
    tft.drawString("AP IP:",    DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_2_Y);
    tft.drawString("# Devices:",DISPLAY_WIFI_COL_3_X, DISPLAY_WIFI_ROW_2_Y);
    tft.drawString(softAP_SSID, DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_1_Y);

    tft.drawString("Stations connected (max 9 displayed)", DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_4_Y);
    tft.drawLine(DISPLAY_HEADER_LINE_START_X, DISPLAY_WIFI_LINE_2_Y, DISPLAY_HEADER_LINE_END_X, DISPLAY_WIFI_LINE_2_Y, TFT_WHITE);

    displayWifi.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", WiFi.softAPIP().toString().c_str());
    displayWifi.drawString(buffer, 0, 0);
    displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayWifi.pushSprite(DISPLAY_WIFI_COL_2_X, DISPLAY_WIFI_ROW_2_Y);

  }

  esp_wifi_ap_get_sta_list(&wifi_sta_list);
  tempStationListNum = wifi_sta_list.num;

  if ((tempStationListNum != stationListNumPrevDisplay) || newPage) {
    stationListNumPrevDisplay = tempStationListNum;
    displayWifi.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%d", tempStationListNum);
    displayWifi.drawString(buffer, 0, 0);
    displayWifi.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayWifi.pushSprite(DISPLAY_WIFI_COL_4_X+20, DISPLAY_WIFI_ROW_2_Y);
  }

  esp_wifi_ap_get_sta_list(&wifi_sta_list);
  esp_wifi_ap_get_sta_list_with_ip(&wifi_sta_list, &wifi_sta_ip_mac_list);
  displayWifiNetworks.fillSprite(0);
  clientRow = 0;
  maxClients =  wifi_sta_list.num;
  if (maxClients > DISPLAY_WIFI_NETWORK_MAX) {
    maxClients = DISPLAY_WIFI_NETWORK_MAX;
  }

  if ((millis() > (wifiStaListNumMillis + WIFI_SCAN_INTERVAL_MS)) ||
      (wifi_sta_list.num != wifiStaListNumPrevDisplay)            || newPage) {

    wifiStaListNumMillis      = millis();
    wifiStaListNumPrevDisplay = wifi_sta_list.num;

    if (wifi_sta_list.num != 0) {

      for (i = 0; i < maxClients; i++) {
        //Serial.println(i);
        snprintf(buffer, sizeof(buffer), "%lu.%lu.%lu.%lu", wifi_sta_ip_mac_list.sta[i].ip.addr & 0xFF,
                 (wifi_sta_ip_mac_list.sta[i].ip.addr >>  8) & 0xFF,
                 (wifi_sta_ip_mac_list.sta[i].ip.addr >> 16) & 0xFF,
                 (wifi_sta_ip_mac_list.sta[i].ip.addr >> 24) & 0xFF);
        displayWifiNetworks.drawString(buffer, DISPLAY_STNS_CONNECTED_IP_X, clientRow);

        if (hostInfoPtr != -1) {
          for (j = 0; j <= hostInfoPtr; j++) {
            if (!strcmp(hostInfo[j].ipStr, buffer)) {
              displayWifiNetworks.drawString(hostInfo[j].hostName, DISPLAY_STNS_CONNECTED_HOST_X, clientRow);
              snprintf(buffer, sizeof(buffer), "%ld", hostInfo[j].rssi);
              displayWifiNetworks.drawString(buffer, DISPLAY_STNS_CONNECTED_RSSI_X, clientRow);
              break;
            }
          }
        }

        clientRow += DISPLAY_LINE_INTERVAL;

      }
    }
    else {
      displayWifiNetworks.drawString("No stations connected", DISPLAY_STNS_CONNECTED_IP_X, clientRow);
    }

    displayWifiNetworks.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayWifiNetworks.pushSprite(DISPLAY_WIFI_COL_1_X, DISPLAY_WIFI_ROW_5_Y);

  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_WIFISAP_SAP
// ####################################################################################################

void touch_page_wifi_sap(const uint32_t xS,const uint32_t yS) {

}
