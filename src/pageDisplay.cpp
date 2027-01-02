// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "pageDisplay.h"
#include "pageClimate.h"
#include "pageClock.h"
#include "pageConfigDisplay.h"
#include "pageConfigEngine.h"
#include "pageConfigFire.h"
#include "pageConfigTouch.h"
#include "pageConfig.h"
#include "pageEngine.h"
#include "pageFire.h"
#include "pageMenu.h"
#include "pageSystem.h"
#include "pageWifiSap.h"
#include "pageWifiSta.h"
#include "pageReport.h"
#include "pageConfigFirmware.h"
#include "pageLog.h"
#include "pageWifiSelect.h"
#include "pageWifiPassword.h"
#include "pagePower.h"
#include "pageCellular.h"
#include "banner.h"
#include "fire.h"


// ####################################################################################################
// Constants
// ####################################################################################################

#define DISPLAY_PAGE_TASK_PRIORITY  4
#define DISPLAY_TASK_INTERVAL_MS    20


// ####################################################################################################
// Global Variables
// ####################################################################################################

TFT_eSprite  displayMenu          = TFT_eSprite(&tft);
TFT_eSprite  displayButton        = TFT_eSprite(&tft);
TFT_eSprite  displayTimeCorner    = TFT_eSprite(&tft);
TFT_eSprite  displayItemShort     = TFT_eSprite(&tft);
TFT_eSprite  displayItem          = TFT_eSprite(&tft);
bool         forceClockDisplay;
bool         displayPageTaskCreated;
TaskHandle_t displayPageTaskHndl;
int          pageDisplayTmHourPrevDisplay;
int          pageDisplayTmMinPrevDisplay;

// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_task (void * parameter);


// ####################################################################################################
// Configure display pages
// ####################################################################################################

void display_page_configure(void) {

  message_log(INFO, "Configuring display page...");

  display_page_climate_configure();
  display_page_wifi_configure();
  banner_configure();

  message_log(INFO, "...Display page configuration complete...");

}


// ####################################################################################################
// Create task to update display on demand
// ####################################################################################################

void display_page_task_create(void) {

  char     logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  message_log(INFO, "Creating task display_page...");

  displayPageTaskCreated = false;

  xRc = xTaskCreatePinnedToCore(
          display_page_task,
          "displayPage",
          5000,
          NULL,
          DISPLAY_PAGE_TASK_PRIORITY,
          &displayPageTaskHndl,
          1);

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "...Failed to create task displayPage: %d", xRc);
    message_log(INFO, logBuf);
    return;
  }

  displayPageTaskCreated = true;

  message_log(INFO, "...Display page task created successfully");

}

// ####################################################################################################
// Task: displayPage (Updates LCD)
// ####################################################################################################

