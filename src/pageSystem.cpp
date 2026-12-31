// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageSystem.h"
#include "pageDisplayUtilities.h"
#include "touch.h"
#include "pageDisplay.h"
#include "activityLog.h"
#include "power.h"
#include "google.h"
#include "cellular.h"
#include <printHelpers.h>        // https://github.com/RobTillaart/printHelpers
#include <RTClib.h>             // https://github.com/adafruit/RTClib


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_SYSTEM_LINE_Y             DISPLAY_HEADER_LINE_Y
#define PAGE_SYSTEM_ROW_1_Y            PAGE_SYSTEM_LINE_Y  + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_SYSTEM_ROW_2_Y            PAGE_SYSTEM_ROW_1_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_3_Y            PAGE_SYSTEM_ROW_2_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_4_Y            PAGE_SYSTEM_ROW_3_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_5_Y            PAGE_SYSTEM_ROW_4_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_6_Y            PAGE_SYSTEM_ROW_5_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_7_Y            PAGE_SYSTEM_ROW_6_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_8_Y            PAGE_SYSTEM_ROW_7_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_9_Y            PAGE_SYSTEM_ROW_8_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_ROW_A_Y            PAGE_SYSTEM_ROW_9_Y + DISPLAY_LINE_INTERVAL
#define PAGE_SYSTEM_COL_1_X            0
#define PAGE_SYSTEM_COL_1_X1           PAGE_SYSTEM_COL_1_X + 1
#define PAGE_SYSTEM_COL_2_X            120
#define PAGE_SYSTEM_COL_3_X            (DISPLAY_LCD_WIDTH / 2) + 5
#define PAGE_SYSTEM_COL_4_X            PAGE_SYSTEM_COL_3_X + 120

#define BUTTON_SYSTEM_RELAY_X          DISPLAY_LCD_WIDTH  - 2*DISPLAY_BUTTON_WIDTH  - DISPLAY_BUTTON_SPACING
#define BUTTON_SYSTEM_RELAY_Y          DISPLAY_LCD_HEIGHT -   DISPLAY_BUTTON_HEIGHT

#define PAGE_SYSTEM_COL_1_WIDTH        ((DISPLAY_LCD_WIDTH / 2) - 10) / 2
#define PAGE_SYSTEM_COL_2_WIDTH        PAGE_SYSTEM_COL_1_WIDTH
#define PAGE_SYSTEM_COL_3_WIDTH        PAGE_SYSTEM_COL_1_WIDTH
#define PAGE_SYSTEM_COL_4_WIDTH        PAGE_SYSTEM_COL_1_WIDTH

#define PAGE_SYSTEM_SPLIT_LINE_START_X (DISPLAY_LCD_WIDTH/2)
#define PAGE_SYSTEM_SPLIT_LINE_START_Y PAGE_SYSTEM_LINE_Y + 5
#define PAGE_SYSTEM_SPLIT_LINE_END_X   PAGE_SYSTEM_SPLIT_LINE_START_X
#define PAGE_SYSTEM_SPLIT_LINE_END_Y   DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT - 5


// ####################################################################################################
// Constants
// ####################################################################################################

const char  systemTab1Text[]        = "One";
const char  systemTab2Text[]        = "Two";
const char  systemTab3Text[]        = "Three";
const char  pageSystemHeaderText[]  = "System";
const char  buttonRelayText[]       = "Relay";
const char  buttonBuzzerText[]      = "Buzzer";
const char *gpioHlState[]           = {"Low", "High"};
const char *gpioOcState[]           = {"Open", "Closed"};
const char *gpioOfState[]           = {"Off", "On"};
const char  buttonSystemResetText[] = "Reset";
const char *connDisState[]          = {"Disconnected", "Connected"};
const char *buzzerModeLabel[]    = { "Off", "Solid", "Pulse" };
const char *relayModeLabel[]     = { "Off", "Solid", "Pulse" };
const char *buzzerTriggerLabel[] = { "Fire", "Power" };
const char *relayTriggerLabel[]  = { "Fire", "Power" };


// ####################################################################################################
// Global Variables
// ####################################################################################################

