// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageDisplayUtilities.h"
#include "pageMenu.h"
#include "pageDisplay.h"
#include "engine.h"
#include "fire.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

//
//  1   2   3   4
//  5   6   7   8
//  9  10  11  12
//

#define PAGE_CONFIG_BUTTON_GOOGLE_X      DISPLAY_BUTTON_MENU_1_X
#define PAGE_CONFIG_BUTTON_GOOGLE_Y      DISPLAY_BUTTON_MENU_1_Y
#define PAGE_CONFIG_BUTTON_VICTRON_X     DISPLAY_BUTTON_MENU_5_X
#define PAGE_CONFIG_BUTTON_VICTRON_Y     DISPLAY_BUTTON_MENU_5_Y
#define PAGE_CONFIG_BUTTON_DISPLAY_X     DISPLAY_BUTTON_MENU_2_X
#define PAGE_CONFIG_BUTTON_DISPLAY_Y     DISPLAY_BUTTON_MENU_2_Y
#define PAGE_CONFIG_BUTTON_ENGINE_X      DISPLAY_BUTTON_MENU_6_X
#define PAGE_CONFIG_BUTTON_ENGINE_Y      DISPLAY_BUTTON_MENU_6_Y
#define PAGE_CONFIG_BUTTON_FIRE_X        DISPLAY_BUTTON_MENU_3_X
#define PAGE_CONFIG_BUTTON_FIRE_Y        DISPLAY_BUTTON_MENU_3_Y
#define PAGE_CONFIG_BUTTON_LOG_X         DISPLAY_BUTTON_MENU_10_X
#define PAGE_CONFIG_BUTTON_LOG_Y         DISPLAY_BUTTON_MENU_10_Y
#define PAGE_CONFIG_BUTTON_TOUCH_X       DISPLAY_BUTTON_MENU_7_X
#define PAGE_CONFIG_BUTTON_TOUCH_Y       DISPLAY_BUTTON_MENU_7_Y
#define PAGE_CONFIG_BUTTON_UPDATE_X      DISPLAY_BUTTON_MENU_9_X
#define PAGE_CONFIG_BUTTON_UPDATE_Y      DISPLAY_BUTTON_MENU_9_Y


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageConfigHeaderText[]    = "Configuration";
const char buttonConfigLogText[]     = "Logs";
const char buttonConfigDisplayText[] = "Display";
const char buttonConfigFireText[]    = "Fire";
const char buttonConfigEngineText1[] = "Engine";
const char buttonConfigEngineText2[] = "Generator";
const char buttonConfigTouchText1[] = "Touch";
const char buttonConfigTouchText2[] = "Calibrate";


// ####################################################################################################
// Global Variables
// ####################################################################################################

bool buttonConfigDisplayActive;
bool buttonConfigLogActive;
bool buttonConfigFireActive;
bool buttonConfigEngineActive;
bool buttonConfigTouchActive;
bool buttonConfigMenuActive;
bool configFireControllerStatusDisplayed;

// ####################################################################################################
// Display Page Configuration
// ####################################################################################################