void display_page_task(void * parameter) {

  bool      newPage;
  time_t    timeGmt;
  time_t    timeLocal;
  Timezone *timeZonePtr;
  tm       *timeInfoLocal;
  char      timeBuf[DTTM_STR_SIZE];

  displayTimeCorner.setColorDepth(1);
  displayTimeCorner.createSprite(DISPLAY_TIME_CORNER_WIDTH, DISPLAY_FONT_HEIGHT);
  displayTimeCorner.setTextDatum(MC_DATUM);
  displayTimeCorner.setFreeFont(DISPLAY_FONT_TIME_CORNER);

  displayButton.setColorDepth(1);
  displayButton.createSprite(DISPLAY_BUTTON_WIDTH,DISPLAY_BUTTON_HEIGHT);
  displayButton.setTextDatum(MC_DATUM);
  displayButton.setFreeFont(DISPLAY_FONT);

  displayItem.setColorDepth(1);
  displayItem.createSprite(DISPLAY_VALUE_WIDTH,DISPLAY_FONT_HEIGHT); // 110
  displayItem.setTextDatum(TL_DATUM);
  displayItem.setFreeFont(DISPLAY_FONT);

  displayItemShort.setColorDepth(1);
  displayItemShort.createSprite(DISPLAY_CONFIG_BUTTON_WIDTH,DISPLAY_FONT_HEIGHT); // 110
  displayItemShort.setTextDatum(TL_DATUM);
  displayItemShort.setFreeFont(DISPLAY_FONT);

  displayMenu.setColorDepth(1);
  displayMenu.createSprite(DISPLAY_BUTTON_MENU_WIDTH,DISPLAY_BUTTON_MENU_HEIGHT);
  displayMenu.setTextDatum(MC_DATUM);
  displayMenu.setFreeFont(DISPLAY_FONT);

  for (;;) {

    // Clear screen if page switching
    newPage = false;

    if (displayPagePrev != displayPage) {

      displayPagePrev = displayPage;
      tft.fillScreen(TFT_BLACK);

      buttonMenuActive = false;
      newPage          = true;

    }

    switch (displayPage) {

      case DISPLAY_PAGE_WIFI_SELECT:
        display_page_wifi_select(newPage);
        break;

      case DISPLAY_PAGE_WIFI_PASSWORD:
        display_page_wifi_password(newPage);
        break;

      case DISPLAY_PAGE_WIFI_STATION:
        display_page_wifista(newPage);
        break;

      case DISPLAY_PAGE_FIRE:
        display_page_fire(newPage);
        break;

      case DISPLAY_PAGE_CONFIG_FIRE:
        display_page_config_fire(newPage);
        break;

      case DISPLAY_PAGE_ENGINE:
        display_page_engine(newPage);
        break;

      case DISPLAY_PAGE_CLOCK:
        display_page_clock(newPage);
        break;

      case DISPLAY_PAGE_CONFIG_ENGINE:
        display_page_config_engine(newPage);
        break;

      case DISPLAY_PAGE_LOG:
        display_page_log(newPage);
        break;

      case DISPLAY_PAGE_CONFIG:
        display_page_config(newPage);
        break;

      case DISPLAY_PAGE_CONFIG_FIRMWARE:
        display_page_config_firmware(newPage);
        break;

      case DISPLAY_PAGE_GOOGLE:
        display_page_google(newPage);
        break;

      case DISPLAY_PAGE_VICTRON:
        display_page_victron(newPage);
        break;

      case DISPLAY_PAGE_MENU:
        display_page_menu(newPage);
        break;

      case DISPLAY_PAGE_WIFI_SAP:
        display_page_wifisap(newPage);
        break;

      case DISPLAY_PAGE_SYSTEM:
        display_page_system(newPage);
        break;

      case DISPLAY_PAGE_CLIMATE:
        display_page_climate(newPage);
        break;

      case DISPLAY_PAGE_POWER:
        display_page_power(newPage);
        break;

      case DISPLAY_PAGE_CELLULAR:
        display_page_cellular(newPage);
        break;

      case DISPLAY_PAGE_CONFIG_DISPLAY:
        display_page_config_display(newPage);
        break;

      case DISPLAY_PAGE_CONFIG_TOUCH:
        display_page_config_touch(newPage);
        break;

      case DISPLAY_PAGE_NONE:
        break;
      
      case DISPLAY_PAGE_COUNT:
        break;
        
    }

    // Display time in top right corner if not on main clock page
    if ((displayPage != DISPLAY_PAGE_CLOCK) && deviceDttm.dttmValid) {

      timeGmt  = rtcEsp.getEpoch();

      if (deviceDttm.dstSync == DST_SYNC_AUTO) {
        timeZonePtr = timezones[deviceDttm.tzIdx];
      }
      else {
        if (deviceDttm.dst) {
          timeZonePtr = timezonesDst[deviceDttm.tzIdx];
        }
        else {
          timeZonePtr = timezonesStd[deviceDttm.tzIdx];
        }
      }

      // Calculate time in local timezone includind DST
      timeLocal = (*timeZonePtr).toLocal(timeGmt, &tcr);

      // Parse current date/time
      timeInfoLocal = gmtime(&timeLocal);

      if ((timeInfoLocal->tm_hour != pageDisplayTmHourPrevDisplay) ||
          (timeInfoLocal->tm_min  != pageDisplayTmMinPrevDisplay)  ||
           newPage                                          ||
           forceClockDisplay) {

        forceClockDisplay = false;

        pageDisplayTmHourPrevDisplay = timeInfoLocal->tm_hour;
        pageDisplayTmMinPrevDisplay  = timeInfoLocal->tm_min;

        // Format time
        snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", timeInfoLocal->tm_hour, timeInfoLocal->tm_min);

        displayTimeCorner.fillSprite(0);
        displayTimeCorner.setTextDatum(TC_DATUM);
        displayTimeCorner.drawString(timeBuf, DISPLAY_TIME_CORNER_WIDTH / 2, 0);
        displayTimeCorner.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayTimeCorner.pushSprite(DISPLAY_TIME_CORNER_X, DISPLAY_TIME_CORNER_Y);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(DISPLAY_TASK_INTERVAL_MS));

  }

}
