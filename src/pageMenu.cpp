// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageMenu.h"
#include "pageDisplayUtilities.h"
#include "banner.h"
#include "pageDisplay.h"
#include "power.h"
#include "engine.h"
#include "fire.h"
#include "banner.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_MENU_BUTTON_CLOCK_X         DISPLAY_BUTTON_MENU_1_X
#define PAGE_MENU_BUTTON_CLOCK_Y         DISPLAY_BUTTON_MENU_1_Y
#define PAGE_MENU_BUTTON_WIFI_STATION_X  DISPLAY_BUTTON_MENU_2_X
#define PAGE_MENU_BUTTON_WIFI_STATION_Y  DISPLAY_BUTTON_MENU_2_Y
#define PAGE_MENU_BUTTON_CONFIG_X        DISPLAY_BUTTON_MENU_3_X
#define PAGE_MENU_BUTTON_CONFIG_Y        DISPLAY_BUTTON_MENU_3_Y
#define PAGE_MENU_BUTTON_POWER_X         DISPLAY_BUTTON_MENU_4_X
#define PAGE_MENU_BUTTON_POWER_Y         DISPLAY_BUTTON_MENU_4_Y
#define PAGE_MENU_BUTTON_FIRE_X          DISPLAY_BUTTON_MENU_5_X
#define PAGE_MENU_BUTTON_FIRE_Y          DISPLAY_BUTTON_MENU_5_Y
#define PAGE_MENU_BUTTON_WIFI_SAP_X      DISPLAY_BUTTON_MENU_6_X
#define PAGE_MENU_BUTTON_WIFI_SAP_Y      DISPLAY_BUTTON_MENU_6_Y
#define PAGE_MENU_BUTTON_CELLULAR_X      DISPLAY_BUTTON_MENU_7_X
#define PAGE_MENU_BUTTON_CELLULAR_Y      DISPLAY_BUTTON_MENU_7_Y
#define PAGE_MENU_BUTTON_CLIMATE_X       DISPLAY_BUTTON_MENU_8_X
#define PAGE_MENU_BUTTON_CLIMATE_Y       DISPLAY_BUTTON_MENU_8_Y
#define PAGE_MENU_BUTTON_ENGINE_X        DISPLAY_BUTTON_MENU_9_X
#define PAGE_MENU_BUTTON_ENGINE_Y        DISPLAY_BUTTON_MENU_9_Y

#define PAGE_MENU_BANNER_X               DISPLAY_LCD_WIDTH/2 - BANNER_WIDTH/2
#define PAGE_MENU_BANNER_Y               45

#define PAGE_MENU_BUTTON_HEIGHT          DISPLAY_BUTTON_HEIGHT
#define PAGE_MENU_BUTTON_WIDTH           DISPLAY_BUTTON_WIDTH


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageMenuHeaderText[]      = "St. Lawrence II";
const char buttonMenuClockText[]     = "Clock";
const char buttonMenuConfigText[]    = "Setup";
const char buttonMenuCellularText[]  = "Cellular";
const char buttonMenuFireText[]      = "Fire";
const char buttonMenuWifiSapText1[]  = "Wi-Fi";
const char buttonMenuWifiSapText2[]  = "Access";
const char buttonMenuWifiSapText3[]  = "Point";
const char buttonMenuWifiStaText1[]  = "Wi-Fi";
const char buttonMenuWifiStaText2[]  = "Station";
const char buttonMenuClimateText[]   = "Climate";
const char buttonMenuPowerText[]     = "Power";
const char buttonMenuEngineText1[]   = "Engine";
const char buttonMenuEngineText2[]   = "Generator";


// ####################################################################################################
// Global Variables
// ####################################################################################################

bool buttonMenuClockActive;
bool buttonMenuConfigActive;
bool buttonMenuFireActive;
bool buttonMenuWifiStaActive;
bool buttonMenuCellularActive;
bool buttonMenuWifiSapActive;
bool buttonMenuClimateActive;
bool buttonMenuEngineActive;
bool buttonMenuPowerActive;

static bool fireControllerStatusDisplay;

// ####################################################################################################
// Display Page Menu
// ####################################################################################################