static UBaseType_t activityLogQueueSizePrevDisplay;
static uint32_t    taskHeapMinActivityLogPrevDisplay;
static uint32_t    taskHeapMinDisplayPrevDisplay;
static uint32_t    taskHeapMinRtcUpdatePrevDisplay;
static uint32_t    taskHeapMinLoggerPrevDisplay;
static uint32_t    taskHeapMinUdpSendPrevDisplay;
static uint32_t    taskHeapMinHousePrevDisplay;
static uint32_t    taskHeapMinTscPrevDisplay;
static uint32_t    psramFreePrevDisplay;
static uint32_t    psramLargestFreePrevDisplay;
static uint32_t    psramMinFreePrevDisplay;
static bool        googleReadyDisplayed;
static char        lastBootDttmGmtPrevDisplay[DTTM_STR_SIZE];
static bool        buttonSystemRelayActive;
static bool        buttonSystemResetActive;
static bool        buttonSystemBuzzerActive;
static bool        dstSyncPrevDisplay;
static uint8_t     backlitePrevDisplay;
static uint8_t     displayBackliteMinimumDisplayed;
static uint16_t    tzSwAdcPrevDisplay;
static uint8_t     txIdxPrevDisplay;
static uint8_t     txIdxMasterPrevDisplay;
static bool        relayActivePrevDisplay;
static bool        rtcNotValidDisplay;
static bool        lastBootDisplay;
static bool        lastPsramDisplay;
static bool        lastActQDisplay;
static bool        systemBuzzerOnPrevDisplay;
static char        rtcDatePrevDisplay[DTTM_STR_SIZE];
static char        rtcTimePrevDisplay[DTTM_STR_SIZE];
static char        deviceUptimePrevDisplay[DTTM_STR_SIZE];
static char        rtcLastUpdTimePrevDisplay[DTTM_STR_SIZE];
static char        voltage3vPrevDisplay[FORMATTED_VALUE_LEN];
static char        voltage3vBatteryPrevDisplay[FORMATTED_VALUE_LEN];
static uint32_t    heapLargestFreePrevDisplay;
static uint32_t    heapMinFreePrevDisplay;
static uint32_t    loopMinHeapPrevDisplay;
static uint32_t    heapFreePrevDisplay;
static tzSync_t    tzSyncPrevDisplay;
static uint16_t    displayTimeoutDisplayed;
static relayTrigger_t  relayTriggerDisplayed;
static buzzerMode_t    buzzerModeDisplayed;
static buzzerTrigger_t buzzerTriggerDisplayed;
static relayMode_t     relayModeDisplayed;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_system_tab_one(const bool newPage, const bool newTab);
void display_page_system_tab_two(const bool newPage, const bool newTab);
void display_page_system_tab_three(const bool newPage, const bool newTab);
void button_pressed_system_relay(void);
void button_pressed_system_buzzer(void);


// ####################################################################################################
// Display Page System
// ####################################################################################################

