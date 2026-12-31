// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <WiFi.h>
#include "pageWifiSelect.h"
#include "pageWifiPassword.h"
#include "pageWifi.h"
#include "display.h"
#include "pageDisplayUtilities.h"
#include "pageDisplay.h"
#include "wifiDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define SELECT_MAX_NETWORKS   20
#define SELECT_ROWS           5
#define SELECT_ROW_Y          (DISPLAY_HEADER_LINE_Y + DISPLAY_HEADER_LINE_SPACE_BELOW)
#define SELECT_ROW_PITCH      44
#define SELECT_ROW_HEIGHT     40
#define SELECT_PREV_X         0
#define SELECT_NEXT_X         (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define SELECT_BACK_X         DISPLAY_BUTTON_SAVE_X

static_assert(SELECT_ROW_Y + SELECT_ROWS * SELECT_ROW_PITCH <= DISPLAY_BUTTON_MENU_Y, "rows overlap the buttons");

typedef struct {
  char    ssid[33];
  int32_t rssi;
  bool    open;
} selectNetwork_t;


// ####################################################################################################
// Global Variables
// ####################################################################################################

static selectNetwork_t selectList[SELECT_MAX_NETWORKS];   // Snapshot, so touches match what is shown
static uint8_t         selectCount;
static uint8_t         selectPage;
static bool            selectScanned;
static volatile bool   selectRedraw;
static uint32_t        selectScanMillis;
static bool            selectScanning;     // Only consume scans that this page started
static portMUX_TYPE    selectMux = portMUX_INITIALIZER_UNLOCKED;


// ####################################################################################################
// Take a copy of the scan: strongest first, one entry per name
// ####################################################################################################

static void select_snapshot(const int16_t found) {

  static selectNetwork_t list[SELECT_MAX_NETWORKS];
  uint8_t                count = 0;

  for (int16_t i = 0; i < found; i++) {
    String  ssid = WiFi.SSID(i);
    int32_t rssi = WiFi.RSSI(i);
    int     at;

    if (!ssid.length() || (ssid == softAP_SSID)) {
      continue;                                        // Hidden, or our own access point
    }
    for (at = 0; at < count; at++) {
      if (ssid == list[at].ssid) {
        break;
      }
    }
    if (at < count) {                                  // Same name from another access point
      if (rssi <= list[at].rssi) {
        continue;
      }
      memmove(&list[at], &list[at + 1], (count - at - 1) * sizeof(list[0]));
      count--;
    }
    for (at = 0; (at < count) && (list[at].rssi >= rssi); at++) {
    }
    if (at >= SELECT_MAX_NETWORKS) {
      continue;
    }
    if (count == SELECT_MAX_NETWORKS) {
      count--;
    }
    memmove(&list[at + 1], &list[at], (count - at) * sizeof(list[0]));
    snprintf(list[at].ssid, sizeof(list[at].ssid), "%s", ssid.c_str());
    list[at].rssi = rssi;
    list[at].open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
    count++;
  }

  portENTER_CRITICAL(&selectMux);
  memcpy(selectList, list, sizeof(selectList));
  selectCount = count;
  if ((selectPage * SELECT_ROWS) >= selectCount) {
    selectPage = 0;
  }
  portEXIT_CRITICAL(&selectMux);

}


// ####################################################################################################
// Draw the rows
// ####################################################################################################

