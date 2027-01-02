// ####################################################################################################
// Header Includes
// ####################################################################################################

#include "pageReport.h"
#include "pageConfigFirmware.h"
#include <Arduino.h>
#include <Wire.h>
#include "touch.h"
#include "TSC2013Touch.h"
#include "pageDisplay.h"
#include "pageCellular.h"
#include "pageClimate.h"
#include "pageClock.h"
#include "pageConfig.h"
#include "pageConfigDisplay.h"
#include "pageConfigEngine.h"
#include "pageDisplay.h"
#include "pageEngine.h"
#include "pageFire.h"
#include "pageMenu.h"
#include "pagePower.h"
#include "pageSystem.h"
#include "pageWifiSap.h"
#include "pageWifiSta.h"
#include "pageWifiSelect.h"
#include "pageWifiPassword.h"
#include "pageLog.h"


// ####################################################################################################
// Constants
// ####################################################################################################

#define TSC_TASK_PRIORITY 5
#define TOUCH_IRQ_GPIO    34
#define TOUCH_RESET_GPIO  14

typedef enum {
    SHORT_PRESS,
    LONG_PRESS
} touchType_t;

typedef struct {
    touchType_t type;
    int16_t     x;
    int16_t     y;
} touchMsg_t;


// ####################################################################################################
// Global Variables
// ####################################################################################################

SemaphoreHandle_t touchSemaphore;
QueueHandle_t     touchQueue;
TaskHandle_t      tscTaskHndl;
bool              tscTaskCreated;
bool              tscInstalled;
TSC2013Touch      touchTsc2013;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void tsc_task   (void * parameter);
void shortTouch (int16_t x, int16_t y);
void longTouch  (int16_t x, int16_t y);
void tsc_process(const int16_t xS, const int16_t yS);
void drawTarget (int16_t x, int16_t y, uint8_t i, uint8_t total);


// ####################################################################################################
// Create task to read touch screen
// ####################################################################################################

void tsc_configure() {

  char                 logBuf[LOG_BUF_LEN];
  BaseType_t           xRc;
  TSC2013Touch::Config touchTsc2013Config;

  message_log(INFO, "Configuring task to read touch screen...");

  touchQueue = xQueueCreate(10, sizeof(touchMsg_t));

  if (touchQueue == NULL) {
    message_log(WARN, "Failed to create touch screen queue!");
    return;
  }

  message_log(INFO, "...Successfully created queue to read touch screen");

  // Task to read touch screen
  xRc = xTaskCreatePinnedToCore(
          tsc_task,
          "TSCReadTask",
          5000,
          NULL,
          TSC_TASK_PRIORITY,
          &tscTaskHndl,
          1);

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "...Failed to create task to read touch screen: %d", xRc);
    message_log(INFO, logBuf);
    return;
  }

  touchTsc2013Config.irqPin   = TOUCH_IRQ_GPIO;
  touchTsc2013Config.resetPin = TOUCH_RESET_GPIO;
  touchTsc2013Config.i2cMutex = i2cMutex;
  
  touchTsc2013.onPress(shortTouch);
  touchTsc2013.onLongPress(longTouch);

  if (!touchTsc2013.begin(touchTsc2013Config)) {
    message_log(INFO,"TSC2013 not found: check wiring and address");
    return;
  } 

  tscTaskCreated = true;

  message_log(INFO, "...Successfully configured touch screen");

}


// ####################################################################################################
// Calibrate touch screen
// ####################################################################################################

void tsc_calibrate(void){

  bool ok;

  message_log(INFO,"Calibrating touch screen...");

  ok = touchTsc2013.calibrate(drawTarget);

  if (!ok) {
    message_log(ERROR,"Touch screen calibration failed");
    return;
  }
    
  message_log(INFO,"...Touch screen calibration complete");

}


// ####################################################################################################
// Display Page Touch Calibrate
// ####################################################################################################

void drawTarget(int16_t x, int16_t y, uint8_t i, uint8_t total) {
  tft.fillScreen(TFT_BLACK);
  tft.drawFastHLine(x - 12, y, 25, TFT_WHITE);
  tft.drawFastVLine(x, y - 12, 25, TFT_WHITE);
  tft.drawCircle(x, y, 6, TFT_RED);
  tft.setCursor(150, 100);
  tft.setFreeFont(DISPLAY_FONT);
  tft.printf("Touch the cross %u/%u", i + 1, total);
}


// ####################################################################################################
// Touch screen read task
// ####################################################################################################

void tsc_task(void * parameter) {

  touchMsg_t msg;

  for (;;) {

    if (xQueueReceive(touchQueue, &msg, portMAX_DELAY)) {

      switch (msg.type) {
        case SHORT_PRESS:
          //printf("Short press detected at (%d, %d)\n", msg.x, msg.y);
          //message_log(INFO,"TSC process triggered");
          tsc_process(msg.x, msg.y);
          break;

        case LONG_PRESS:
          // A lingering key press must not abandon a password being typed
          if (displayPage == DISPLAY_PAGE_WIFI_PASSWORD) {
            break;
          }
          //message_log(INFO,"Long press detected");
          displayPage = DISPLAY_PAGE_SYSTEM;
          break;
      }

    }

  }

}


// ####################################################################################################
// Process short touch
// ####################################################################################################

