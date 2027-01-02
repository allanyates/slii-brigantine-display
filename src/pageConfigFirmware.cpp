// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <brignet_ota.h>

#include "display.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"
#include "touch.h"
#include "otaPush.h"
#include "pageConfigFirmware.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_FW_UPDATE_X      DISPLAY_BUTTON_SAVE_X
#define PAGE_FW_UPDATE_Y      DISPLAY_BUTTON_SAVE_Y
#define PAGE_FW_HEADER_Y      (DISPLAY_HEADER_LINE_Y + 7)
#define PAGE_FW_ROW_Y(row)    (DISPLAY_HEADER_LINE_Y + 31 + ((row) * DISPLAY_LINE_INTERVAL))
#define PAGE_FW_NAME_X        6
#define PAGE_FW_NAME_W        210
#define PAGE_FW_STATUS_X      224
#define PAGE_FW_STATUS_W      (DISPLAY_LCD_WIDTH - PAGE_FW_STATUS_X)
#define PAGE_FW_REFRESH_MS    500


// ####################################################################################################
// Constants
// ####################################################################################################

const char configFirmwareHeaderText[] = "Firmware Update";
const char configFirmwareTab1Text[]   = "Displays";
const char configFirmwareTab2Text[]   = "Fire";
const char configFirmwareTab3Text[]   = "Stations";
const char configFirmwareButtonText[] = "Update";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static otaView_t     firmwareView;
static otaView_t     firmwareShown;
static int8_t        firmwareButtonShown;
static uint32_t      firmwareDrawnMillis;
static volatile bool firmwareUpdateTouched;       // Set by the touch task
static bool          firmwareReceiving;
static bool          firmwareCheckDue;            // This tab has not been checked yet


static otaGroup_t firmware_group(void) {

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_TWO:   return OTA_FIRE;
    case DISPLAY_PAGE_TAB_THREE: return OTA_STATIONS;
    default:                     return OTA_DISPLAYS;
  }

}


static void firmware_text(const char *text, const uint16_t colour, const int32_t x, const int32_t y,
                          const uint16_t width) {

  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(colour, TFT_BLACK);
  tft.setTextPadding(width);                      // Erases what was there before
  tft.drawString(text, x, y);
  tft.setTextPadding(0);

}


// A slave being updated: progress only
static void firmware_receiving(const bool newPage) {

  char text[32];
  if (newPage) {
    display_draw_header(configFirmwareHeaderText);
    firmware_text("Receiving new firmware", TFT_YELLOW, PAGE_FW_NAME_X, PAGE_FW_ROW_Y(1), 300);
    firmware_text("Do not switch off. The display restarts itself.", TFT_WHITE,
                  PAGE_FW_NAME_X, PAGE_FW_ROW_Y(3), DISPLAY_LCD_WIDTH - 10);
  }
  snprintf(text, sizeof(text), "%u%%", brigota::percent());
  firmware_text(text, TFT_WHITE, PAGE_FW_NAME_X, PAGE_FW_ROW_Y(2), 100);

}


// ####################################################################################################
// Display Page Firmware Update
// ####################################################################################################

void display_page_config_firmware(const bool newPage) {

  bool newTab = false;

  if (newPage) {
    firmwareReceiving = (clockMode != CLOCK_MASTER);
  }
  if (firmwareReceiving) {
    firmware_receiving(newPage);
    return;
  }

  if (newPage) {
    display_draw_header(configFirmwareHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(configFirmwareTab1Text, configFirmwareTab2Text, configFirmwareTab3Text, TABS_TWO_BUTTON);
    displayPageTab        = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev    = DISPLAY_PAGE_TAB_ONE;
    firmwareUpdateTouched = false;
  }

  if (displayPageTab != displayPageTabPrev) {
    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    newTab = true;
  }

  if (newPage || newTab) {
    tab_select_render();
    memset(&firmwareShown, 0, sizeof(firmwareShown));
    firmwareButtonShown = -1;
    firmwareCheckDue    = true;
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (firmwareCheckDue && ota_check_request(firmware_group())) {   // Waits for a running job
    firmwareCheckDue = false;
  }

  if (firmwareUpdateTouched) {
    firmwareUpdateTouched = false;
    ota_update_request(firmware_group());
  }

  if (!newPage && !newTab && ((millis() - firmwareDrawnMillis) < PAGE_FW_REFRESH_MS)) {
    return;
  }
  firmwareDrawnMillis = millis();
  ota_view(firmware_group(), firmwareView);

  if (newPage || newTab || strcmp(firmwareView.header, firmwareShown.header)) {
    firmware_text(firmwareView.header, TFT_LIGHTGREY, PAGE_FW_NAME_X, PAGE_FW_HEADER_Y, DISPLAY_LCD_WIDTH - 10);
  }

  for (uint8_t i = 0; i < OTA_ROWS; i++) {
    const otaRow_t &row   = firmwareView.row[i];
    const otaRow_t &shown = firmwareShown.row[i];
    const bool      used  = (i < firmwareView.count);

    if (used ? (strcmp(row.name, shown.name) || strcmp(row.status, shown.status) || (row.colour != shown.colour) ||
                (i >= firmwareShown.count))
             : (i < firmwareShown.count)) {
      firmware_text(used ? row.name   : "", TFT_WHITE,  PAGE_FW_NAME_X,   PAGE_FW_ROW_Y(i), PAGE_FW_NAME_W);
      firmware_text(used ? row.status : "", row.colour, PAGE_FW_STATUS_X, PAGE_FW_ROW_Y(i), PAGE_FW_STATUS_W);
    }
  }
  firmwareShown = firmwareView;

  if (firmwareButtonShown != (int8_t)firmwareView.canUpdate) {
    firmwareButtonShown = firmwareView.canUpdate;
    display_draw_button(configFirmwareButtonText, PAGE_FW_UPDATE_X, PAGE_FW_UPDATE_Y,
                        firmwareView.canUpdate ? BUTTON_STATE_INACTIVE : BUTTON_STATE_GREY);
  }

}


// ####################################################################################################
// Check for button touched
// ####################################################################################################

void touch_page_config_firmware(const uint32_t xS, const uint32_t yS) {

  if (firmwareReceiving || touch_tab(xS, yS)) {
    return;
  }

  if (firmwareShown.canUpdate &&
      (xS > PAGE_FW_UPDATE_X) && (xS < (PAGE_FW_UPDATE_X + DISPLAY_BUTTON_WIDTH)) && (yS > PAGE_FW_UPDATE_Y)) {
    firmwareShown.canUpdate = false;
    firmwareUpdateTouched   = true;
  }

}