void display_page_system(const bool newPage) {

  bool newTab;
  bool newPageLocal;

  newPageLocal = newPage;
  displayItem.setTextDatum(TL_DATUM);

  if (newPage) {
    displayPageTab     = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev = displayPageTab;
    newTab             = false;
  }

  // Special case of returning from tab three and needing to redraw page
  if (!newPageLocal && (displayPageTab != DISPLAY_PAGE_TAB_THREE) &&
      (displayPageTabPrev == DISPLAY_PAGE_TAB_THREE)) {
    tft.fillScreen(TFT_BLACK);
    forceClockDisplay = true;
    newPageLocal      = true;
  }

  if (newPageLocal) {

    display_draw_header(pageSystemHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(systemTab1Text,systemTab2Text,systemTab3Text,TABS_TWO_BUTTON);

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    // Vertical line for two columns of data
    tft.drawLine(PAGE_SYSTEM_SPLIT_LINE_START_X, PAGE_SYSTEM_SPLIT_LINE_START_Y,
                 PAGE_SYSTEM_SPLIT_LINE_END_X,  PAGE_SYSTEM_SPLIT_LINE_END_Y, TFT_WHITE);

  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  // Erase centre of screen if switching tabs
  if (displayPageTab != displayPageTabPrev) {
    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    tft.drawLine(PAGE_SYSTEM_SPLIT_LINE_START_X, PAGE_SYSTEM_SPLIT_LINE_START_Y,
                 PAGE_SYSTEM_SPLIT_LINE_END_X,  PAGE_SYSTEM_SPLIT_LINE_END_Y, TFT_WHITE);
    newTab  = true;
  }

  if (newPageLocal || newTab) {
    tab_select_render();
  }

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_system_tab_one(newPageLocal, newTab);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_system_tab_two(newPageLocal, newTab);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_system_tab_three(newPageLocal, newTab);
      break;
  }

}


// ####################################################################################################
// Display Page System Tab One
// ####################################################################################################

void display_page_system_tab_one(const bool newPage, const bool newTab) {

  char        valueFormatted[FORMATTED_VALUE_LEN];
  uint32_t    tempValue;
  int64_t     upTimeSeconds;
  int         upTimeDays;
  int         upTimeHours;
  int         upTimeMinutes;
  int         upTimeSecondsOnly;
  UBaseType_t tempQ;
  Timezone*   timeZonePtr;
  time_t      lastBootDttmLocal;
  char        buffer[DTTM_STR_SIZE];
  char        buffer2[DTTM_STR_SIZE];
  tm          *timeInfo;

  if (newPage || newTab) {

    tft.setFreeFont(DISPLAY_FONT);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("Free Heap:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Ctg Heap:",    PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString("Min Heap:",    PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString("Free PSRAM:",  PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString("Ctg PSRAM:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_5_Y);
    tft.drawString("Min PSRAM:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_6_Y);
    tft.drawString("Uptime:",      PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_7_Y);
    tft.drawString("Last Boot:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_8_Y);
    tft.drawString("Last Boot:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_9_Y);
    tft.drawString("Act Log Q:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_A_Y);

    tft.drawString("3.3V Bus:",    PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Battery:",     PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString("Buzzer:",      PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString("Google:",      PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString("Victron:",     PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_5_Y);
    tft.drawString("Peplink:",     PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_6_Y);
    tft.drawString("Buzzer Mode:", PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_7_Y);
    tft.drawString("Buzzer Trig:", PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_8_Y);
    tft.drawString("Relay Mode:",  PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_9_Y);
    tft.drawString("Relay Trig:",  PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_A_Y);

    if (clockMode == CLOCK_SLAVE) {
      tft.drawString("N/A", PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_7_Y);
      tft.drawString("N/A", PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
    }

    display_draw_button(buttonBuzzerText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_INACTIVE);

    lastBootDisplay          = false;
    lastActQDisplay          = false;
    lastPsramDisplay         = false;
    buttonSystemBuzzerActive = false;
      buttonSystemResetActive     = false;

    ads_read_clock_battery();  // Read battery voltage once

  }

  ads_read_bus_voltages();

  // Buzzer button activity
  if (buttonSystemBuzzerActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(buttonBuzzerText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      if (displayPage == DISPLAY_PAGE_SYSTEM) {
        display_draw_button(buttonBuzzerText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_INACTIVE);
      }
      buttonSystemBuzzerActive = false;
    }
  }

  // Column Two

  // 3.3V voltage measurement
  if (adsInstalled) {
    memset(valueFormatted, 0x20, FORMATTED_VALUE_LEN);
    snprintf(valueFormatted, sizeof(valueFormatted), "%4.2fV", voltage3v);
    if ((strcmp(valueFormatted, voltage3vPrevDisplay) != 0) || newPage || newTab) {
      memcpy(voltage3vPrevDisplay, valueFormatted, sizeof(valueFormatted));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_1_Y);
    }
  }
  else {
    if ((strcmp(displayValueDash, voltage3vPrevDisplay) != 0) || newPage || newTab) {
      memset(voltage3vPrevDisplay, 0x20, sizeof(voltage3vPrevDisplay));
      memcpy(voltage3vPrevDisplay, displayValueDash, sizeof(displayValueDash));
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_1_Y);
    }
  }

  // 3.3V Battery voltage measurement
  if (adsInstalled) {
    memset(valueFormatted, 0x20, FORMATTED_VALUE_LEN);
    snprintf(valueFormatted, sizeof(valueFormatted), "%4.2fV", voltage3vBattery);
    if ((strcmp(valueFormatted, voltage3vBatteryPrevDisplay) != 0) || newPage || newTab) {
      memcpy(voltage3vBatteryPrevDisplay, valueFormatted, sizeof(valueFormatted));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      if (clockBatteryLow) {
        displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
      }
      else {
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      }
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_2_Y);
    }
  }
  else {
    if ((strcmp(displayValueDash, voltage3vBatteryPrevDisplay) != 0) || newPage || newTab) {
      memset(voltage3vBatteryPrevDisplay, 0x20, sizeof(voltage3vBatteryPrevDisplay));
      memcpy(voltage3vBatteryPrevDisplay, displayValueDash, sizeof(displayValueDash));
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_2_Y);
    }
  }

  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    if ((buzzerOn != systemBuzzerOnPrevDisplay) || newPage || newTab) {
      systemBuzzerOnPrevDisplay = buzzerOn;
      displayItem.fillSprite(0);
      snprintf(buffer, sizeof(buffer), "%s", gpioOfState[buzzerOn]);
      displayItem.drawString(buffer, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_3_Y);
    }
    xSemaphoreGive(buzzerMutex);
  }

  if ((googleReady != googleReadyDisplayed) || newPage || newTab) {
    googleReadyDisplayed = googleReady;
    displayItem.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", connDisState[googleReady]);
    displayItem.drawString(buffer, 0, 0);
    if (googleReady) {
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
    }
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_4_Y);
  }

  if ((powerCtx.active != powerDisplay.active) || newPage || newTab) {
    powerDisplay.active = powerCtx.active;
    displayItem.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", connDisState[powerDisplay.active]);
    displayItem.drawString(buffer, 0, 0);
    if (powerDisplay.active) {
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
    }
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_5_Y);
  }

  if ((peplinkCtx.active != peplinkDisplay.active) || newPage || newTab) {
    peplinkDisplay.active = peplinkCtx.active;
    displayItem.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", connDisState[peplinkDisplay.active]);
    displayItem.drawString(buffer, 0, 0);
    if (peplinkDisplay.active) {
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
    }
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_6_Y);
  }


  if ((buzzerMode != buzzerModeDisplayed) || newPage || newTab) {
    buzzerModeDisplayed = buzzerMode;
    displayItem.fillSprite(0);
    displayItem.drawString(buzzerModeLabel[buzzerMode], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_7_Y);
  }

  if ((buzzerTrigger != buzzerTriggerDisplayed) || newPage || newTab) {
    buzzerTriggerDisplayed = buzzerTrigger;
    displayItem.fillSprite(0);
    displayItem.drawString(buzzerTriggerLabel[buzzerTrigger], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_8_Y);
  }

  if ((relayMode != relayModeDisplayed) || newPage || newTab) {
    relayModeDisplayed = relayMode;
    displayItem.fillSprite(0);
    displayItem.drawString(relayModeLabel[relayMode], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_9_Y);
  }

  if ((relayTrigger != relayTriggerDisplayed) || newPage || newTab) {
    relayTriggerDisplayed = relayTrigger;
    displayItem.fillSprite(0);
    displayItem.drawString(relayTriggerLabel[relayTrigger], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_A_Y);
  }


  // Column One

  tempValue = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  if ((tempValue != heapFreePrevDisplay) || newPage || newTab) {
    heapFreePrevDisplay = tempValue;
    snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_1_Y);
  }

  tempValue = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if ((tempValue != heapLargestFreePrevDisplay)  || newPage || newTab) {
    heapLargestFreePrevDisplay = tempValue;
    snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_2_Y);
  }

  tempValue = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  if ((tempValue != heapMinFreePrevDisplay) || newPage || newTab) {
    heapMinFreePrevDisplay = tempValue;
    snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_3_Y);
  }

  if (psramInstalled) {

    tempValue = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    if ((tempValue != psramFreePrevDisplay) || newPage || newTab) {
      psramFreePrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_4_Y);
    }

    tempValue = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
    if ((tempValue != psramLargestFreePrevDisplay)  || newPage || newTab) {
      psramLargestFreePrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_5_Y);
    }

    tempValue = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM);
    if ((tempValue != psramMinFreePrevDisplay) || newPage || newTab) {
      psramMinFreePrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_6_Y);
    }
  }
  else {
    if (!lastPsramDisplay) {
      lastPsramDisplay = true;
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_4_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_5_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_6_Y);
    }

  }

  upTimeSeconds     = millis() / 1000;
  upTimeMinutes     = int((upTimeSeconds / 60) % 60);
  upTimeHours       = int((upTimeSeconds / (60 * 60)) % 60);
  upTimeDays        = int((upTimeSeconds / (60 * 60 * 24)) % 365);
  upTimeSecondsOnly = int(upTimeSeconds % 60);
  snprintf(valueFormatted, sizeof(valueFormatted), "%d:%02d:%02d:%02d", upTimeDays, upTimeHours, upTimeMinutes, upTimeSecondsOnly);
  if ((strcmp(valueFormatted, deviceUptimePrevDisplay) != 0) || newPage || newTab) {
    strncpy(deviceUptimePrevDisplay, valueFormatted, sizeof(deviceUptimePrevDisplay));
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_7_Y);
  }

  if (lastBootDttmValid) {
    // Calculate time in local timezone
    timeZonePtr       = timezones[deviceDttm.tzIdx];
    lastBootDttmLocal = (*timeZonePtr).toLocal(lastBootDttmGmt, &tcr);
    timeInfo          = gmtime(&lastBootDttmLocal);
    strftime(buffer2, sizeof(buffer2), "%Y-%m-%d", timeInfo);
    strftime(buffer, sizeof(buffer), "%H:%M:%S", timeInfo);
    if ((strcmp(buffer, lastBootDttmGmtPrevDisplay) != 0) || newPage || newTab) {
      strncpy(lastBootDttmGmtPrevDisplay, buffer, sizeof(lastBootDttmGmtPrevDisplay));
      displayItem.fillSprite(0);
      displayItem.drawString(buffer2, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
      displayItem.fillSprite(0);
      displayItem.drawString(buffer, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_9_Y);
    }
  }
  else {
    if (!lastBootDisplay) {
      lastBootDisplay = true;
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_9_Y);
    }
  }

  if (clockMode == CLOCK_MASTER) {
    tempQ = uxQueueMessagesWaiting(activityLogQueue);
    if ((tempQ != activityLogQueueSizePrevDisplay) || newPage || newTab) {
      activityLogQueueSizePrevDisplay = tempQ;
      snprintf(valueFormatted, sizeof(valueFormatted), "%u", tempQ);
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_A_Y);
    }
  }
  else {
    if (!lastActQDisplay) {
      lastActQDisplay = true;
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_A_Y);
    }
  }

}