void display_page_menu(const bool newPage) {

  bool forcePageUpdateFire;
  bool forcePageUpdatePower;
  bool forcePageUpdateEngine;
  bool fireStatus;

  if (newPage) {

    bannerState = BANNER_STATE_NONE;

    display_draw_header(pageMenuHeaderText);

    // Clock Button
    display_draw_button_page(buttonMenuClockText,PAGE_MENU_BUTTON_CLOCK_X,PAGE_MENU_BUTTON_CLOCK_Y,BUTTON_STATE_INACTIVE);

    // Wi-Fi Station Button
    display_draw_button2_page(buttonMenuWifiStaText1,buttonMenuWifiStaText2,PAGE_MENU_BUTTON_WIFI_STATION_X,PAGE_MENU_BUTTON_WIFI_STATION_Y,BUTTON_STATE_INACTIVE);

    // Config Button
    display_draw_button_page(buttonMenuConfigText,PAGE_MENU_BUTTON_CONFIG_X,PAGE_MENU_BUTTON_CONFIG_Y,BUTTON_STATE_INACTIVE);

    // Wi-Fi Soft Access Point button
    if (clockMode == CLOCK_MASTER) {
      display_draw_button3_page(buttonMenuWifiSapText1,buttonMenuWifiSapText2,buttonMenuWifiSapText3,
                                PAGE_MENU_BUTTON_WIFI_SAP_X,PAGE_MENU_BUTTON_WIFI_SAP_Y,BUTTON_STATE_INACTIVE);
    }

    // Cellular Button
    display_draw_button_page(buttonMenuCellularText,PAGE_MENU_BUTTON_CELLULAR_X,PAGE_MENU_BUTTON_CELLULAR_Y,BUTTON_STATE_INACTIVE);

    // Climate Button
    display_draw_button_page(buttonMenuClimateText,PAGE_MENU_BUTTON_CLIMATE_X,PAGE_MENU_BUTTON_CLIMATE_Y,BUTTON_STATE_INACTIVE);

    powerDisplay.status  = !powerCtx.active | powerCtx.batteryLowSoCAlarm | powerCtx.batteryLowVoltageAlarm;
    engineDisplay.active = engineCtx.active;

    buttonMenuClockActive    = false;
    buttonMenuConfigActive   = false;
    buttonMenuFireActive     = false;
    buttonMenuWifiSapActive  = false;
    buttonMenuWifiStaActive  = false;
    buttonMenuPowerActive    = false;
    buttonMenuCellularActive = false;
    buttonMenuClimateActive  = false;
    buttonMenuEngineActive   = false;

  }

  // Fire status changed
  forcePageUpdateFire = false;
  fireStatus          = (uint8_t(fireFault)              << 0) |
                        (uint8_t(fireAlarm)              << 1) |
                        (uint8_t(fireSilenceTimerActive) << 2);
  if (fireStatus != fireControllerStatusDisplay) {
    fireControllerStatusDisplay = fireStatus;
    forcePageUpdateFire         = true;
  }

  // Power data active or alarm changed
  forcePageUpdatePower = false;
  powerCtx.status      = (uint8_t(powerCtx.active)                 << 0) |
                         (uint8_t(powerCtx.batteryLowSoCAlarm)     << 1) |
                         (uint8_t(powerCtx.batteryLowVoltageAlarm) << 2);
  if (powerCtx.status != powerDisplay.status) {
    powerDisplay.status  = powerCtx.status;
    forcePageUpdatePower = true;
  }

  // Engine data active changed
  forcePageUpdateEngine = false;
  if (engineCtx.active != engineDisplay.active) {
    engineDisplay.active  = engineCtx.active;
    forcePageUpdateEngine = true;
  }

  // Electrical Power Button; if receiving data from Victron
  if (newPage || forcePageUpdatePower) {
    if (powerCtx.active) {
      if (powerCtx.activeBattery && (powerCtx.batteryLowSoCAlarm || powerCtx.batteryLowVoltageAlarm)) {
        display_draw_button_page(buttonMenuPowerText,PAGE_MENU_BUTTON_POWER_X,PAGE_MENU_BUTTON_POWER_Y,BUTTON_STATE_ORANGE);
      }
      else {
        display_draw_button_page(buttonMenuPowerText,PAGE_MENU_BUTTON_POWER_X,PAGE_MENU_BUTTON_POWER_Y,BUTTON_STATE_INACTIVE);
      }
    }
    else {
      display_draw_button_page(buttonMenuPowerText,PAGE_MENU_BUTTON_POWER_X,PAGE_MENU_BUTTON_POWER_Y,BUTTON_STATE_GREY);
    }
  }

  // Engine Button
  if (newPage || forcePageUpdateEngine) {
    if (engineCtx.active) {
      display_draw_button2_page(buttonMenuEngineText1,buttonMenuEngineText2,PAGE_MENU_BUTTON_ENGINE_X,PAGE_MENU_BUTTON_ENGINE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2_page(buttonMenuEngineText1,buttonMenuEngineText2,PAGE_MENU_BUTTON_ENGINE_X,PAGE_MENU_BUTTON_ENGINE_Y,BUTTON_STATE_GREY);
    }
  }

  // Fire Button
  if ((deviceMode == DEVICE_MODE_FIRE) && (newPage || forcePageUpdateFire)) {
    if (fireFault || fireAlarm) {
      display_draw_button_page(buttonMenuFireText,PAGE_MENU_BUTTON_FIRE_X,PAGE_MENU_BUTTON_FIRE_Y,BUTTON_STATE_RED);
    }
    else if (fireSilenceTimerActive) {
      display_draw_button_page(buttonMenuFireText,PAGE_MENU_BUTTON_FIRE_X,PAGE_MENU_BUTTON_FIRE_Y,BUTTON_STATE_ORANGE);
    }
    else {
      display_draw_button_page(buttonMenuFireText,PAGE_MENU_BUTTON_FIRE_X,PAGE_MENU_BUTTON_FIRE_Y,BUTTON_STATE_INACTIVE);
    }
  }

  if (buttonMenuClockActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuClockText,PAGE_MENU_BUTTON_CLOCK_X,PAGE_MENU_BUTTON_CLOCK_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuConfigActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuConfigText,PAGE_MENU_BUTTON_CONFIG_X,PAGE_MENU_BUTTON_CONFIG_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuCellularActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuCellularText,PAGE_MENU_BUTTON_CELLULAR_X,PAGE_MENU_BUTTON_CELLULAR_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuFireActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuFireText,PAGE_MENU_BUTTON_FIRE_X,PAGE_MENU_BUTTON_FIRE_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuWifiSapActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button3_page(buttonMenuWifiSapText1,buttonMenuWifiSapText2,buttonMenuWifiSapText3,
                                PAGE_MENU_BUTTON_WIFI_SAP_X,PAGE_MENU_BUTTON_WIFI_SAP_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuWifiStaActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button2_page(buttonMenuWifiStaText1,buttonMenuWifiStaText2,
                                PAGE_MENU_BUTTON_WIFI_STATION_X,PAGE_MENU_BUTTON_WIFI_STATION_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuClimateActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuClimateText,PAGE_MENU_BUTTON_CLIMATE_X,PAGE_MENU_BUTTON_CLIMATE_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuEngineActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button2_page(buttonMenuEngineText1,buttonMenuEngineText2,PAGE_MENU_BUTTON_ENGINE_X,PAGE_MENU_BUTTON_ENGINE_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonMenuPowerActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonMenuPowerText,PAGE_MENU_BUTTON_POWER_X,PAGE_MENU_BUTTON_POWER_Y,BUTTON_STATE_ACTIVE);
    }
  }

  banner_display(PAGE_MENU_BANNER_X, PAGE_MENU_BANNER_Y);

}  // display_page_menu


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_MENU
// ####################################################################################################

void touch_page_menu(const uint32_t xS,const uint32_t yS) {

  if ((xS > PAGE_MENU_BUTTON_CLOCK_X) && (xS < (PAGE_MENU_BUTTON_CLOCK_X + PAGE_MENU_BUTTON_WIDTH)) &&
      (yS > PAGE_MENU_BUTTON_CLOCK_Y) && (yS < (PAGE_MENU_BUTTON_CLOCK_Y + PAGE_MENU_BUTTON_HEIGHT))) {
    message_log(INFO, "...Menu clock button touched");
    buttonActiveDisplay   = false;
    buttonMenuClockActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CLOCK;
    return;
  }

  if ((xS > PAGE_MENU_BUTTON_CONFIG_X) && (xS < (PAGE_MENU_BUTTON_CONFIG_X + PAGE_MENU_BUTTON_WIDTH)) &&
      (yS > PAGE_MENU_BUTTON_CONFIG_Y) && (yS < (PAGE_MENU_BUTTON_CONFIG_Y + PAGE_MENU_BUTTON_HEIGHT))) {
    message_log(INFO, "...Menu clock config button touched");
    buttonActiveDisplay    = false;
    buttonMenuConfigActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CONFIG;
    return;
  }

  if (deviceMode == DEVICE_MODE_FIRE) {
    if ((xS > PAGE_MENU_BUTTON_FIRE_X) && (xS < (PAGE_MENU_BUTTON_FIRE_X + PAGE_MENU_BUTTON_WIDTH)) &&
        (yS > PAGE_MENU_BUTTON_FIRE_Y) && (yS < (PAGE_MENU_BUTTON_FIRE_Y + PAGE_MENU_BUTTON_HEIGHT))) {
      message_log(INFO, "...Menu fire button touched");
      buttonActiveDisplay  = false;
      buttonMenuFireActive = true;
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = DISPLAY_PAGE_FIRE;
      return;
    }
  }

  if ((xS > PAGE_MENU_BUTTON_CLIMATE_X) && (xS < (PAGE_MENU_BUTTON_CLIMATE_X + PAGE_MENU_BUTTON_WIDTH)) &&
      (yS > PAGE_MENU_BUTTON_CLIMATE_Y) && (yS < (PAGE_MENU_BUTTON_CLIMATE_Y + PAGE_MENU_BUTTON_HEIGHT))) {
    message_log(INFO, "...Menu climate button touched");
    buttonActiveDisplay     = false;
    buttonMenuClimateActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CLIMATE;
    return;
  }

  if (engineCtx.active || (environment == ENVIRONMENT_DEVELOPMENT)) {
    if ((xS > PAGE_MENU_BUTTON_ENGINE_X) && (xS < (PAGE_MENU_BUTTON_ENGINE_X + PAGE_MENU_BUTTON_WIDTH)) &&
        (yS > PAGE_MENU_BUTTON_ENGINE_Y) && (yS < (PAGE_MENU_BUTTON_ENGINE_Y + PAGE_MENU_BUTTON_HEIGHT))) {
      message_log(INFO, "...Menu engine button touched");
      buttonActiveDisplay    = false;
      buttonMenuEngineActive = true;
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = DISPLAY_PAGE_ENGINE;
      return;
    }
  }

  if ((xS > PAGE_MENU_BUTTON_WIFI_STATION_X) && (xS < (PAGE_MENU_BUTTON_WIFI_STATION_X + PAGE_MENU_BUTTON_WIDTH)) &&
      (yS > PAGE_MENU_BUTTON_WIFI_STATION_Y) && (yS < (PAGE_MENU_BUTTON_WIFI_STATION_Y + PAGE_MENU_BUTTON_HEIGHT))) {
    message_log(INFO, "...Menu wifi STA button touched");
    buttonActiveDisplay     = false;
    buttonMenuWifiStaActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_WIFI_STATION;
    return;
  }

  if ((xS > PAGE_MENU_BUTTON_CELLULAR_X) && (xS < (PAGE_MENU_BUTTON_CELLULAR_X + PAGE_MENU_BUTTON_WIDTH)) &&
      (yS > PAGE_MENU_BUTTON_CELLULAR_Y) && (yS < (PAGE_MENU_BUTTON_CELLULAR_Y + PAGE_MENU_BUTTON_HEIGHT))) {
    message_log(INFO, "...Menu cellular button touched");
    buttonActiveDisplay      = false;
    buttonMenuCellularActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CELLULAR;
    return;
  }

  if (clockMode == CLOCK_MASTER) {
    if ((xS > PAGE_MENU_BUTTON_WIFI_SAP_X) && (xS < (PAGE_MENU_BUTTON_WIFI_SAP_X + PAGE_MENU_BUTTON_WIDTH)) &&
        (yS > PAGE_MENU_BUTTON_WIFI_SAP_Y) && (yS < (PAGE_MENU_BUTTON_WIFI_SAP_Y + PAGE_MENU_BUTTON_HEIGHT))) {
      message_log(INFO, "...Menu wifi SAP button touched");
      buttonActiveDisplay     = false;
      buttonMenuWifiSapActive = true;
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = DISPLAY_PAGE_WIFI_SAP;
      return;
    }
  }

  if (powerCtx.active || (environment == ENVIRONMENT_DEVELOPMENT)) {
    if ((xS > PAGE_MENU_BUTTON_POWER_X) && (xS < (PAGE_MENU_BUTTON_POWER_X + PAGE_MENU_BUTTON_WIDTH)) &&
        (yS > PAGE_MENU_BUTTON_POWER_Y) && (yS < (PAGE_MENU_BUTTON_POWER_Y + PAGE_MENU_BUTTON_HEIGHT))) {
      message_log(INFO, "...Menu power button touched");
      buttonActiveDisplay   = false;
      buttonMenuPowerActive = true;
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = DISPLAY_PAGE_POWER;
      return;
    }
  }

  return;

}