void shortTouch(int16_t x, int16_t y) {

  touchMsg_t msg;
    
  msg.type = SHORT_PRESS;
  msg.x    = x;
  msg.y    = y;
 
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;

  xQueueSendFromISR(touchQueue, &msg, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

}


// ####################################################################################################
// Process long touch
// ####################################################################################################

void longTouch(int16_t x, int16_t y) {

  touchMsg_t msg;
    
  msg.type = LONG_PRESS;

  BaseType_t xHigherPriorityTaskWoken = pdFALSE;

  xQueueSendFromISR(touchQueue, &msg, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

}


// ####################################################################################################
// Check if button was touched
// ####################################################################################################

void tsc_process(const int16_t xS, const int16_t yS) {

  // Do not time out while a Wi-Fi or log page is in use
  if (((displayPage == DISPLAY_PAGE_WIFI_SELECT) || (displayPage == DISPLAY_PAGE_WIFI_PASSWORD) || (displayPage == DISPLAY_PAGE_LOG) ||
       (displayPage == DISPLAY_PAGE_GOOGLE) || (displayPage == DISPLAY_PAGE_VICTRON) || (displayPage == DISPLAY_PAGE_CONFIG_FIRMWARE)) &&
      xTimerIsTimerActive(displayPageTimeoutTimer)) {
    xTimerReset(displayPageTimeoutTimer, 0);
  }

  // Light up screen if turned down too low
  if (displayBacklite == 0) {
    displayBacklite = LCD_BACKLITE_MAXIMUM;
    ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);
    message_log(INFO, "...Woke up screen, staying on same page");
    return;
  }

  // Menu button; valid on all pages; always bottom right corner
  if ((xS > DISPLAY_BUTTON_MENU_X) && (yS > DISPLAY_BUTTON_MENU_Y)) {
    message_log(INFO, "...menu button touched");
    buttonActiveDisplay = false;
    buttonMenuActive    = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_MENU;
    return;
  }

  switch (displayPage) {

    case DISPLAY_PAGE_CELLULAR:
      touch_page_cellular(xS,yS);
      break;
    case DISPLAY_PAGE_CLIMATE:
      touch_page_climate(xS,yS);
      break;
    case DISPLAY_PAGE_CLOCK:
      touch_page_clock(xS,yS);
      break;
    case DISPLAY_PAGE_LOG:
      touch_page_log(xS,yS);
      break;
    case DISPLAY_PAGE_CONFIG_FIRMWARE:
      touch_page_config_firmware(xS,yS);
      break;
    case DISPLAY_PAGE_GOOGLE:
    case DISPLAY_PAGE_VICTRON:
      touch_page_report(xS,yS);
      break;
    case DISPLAY_PAGE_CONFIG:
      touch_page_config(xS,yS);
      break;
    case DISPLAY_PAGE_CONFIG_DISPLAY:
      touch_page_config_display(xS,yS);
      break;
    case DISPLAY_PAGE_CONFIG_ENGINE:
      touch_page_config_engine(xS,yS);
      break;
    case DISPLAY_PAGE_CONFIG_FIRE:
      touch_page_config_fire(xS,yS);
      break;
    case DISPLAY_PAGE_ENGINE:
      touch_page_engine(xS,yS);
      break;
    case DISPLAY_PAGE_FIRE:
      touch_page_fire(xS,yS);
      break;
    case DISPLAY_PAGE_MENU:
      touch_page_menu(xS,yS);
      break;
    case DISPLAY_PAGE_POWER:
      touch_page_power(xS,yS);
      break;
    case DISPLAY_PAGE_SYSTEM:
      touch_page_system(xS,yS);
      break;
    case DISPLAY_PAGE_WIFI_SAP:
      touch_page_wifi_sap(xS,yS);
      break;
    case DISPLAY_PAGE_WIFI_SELECT:
      touch_page_wifi_select(xS,yS);
      break;
    case DISPLAY_PAGE_WIFI_PASSWORD:
      touch_page_wifi_password(xS,yS);
      break;
    case DISPLAY_PAGE_WIFI_STATION:
      touch_page_wifi_station(xS,yS);
      break;
    case DISPLAY_PAGE_NONE:
    case DISPLAY_PAGE_COUNT:
    case DISPLAY_PAGE_CONFIG_TOUCH:
      break;

  }

}


// ####################################################################################################
// Check for button touched - Tab Selection
// ####################################################################################################

bool touch_tab(const uint32_t xS,const uint32_t yS) {

  // Tab switching buttons
  if ((xS > DISPLAY_TAB_1_START_X) && (xS < (DISPLAY_TAB_1_END_X)) &&
      (yS > DISPLAY_TAB_1_START_Y)) {
    message_log(INFO, "...Tab 1 touched");
    displayPageTab = DISPLAY_PAGE_TAB_ONE;
    return true;
  }
  if ((xS > DISPLAY_TAB_2_START_X) && (xS < (DISPLAY_TAB_2_END_X)) &&
      (yS > DISPLAY_TAB_2_START_Y)) {
    message_log(INFO, "...Tab 2 touched");
    displayPageTab = DISPLAY_PAGE_TAB_TWO;
    return true;
  }
  if ((xS > DISPLAY_TAB_3_START_X) && (xS < (DISPLAY_TAB_3_END_X)) &&
      (yS > DISPLAY_TAB_3_START_Y)) {
    message_log(INFO, "...Tab 3 touched");
    displayPageTab = DISPLAY_PAGE_TAB_THREE;
    return true;
  }

  return false;

}