// ####################################################################################################
// Display Page System Tab Two
// ####################################################################################################

void display_page_system_tab_two(const bool newPage, const bool newTab) {

  DateTime dateTimeGmt;
  time_t   timeGmt;
  tm       *timeInfo;
  char     buffer[DTTM_STR_SIZE];
  char     buffer2[DTTM_STR_SIZE];

  if (newPage || newTab) {
    display_draw_button(buttonRelayText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_INACTIVE);
    buttonSystemRelayActive = false;
  }

  // Relay button activity
  if (buttonSystemRelayActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(buttonRelayText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      if (displayPage == DISPLAY_PAGE_SYSTEM) {
        display_draw_button(buttonRelayText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_INACTIVE);
      }
      buttonSystemRelayActive = false;
    }
  }

  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(TL_DATUM);

  // Static headers and values
  if (newPage || newTab) {

    tft.drawString("Location:",       PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Clock Mode:",     PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString("Device Mode:",    PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString("RTC Installed:",  PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString("RTC Valid:",      PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_5_Y);
    tft.drawString("RTC Date:",       PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_6_Y);
    tft.drawString("RTC Time:",       PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_7_Y);
    if (clockMode == CLOCK_MASTER) {
      tft.drawString("NTP Update:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_8_Y);
      tft.drawString("NTP Update:",   PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_9_Y);
    }
    else {
      tft.drawString("Last Update:",  PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_8_Y);
      tft.drawString("Last Update:",  PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_9_Y);
    }
    tft.drawString("DST Sync:",       PAGE_SYSTEM_COL_1_X, PAGE_SYSTEM_ROW_A_Y);

    tft.drawString("TZ Sync:",        PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Timezone:",       PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString("TZ Master:",      PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString("TZ Sw ADC:",      PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString("Backlite:",       PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_5_Y);
    tft.drawString("Relay:",          PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_6_Y);

    tft.drawString(locationName[deviceLocation], PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString(clockModeName[clockMode],     PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString(deviceModeName[deviceMode],   PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString(boolText[rtcInstalled],       PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString(boolText[rtcValid],           PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_5_Y);

    if (clockMode == CLOCK_MASTER) {
      tft.drawString("N/A", PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_3_Y);
    }

    if (!tzSwitchInstalled) {
      tft.drawString("N/A", PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_4_Y);
    }

    rtcNotValidDisplay = false;

  }

  // Column One

  if (rtcValid) {
    dateTimeGmt = rtcEsp.getEpoch();
    timeGmt     = dateTimeGmt.unixtime();
    timeInfo    = gmtime(&timeGmt);

    strftime(buffer, sizeof(buffer), "%Y-%m-%d", timeInfo);
    if ((strcmp(buffer, rtcDatePrevDisplay) != 0) || newPage || newTab) {
      strncpy(rtcDatePrevDisplay, buffer, sizeof(rtcDatePrevDisplay));
      displayItem.fillSprite(0);
      displayItem.drawString(buffer, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_6_Y);
    }

    strftime(buffer, sizeof(buffer), "%H:%M:%S", timeInfo);
    if ((strcmp(buffer, rtcTimePrevDisplay) != 0) || newPage || newTab) {
      strncpy(rtcTimePrevDisplay, buffer, sizeof(rtcTimePrevDisplay));
      displayItem.fillSprite(0);
      displayItem.drawString(buffer, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_7_Y);
    }

    if (rtcLastUpdate == 0) {
      displayItem.fillSprite(0);
      displayItem.drawString("N/A", 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_9_Y);
    }
    else {
      timeInfo = gmtime(&rtcLastUpdate);
      strftime(buffer2, sizeof(buffer2), "%Y-%m-%d", timeInfo);
      strftime(buffer, sizeof(buffer), "%H:%M:%S", timeInfo);
      if ((strcmp(buffer, rtcLastUpdTimePrevDisplay) != 0) || newPage || newTab) {
        strncpy(rtcLastUpdTimePrevDisplay, buffer, sizeof(rtcLastUpdTimePrevDisplay));
        displayItem.fillSprite(0);
        displayItem.drawString(buffer2, 0, 0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
        displayItem.fillSprite(0);
        displayItem.drawString(buffer, 0, 0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_9_Y);
      }
    }
  }
  else {
    if (!rtcNotValidDisplay) {
      rtcNotValidDisplay = true;
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_6_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_7_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_9_Y);
    }
  }

  if ((deviceDttm.dstSync != dstSyncPrevDisplay) || newPage || newTab) {
    dstSyncPrevDisplay = deviceDttm.dstSync;
    displayItem.fillSprite(0);
    displayItem.drawString(DST_SYNC_NAMES[deviceDttm.dstSync], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_A_Y);
  }


  // Column Two

  if ((deviceDttm.tzSync != tzSyncPrevDisplay) || newPage || newTab) {
    tzSyncPrevDisplay = deviceDttm.tzSync;
    displayItem.fillSprite(0);
    displayItem.drawString(TZ_SYNC_NAMES[deviceDttm.tzSync], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_1_Y);
  }

  if ((deviceDttm.tzIdx != txIdxPrevDisplay) || newPage || newTab) {
    txIdxPrevDisplay = deviceDttm.tzIdx;
    displayItem.fillSprite(0);
    displayItem.drawString(tzNameShort[deviceDttm.tzIdx], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_2_Y);
  }

  if (clockMode == CLOCK_SLAVE) {
    if ((deviceDttm.tzIdxMaster != txIdxMasterPrevDisplay) || newPage || newTab) {
      txIdxMasterPrevDisplay = deviceDttm.tzIdxMaster;
      displayItem.fillSprite(0);
      displayItem.drawString(tzNameShort[deviceDttm.tzIdx], 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_3_Y);
    }
  }

  if (clockMode == CLOCK_MASTER) {
    if ((clockSwTzAdc != tzSwAdcPrevDisplay) || newPage || newTab) {
      tzSwAdcPrevDisplay = clockSwTzAdc;
      displayItem.fillSprite(TFT_BLACK);
      snprintf(buffer, sizeof(buffer), "%4d", clockSwTzAdc);
      displayItem.drawString(buffer, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_4_Y);
    }
  }

  if ((displayBacklite != backlitePrevDisplay)  || newPage || newTab) {
    backlitePrevDisplay = displayBacklite;
    displayItem.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%3d", displayBacklite);
    displayItem.drawString(buffer, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_5_Y);
  }

  if ((relayActive != relayActivePrevDisplay) || newPage || newTab) {
    relayActivePrevDisplay = relayActive;
    displayItem.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%s", gpioOcState[relayActive]);
    displayItem.drawString(buffer, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_6_Y);
  }

}


// ####################################################################################################
// Display Page System Tab Three
// ####################################################################################################

void display_page_system_tab_three(const bool newPage, const bool newTab) {

  uint32_t tempValue;
  char     valueFormatted[FORMATTED_VALUE_LEN];

  if (newPage || newTab) {
    tft.drawRect(0, 0, DISPLAY_LCD_WIDTH, DISPLAY_LCD_HEIGHT, TFT_GREEN);
    tft.drawLine(239, 0, 239, 320, TFT_GREEN);
    tft.drawLine(240, 0, 240, 320, TFT_GREEN);
    tft.drawLine(0, 159, 479, 159, TFT_GREEN);
    tft.drawLine(0, 160, 479, 160, TFT_GREEN);

    display_draw_button(buttonSystemResetText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_INACTIVE);

    tft.drawString("ALog MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Disp MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_2_Y);
    tft.drawString("Logg MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_3_Y);
    tft.drawString("RtcU MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_4_Y);
    tft.drawString("House MiHp:",   PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_5_Y);
    tft.drawString("UdpS MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_6_Y);
    tft.drawString("TchS MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_7_Y);
    tft.drawString("Loop MiHp:",    PAGE_SYSTEM_COL_1_X1, PAGE_SYSTEM_ROW_8_Y);

    tft.drawString("Backlite Min:", PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_1_Y);
    tft.drawString("Disp Timeout:", PAGE_SYSTEM_COL_3_X, PAGE_SYSTEM_ROW_2_Y);

  }

  // Reset button activity
  if (buttonSystemResetActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(buttonSystemResetText,BUTTON_SYSTEM_RELAY_X,BUTTON_SYSTEM_RELAY_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      ESP.restart();
    }
  }

  if (activityLogTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(activityLogTaskHndl);
    if ((tempValue != taskHeapMinActivityLogPrevDisplay) || newPage || newTab) {
      taskHeapMinActivityLogPrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_1_Y);
    }
  }

  if (displayPageTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(displayPageTaskHndl);
    if ((tempValue != taskHeapMinDisplayPrevDisplay) || newPage || newTab) {
      taskHeapMinDisplayPrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_2_Y);
    }
  }

  if (loggerTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(loggerTaskHndl);
    if ((tempValue != taskHeapMinLoggerPrevDisplay) || newPage || newTab) {
      taskHeapMinLoggerPrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_3_Y);
    }
  }

  if (rtcUpdateTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(rtcUpdateTaskHndl);
    if ((tempValue != taskHeapMinRtcUpdatePrevDisplay) || newPage || newTab) {
      taskHeapMinRtcUpdatePrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_4_Y);
    }
  }

  if (houseTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(houseTaskHndl);
    if ((tempValue != taskHeapMinHousePrevDisplay) || newPage || newTab) {
      taskHeapMinHousePrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_5_Y);
    }
  }

  if (brignet::taskHandle()) {
    tempValue = uxTaskGetStackHighWaterMark(brignet::taskHandle());
    if ((tempValue != taskHeapMinUdpSendPrevDisplay) || newPage || newTab) {
      taskHeapMinUdpSendPrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_6_Y);
    }
  }

  if (tscTaskCreated) {
    tempValue = uxTaskGetStackHighWaterMark(tscTaskHndl);
    if ((tempValue != taskHeapMinTscPrevDisplay) || newPage || newTab) {
      taskHeapMinTscPrevDisplay = tempValue;
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(tempValue));
      displayItem.fillSprite(0);
      displayItem.drawString(valueFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_7_Y);
    }
  }

  if ((loopMinHeap != loopMinHeapPrevDisplay) || newPage || newTab) {
    loopMinHeapPrevDisplay = loopMinHeap;
    snprintf(valueFormatted, sizeof(valueFormatted), "%s", csi(loopMinHeap));
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_2_X, PAGE_SYSTEM_ROW_8_Y);
  }


  // Column Two

  if ((displayBackliteMinimum != displayBackliteMinimumDisplayed) || newPage || newTab) {
    displayBackliteMinimumDisplayed = displayBackliteMinimum;
    snprintf(valueFormatted, sizeof(valueFormatted), "%u", displayBackliteMinimum);
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_1_Y);
  }

  if ((displayTimeout != displayTimeoutDisplayed) || newPage || newTab) {
    displayTimeoutDisplayed = displayTimeout;
    snprintf(valueFormatted, sizeof(valueFormatted), "%u", displayTimeout);
    displayItem.fillSprite(0);
    displayItem.drawString(valueFormatted, 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_SYSTEM_COL_4_X, PAGE_SYSTEM_ROW_2_Y);
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_SYSTEM
// ####################################################################################################

void touch_page_system(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  switch (displayPageTab) {

    case DISPLAY_PAGE_TAB_ONE:
      // Buzzer button
      if ((xS > BUTTON_SYSTEM_RELAY_X) && (xS < (BUTTON_SYSTEM_RELAY_X + DISPLAY_BUTTON_WIDTH)) &&
          (yS > BUTTON_SYSTEM_RELAY_Y) && (yS < (BUTTON_SYSTEM_RELAY_Y + DISPLAY_BUTTON_HEIGHT))) {
        message_log(INFO, "...System buzzer button touched");
        buttonMillis             = millis();
        buttonActiveDisplay      = false;
        buttonSystemBuzzerActive = true;
        button_pressed_system_buzzer();
        return;
      }
      break;

    case DISPLAY_PAGE_TAB_TWO:
      // Relay button
      if ((xS > BUTTON_SYSTEM_RELAY_X) && (xS < (BUTTON_SYSTEM_RELAY_X + DISPLAY_BUTTON_WIDTH)) &&
          (yS > BUTTON_SYSTEM_RELAY_Y) && (yS < (BUTTON_SYSTEM_RELAY_Y + DISPLAY_BUTTON_HEIGHT))) {
        message_log(INFO, "...System relay button touched");
        buttonMillis            = millis();
        buttonActiveDisplay     = false;
        buttonSystemRelayActive = true;
        button_pressed_system_relay();
        return;
      }
      break;

    case DISPLAY_PAGE_TAB_THREE:
      // Reset button
      if ((xS > BUTTON_SYSTEM_RELAY_X) && (xS < (BUTTON_SYSTEM_RELAY_X + DISPLAY_BUTTON_WIDTH)) &&
          (yS > BUTTON_SYSTEM_RELAY_Y) && (yS < (BUTTON_SYSTEM_RELAY_Y + DISPLAY_BUTTON_HEIGHT))) {
        message_log(INFO, "...System reset button touched");
        buttonMillis            = millis();
        buttonActiveDisplay     = false;
        buttonSystemResetActive = true;
        return;
      }
      break;

  }

}


// ####################################################################################################
// Relay button pressed
// ####################################################################################################

void button_pressed_system_relay(void) {

  if (relayActive) {
    digitalWrite(RELAY_GPIO, LOW);
    relayActive = false;
  }
  else {


    digitalWrite(RELAY_GPIO, HIGH);
    relayActive = true;
  }

}


// ####################################################################################################
// Buzzer button pressed
// ####################################################################################################

void button_pressed_system_buzzer(void) {

  if (buzzerOn) {
    buzzer_off();
  }
  else {
    buzzer_on();
  }

}