static void select_draw_list(void) {

  char     buffer[24];
  uint16_t y;

  tft.setFreeFont(DISPLAY_FONT);

  for (uint8_t row = 0; row < SELECT_ROWS; row++) {
    uint8_t i = selectPage * SELECT_ROWS + row;
    y = SELECT_ROW_Y + row * SELECT_ROW_PITCH;
    tft.fillRect(0, y, DISPLAY_LCD_WIDTH, SELECT_ROW_HEIGHT, TFT_BLACK);

    if (i >= selectCount) {
      if ((row == 0) && !selectCount) {
        tft.setTextDatum(TL_DATUM);
        tft.drawString(selectScanned ? "No Networks Available" : "Scanning...", 8, y + 10);
      }
      continue;
    }

    wifiKnown_t known = wifi_network_known(selectList[i].ssid);
    tft.drawRoundRect(0, y, DISPLAY_LCD_WIDTH, SELECT_ROW_HEIGHT, DISPLAY_BUTTON_RADIUS, TFT_WHITE);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor((known == WIFI_KNOWN_NONE) ? TFT_WHITE : TFT_GREEN, TFT_BLACK);
    tft.drawString(selectList[i].ssid, 8, y + SELECT_ROW_HEIGHT / 2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buffer, sizeof(buffer), "%s %ld",
             (known == WIFI_KNOWN_SAVED) ? "saved" : (known == WIFI_KNOWN_SECRET) ? "known" :
             selectList[i].open ? "open" : "", (long)selectList[i].rssi);
    tft.setTextDatum(MR_DATUM);
    tft.drawString(buffer, DISPLAY_LCD_WIDTH - 8, y + SELECT_ROW_HEIGHT / 2);
  }
  tft.setTextDatum(TL_DATUM);

}


// ####################################################################################################
// Display Page Wi-Fi Select
// ####################################################################################################

void display_page_wifi_select(const bool newPage) {

  int16_t scanStatus;

  if (newPage) {
    display_draw_header("Select Network");
    display_draw_button_menu_inactive();
    display_draw_button("Prev", SELECT_PREV_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    display_draw_button("Next", SELECT_NEXT_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    display_draw_button("Back", SELECT_BACK_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    selectCount   = 0;
    selectPage    = 0;
    selectScanned = false;
    selectRedraw  = true;
    selectScanning   = false;
    selectScanMillis = millis() - WIFI_SCAN_INTERVAL_MS;   // Scan now
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  // Results are left for the Wi-Fi library to free: the house task may be reading its own
  scanStatus = WiFi.scanComplete();
  if (selectScanning && (scanStatus != WIFI_SCAN_RUNNING)) {
    selectScanning = false;
    if (scanStatus >= 0) {
      select_snapshot(scanStatus);
      selectScanned = true;
      selectRedraw  = true;
    }
  }
  if (!selectScanning && (scanStatus != WIFI_SCAN_RUNNING) && !wifi_join_busy() &&
      ((millis() - selectScanMillis) >= WIFI_SCAN_INTERVAL_MS)) {
    selectScanMillis = millis();
    selectScanning   = true;
    WiFi.scanNetworks(true);              // Background scan
  }

  if (selectRedraw) {
    selectRedraw = false;
    select_draw_list();
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_WIFI_SELECT
// ####################################################################################################

void touch_page_wifi_select(const uint32_t xS,const uint32_t yS) {

  selectNetwork_t chosen;
  bool            found = false;

  if (yS > DISPLAY_BUTTON_MENU_Y) {
    if (xS < (SELECT_PREV_X + DISPLAY_BUTTON_WIDTH)) {
      if (selectPage > 0) {
        selectPage--;
        selectRedraw = true;
      }
    }
    else if ((xS > SELECT_NEXT_X) && (xS < (SELECT_NEXT_X + DISPLAY_BUTTON_WIDTH))) {
      if (((selectPage + 1) * SELECT_ROWS) < selectCount) {
        selectPage++;
        selectRedraw = true;
      }
    }
    else if ((xS > SELECT_BACK_X) && (xS < (SELECT_BACK_X + DISPLAY_BUTTON_WIDTH))) {
      displayPage = DISPLAY_PAGE_WIFI_STATION;
    }
    return;
  }

  if (yS < SELECT_ROW_Y) {
    return;
  }

  portENTER_CRITICAL(&selectMux);
  uint32_t row = (yS - SELECT_ROW_Y) / SELECT_ROW_PITCH;
  uint32_t i   = selectPage * SELECT_ROWS + row;
  if ((row < SELECT_ROWS) && (i < selectCount)) {
    chosen = selectList[i];
    found  = true;
  }
  portEXIT_CRITICAL(&selectMux);

  if (found) {
    message_log(INFO, "...Wi-Fi network touched");
    wifi_password_open(chosen.ssid, chosen.open);
    displayPage = DISPLAY_PAGE_WIFI_PASSWORD;
  }

}