void display_page_config(const bool newPage) {

  if (newPage) {

    display_draw_header(pageConfigHeaderText);
    display_draw_button_menu_inactive();

    // Google and Victron are only handled by the Clock Master
    buttonState_t masterState = (clockMode == CLOCK_MASTER) ? BUTTON_STATE_INACTIVE : BUTTON_STATE_GREY;
    display_draw_button_page("Google",  PAGE_CONFIG_BUTTON_GOOGLE_X,  PAGE_CONFIG_BUTTON_GOOGLE_Y,  masterState);
    display_draw_button_page("Victron", PAGE_CONFIG_BUTTON_VICTRON_X, PAGE_CONFIG_BUTTON_VICTRON_Y, masterState);
    display_draw_button_page("Update",  PAGE_CONFIG_BUTTON_UPDATE_X,  PAGE_CONFIG_BUTTON_UPDATE_Y,  masterState);


    // Display Configuration Button
    display_draw_button_page(buttonConfigDisplayText,PAGE_CONFIG_BUTTON_DISPLAY_X,PAGE_CONFIG_BUTTON_DISPLAY_Y,BUTTON_STATE_INACTIVE);

    // Touch Calibration Configuration Button
    display_draw_button2_page(buttonConfigTouchText1,buttonConfigTouchText2,PAGE_CONFIG_BUTTON_TOUCH_X,PAGE_CONFIG_BUTTON_TOUCH_Y,BUTTON_STATE_INACTIVE);

    // Logs Button
    display_draw_button_page(buttonConfigLogText,PAGE_CONFIG_BUTTON_LOG_X,PAGE_CONFIG_BUTTON_LOG_Y,BUTTON_STATE_INACTIVE);

    // Fire configuration Button
    if (deviceMode == DEVICE_MODE_FIRE) {
       if (fireControllerStatus) {
        display_draw_button_page(buttonConfigFireText,PAGE_CONFIG_BUTTON_FIRE_X,PAGE_CONFIG_BUTTON_FIRE_Y,BUTTON_STATE_INACTIVE);
      }
      else {
        display_draw_button_page(buttonConfigFireText,PAGE_CONFIG_BUTTON_FIRE_X,PAGE_CONFIG_BUTTON_FIRE_Y,BUTTON_STATE_GREY);
      }
      configFireControllerStatusDisplayed = fireControllerStatus;
    }

    // Engine Configuration Button
    if (engineCtx.active) {
      display_draw_button2_page(buttonConfigEngineText1,buttonConfigEngineText2,PAGE_CONFIG_BUTTON_ENGINE_X,PAGE_CONFIG_BUTTON_ENGINE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2_page(buttonConfigEngineText1,buttonConfigEngineText2,PAGE_CONFIG_BUTTON_ENGINE_X,PAGE_CONFIG_BUTTON_ENGINE_Y,BUTTON_STATE_GREY);
    }

      buttonConfigFireActive      = false;
      buttonConfigDisplayActive   = false;
      buttonConfigEngineActive    = false;
      buttonConfigTouchActive     = false;
      buttonConfigLogActive       = false;

  }

  // Fire Configuration Button fire controller status change
  if (deviceMode == DEVICE_MODE_FIRE) {
    if (fireControllerStatus != configFireControllerStatusDisplayed) {
      configFireControllerStatusDisplayed = fireControllerStatus;
      if (fireControllerStatus) {
        display_draw_button_page(buttonConfigFireText,PAGE_CONFIG_BUTTON_FIRE_X,PAGE_CONFIG_BUTTON_FIRE_Y,BUTTON_STATE_INACTIVE);
      }
      else {
        display_draw_button_page(buttonConfigFireText,PAGE_CONFIG_BUTTON_FIRE_X,PAGE_CONFIG_BUTTON_FIRE_Y,BUTTON_STATE_GREY);
      }
      configFireControllerStatusDisplayed = fireControllerStatus;
    }
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (buttonConfigFireActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonConfigFireText,PAGE_CONFIG_BUTTON_FIRE_X,PAGE_CONFIG_BUTTON_FIRE_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonConfigLogActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonConfigLogText,PAGE_CONFIG_BUTTON_LOG_X,PAGE_CONFIG_BUTTON_LOG_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonConfigDisplayActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button_page(buttonConfigDisplayText,PAGE_CONFIG_BUTTON_DISPLAY_X,PAGE_CONFIG_BUTTON_DISPLAY_Y,BUTTON_STATE_ACTIVE);
    }
  }

  if (buttonConfigEngineActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button2_page(buttonConfigEngineText1,buttonConfigEngineText1,PAGE_CONFIG_BUTTON_ENGINE_X,PAGE_CONFIG_BUTTON_ENGINE_Y,BUTTON_STATE_ACTIVE);
   }
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG
// ####################################################################################################

void touch_page_config(const uint32_t xS,const uint32_t yS) {

  // Google and Victron buttons (Clock Master only)
  const struct { uint32_t x; uint32_t y; displayPage_t page; const char *name; } masterButtons[] = {
    { PAGE_CONFIG_BUTTON_GOOGLE_X,  PAGE_CONFIG_BUTTON_GOOGLE_Y,  DISPLAY_PAGE_GOOGLE,  "Google"  },
    { PAGE_CONFIG_BUTTON_VICTRON_X, PAGE_CONFIG_BUTTON_VICTRON_Y, DISPLAY_PAGE_VICTRON, "Victron" },
    { PAGE_CONFIG_BUTTON_UPDATE_X,  PAGE_CONFIG_BUTTON_UPDATE_Y,  DISPLAY_PAGE_CONFIG_FIRMWARE,  "Update"  }
  };
  for (const auto &button : masterButtons) {
    if ((clockMode == CLOCK_MASTER) &&
        (xS > button.x) && (xS < (button.x + DISPLAY_BUTTON_MENU_WIDTH)) &&
        (yS > button.y) && (yS < (button.y + DISPLAY_BUTTON_MENU_HEIGHT))) {
      display_draw_button_page(button.name, button.x, button.y, BUTTON_STATE_ACTIVE);
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = button.page;
      return;
    }
  }

  // Was the logs button touched?
  if ((xS > PAGE_CONFIG_BUTTON_LOG_X) && (xS < (PAGE_CONFIG_BUTTON_LOG_X + DISPLAY_BUTTON_MENU_WIDTH)) &&
      (yS > PAGE_CONFIG_BUTTON_LOG_Y) && (yS < (PAGE_CONFIG_BUTTON_LOG_Y + DISPLAY_BUTTON_MENU_HEIGHT))) {
    message_log(INFO, "...Config logs button touched");
    buttonActiveDisplay   = false;
    buttonConfigLogActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_LOG;
    return;
  }

  // Was display configuration button touched?
  if ((xS > PAGE_CONFIG_BUTTON_DISPLAY_X) && (xS < (PAGE_CONFIG_BUTTON_DISPLAY_X + DISPLAY_BUTTON_MENU_WIDTH)) &&
      (yS > PAGE_CONFIG_BUTTON_DISPLAY_Y) && (yS < (PAGE_CONFIG_BUTTON_DISPLAY_Y + DISPLAY_BUTTON_MENU_HEIGHT))) {
    message_log(INFO, "...Config display button touched");
    buttonActiveDisplay       = false;
    buttonConfigDisplayActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CONFIG_DISPLAY;
    return;
  }

  // Was touch calibration configuration button touched?
  if ((xS > PAGE_CONFIG_BUTTON_TOUCH_X) && (xS < (PAGE_CONFIG_BUTTON_TOUCH_X + DISPLAY_BUTTON_MENU_WIDTH)) &&
      (yS > PAGE_CONFIG_BUTTON_TOUCH_Y) && (yS < (PAGE_CONFIG_BUTTON_TOUCH_Y + DISPLAY_BUTTON_MENU_HEIGHT))) {
    message_log(INFO, "...Config touch button touched");
    buttonActiveDisplay     = false;
    buttonConfigTouchActive = true;
    vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
    displayPage = DISPLAY_PAGE_CONFIG_TOUCH;
    return;
  }

  if (deviceMode == DEVICE_MODE_FIRE) {
    if (fireControllerStatus || (environment == ENVIRONMENT_DEVELOPMENT)) {
      if ((xS > PAGE_CONFIG_BUTTON_FIRE_X) && (xS < (PAGE_CONFIG_BUTTON_FIRE_X + DISPLAY_BUTTON_MENU_WIDTH)) &&
          (yS > PAGE_CONFIG_BUTTON_FIRE_Y) && (yS < (PAGE_CONFIG_BUTTON_FIRE_Y + DISPLAY_BUTTON_MENU_HEIGHT))) {
        message_log(INFO, "...Config fire button touched");
        buttonActiveDisplay    = false;
        buttonConfigFireActive = true;
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
        displayPage = DISPLAY_PAGE_CONFIG_FIRE;
        return;
      }
    }
  }

  if (engineCtx.active || (environment == ENVIRONMENT_DEVELOPMENT)) {
    if ((xS > PAGE_CONFIG_BUTTON_ENGINE_X) && (xS < (PAGE_CONFIG_BUTTON_ENGINE_X + DISPLAY_BUTTON_MENU_WIDTH)) &&
        (yS > PAGE_CONFIG_BUTTON_ENGINE_Y) && (yS < (PAGE_CONFIG_BUTTON_ENGINE_Y + DISPLAY_BUTTON_MENU_HEIGHT))) {
      message_log(INFO, "...Config engine button touched");
      buttonActiveDisplay      = false;
      buttonConfigEngineActive = true;
      vTaskDelay(pdMS_TO_TICKS(DISPLAY_BUTTON_FEEDBACK_DELAY_MS));
      displayPage = DISPLAY_PAGE_CONFIG_ENGINE;
      return;
    }
  }

  return;
}