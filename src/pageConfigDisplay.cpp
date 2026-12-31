// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <Preferences.h>
#include "display.h"
#include "pageConfigDisplay.h"
#include "pageDisplay.h"
#include "engine.h"
#include "pageDisplayUtilities.h"
#include "touch.h"
#include "activityLog.h"
#include "clock.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X  DISPLAY_BUTTON_SAVE_X
#define PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y  DISPLAY_BUTTON_SAVE_Y


// ####################################################################################################
// Constants
// ####################################################################################################

const char configDisplayTab1Text[] = "Display";
const char configDisplayTab2Text[] = "Clock";
const char configDisplayTab3Text[] = "Outputs";

const char button60sText[]               = "60s";
const char button5mText[]                = "5m";
const char button10mText[]               = "10m";
const char buttonOffText[]               = "Off";
const char buttonUpText[]                = "Up";
const char buttonDownText[]              = "Down";
const char buttonOnText[]                = "On";
const char buttonMasterText[]            = "Master";
const char buttonLocalText[]             = "Local";
const char buttonSwitchText[]            = "Switch";
const char buttonAutoText[]              = "Auto";
const char dispBackliteText1[]           = "Backlite";
const char dispBackliteText2[]           = "Current";
const char dispBackliteMinimumText1[]    = "Backlite";
const char dispBackliteMinimumText2[]    = "Minimum";
const char dispTimeoutText1[]            = "Display";
const char dispTimeoutText2[]            = "Timeout";
const char dispBuzzerModeText1[]         = "Buzzer";
const char dispBuzzerModeText2[]         = "Mode";
const char dispBuzzerTriggerText1[]      = "Buzzer";
const char dispBuzzerTriggerText2[]      = "Trigger";
const char dispRelayModeText1[]          = "Relay";
const char dispRelayModeText2[]          = "Mode";
const char dispRelayTriggerText1[]       = "Relay";
const char dispRelayTriggerText2[]       = "Trigger";
const char buttonSolidText[]             = "Solid";
const char buttonPulseText[]             = "Pulse";
const char buttonPowerText[]             = "Power";
const char buttonFireText[]              = "Fire";
const char buttonNeverText[]             = "Never";
const char pageConfigDisplayHeaderText[] = "Display Configuration";
const char timeDst1Text[]                = "DST";
const char timeDst2Text[]                = "Sync";
const char timeTzS1Text[]                = "TZ";
const char timeTzS2Text[]                = "Sync";
const char timeTz1Text[]                 = "Time";
const char timeTz2Text[]                 = "Zone";
const char buttonConfigDisplaySaveText[] = "Save";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static bool            configDispSaveEnabledDisplay;
static bool            configDispSaveEnabled;
static buzzerTrigger_t buzzerTriggerConfig;
static buzzerTrigger_t buzzerTriggerDisplayed;
static buzzerMode_t    buzzerModeDisplayed;
static uint16_t        displayTimeoutConfigDisplayed;
static buzzerMode_t    buzzerModeConfig;
static relayMode_t     relayModeConfig;
static relayTrigger_t  relayTriggerConfig;
static relayMode_t     relayModeDisplayed;
static relayTrigger_t  relayTriggerDisplayed;
static uint16_t        displayTimeoutConfig;
static bool            buttonConfigDisplayBackliteMinimumDownActive;
static bool            buttonConfigDisplayBackliteMinimumUpActive;
static tzIdx_t         tzIdxConfig;
static tzIdx_t         tzIdxConfigPrevDisplay;
static tzSync_t        tzSyncConfigIndexPrevDisplay;
static tzSync_t        tzSyncConfigPrevDisplay;
static tzSync_t        tzSyncConfig;
static dstSync_t       dstSyncConfig;
static dstSync_t       dstSyncConfigPrevDisplay;
static bool            buttonConfigDisplayBackliteDownActive;
static bool            buttonConfigDisplayBackliteUpActive;
static bool            buttonConfigDisplaySaveActive;
static uint8_t         backlitePrevDisplay;
static uint8_t         displayBackliteMinimumDisplayed;

uint8_t displayBackliteMinimumConfig;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void save_dst_sync(void);
void save_config_display(void);
void save_config_display_time(void);
void save_config_display_outputs(void);
void backlite_minimum_decrement(void);
void backlite_minimum_increment(void);
void display_page_config_display_tab_one(const bool newPage, const bool newTab);
void display_page_config_display_tab_two(const bool newPage, const bool newTab);
void display_page_config_display_tab_three(const bool newPage, const bool newTab);
void touch_page_config_display_tab_one(const uint32_t xS,const uint32_t yS);
void touch_page_config_display_tab_two(const uint32_t xS,const uint32_t yS);
void touch_page_config_display_tab_three(const uint32_t xS,const uint32_t yS);


// ####################################################################################################
// Display Page Display Configration
// ####################################################################################################

void display_page_config_display(const bool newPage) {

  bool newTab;

  newTab = false;

  if (newPage) {
    display_draw_header(pageConfigDisplayHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(configDisplayTab1Text,configDisplayTab2Text,configDisplayTab3Text,TABS_TWO_BUTTON);
    display_draw_button(buttonConfigDisplaySaveText,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
    displayPageTab                = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev            = DISPLAY_PAGE_TAB_ONE;
    configDispSaveEnabled         = false;
    buttonConfigDisplaySaveActive = false;
  }

  if (displayPageTab != displayPageTabPrev) {
    displayPageTabPrev = displayPageTab;
    newTab             = true;
    display_draw_tab_area_clear();
  }

  if (newPage || newTab) {
    tab_select_render();
  }

  // Menu button
  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  // Save button
  if ((configDispSaveEnabled != configDispSaveEnabledDisplay) || newPage || newTab) {
    configDispSaveEnabledDisplay = configDispSaveEnabled;
    if (configDispSaveEnabled) {
      display_draw_button(buttonConfigDisplaySaveText,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button(buttonConfigDisplaySaveText,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
    }
  }

  if (buttonConfigDisplaySaveActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(buttonConfigDisplaySaveText,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      display_draw_button(buttonConfigDisplaySaveText,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X,PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
      buttonConfigDisplaySaveActive = false;
    }
  }

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_config_display_tab_one(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_config_display_tab_two(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_config_display_tab_three(newPage, newTab);
      break;
  }

}


// ####################################################################################################
// Display Page Display Configration Tab One (Display)
// ####################################################################################################

void display_page_config_display_tab_one(const bool newPage, const bool newTab) {

  char buffer[LOG_BUF_LEN];

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    // Backlite Current Value
    display_config_label2(dispBackliteText1, dispBackliteText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_1_Y);

    display_config_button(buttonDownText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(buttonUpText,   DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);

    // Backlite Minimum
    display_config_label2(dispBackliteMinimumText1, dispBackliteMinimumText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_2_Y);

    display_config_button(buttonDownText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(buttonUpText,    DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);

    // Display Timeout
    display_config_label2(dispTimeoutText1, dispTimeoutText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_3_Y);

    configDispSaveEnabled         = false;
    buttonConfigDisplaySaveActive = false;
    displayBackliteMinimumConfig  = displayBackliteMinimum;
    displayTimeoutConfig          = displayTimeout;

  }

  // Display Backlite Value
  if ((displayBacklite != backlitePrevDisplay)  || newPage || newTab) {
    backlitePrevDisplay = displayBacklite;
    displayItemShort.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%3d/255", displayBacklite);
    displayItemShort.setTextDatum(TC_DATUM);
    displayItemShort.drawString(buffer, DISPLAY_CONFIG_BUTTON_WIDTH / 2, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y+(DISPLAY_CONFIG_BUTTON_HEIGHT/2)-(DISPLAY_FONT_HEIGHT/2));
  }

  // Display Backlite Minimum Value
  if ((displayBackliteMinimumConfig != displayBackliteMinimumDisplayed)  || newPage || newTab) {
    displayBackliteMinimumDisplayed = displayBackliteMinimumConfig;
    displayItemShort.fillSprite(0);
    snprintf(buffer, sizeof(buffer), "%3d/255", displayBacklite);
    displayItemShort.setTextDatum(TC_DATUM);
    displayItemShort.drawString(buffer, DISPLAY_CONFIG_BUTTON_WIDTH / 2, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y+(DISPLAY_CONFIG_BUTTON_HEIGHT/2)-(DISPLAY_FONT_HEIGHT/2));
  }

  if (buttonConfigDisplayBackliteDownActive) {
    display_config_button_pulse(buttonDownText,DISPLAY_CONFIG_BUTTON_1_X,DISPLAY_CONFIG_OPT_1_Y,&buttonConfigDisplayBackliteDownActive);
  }

  if (buttonConfigDisplayBackliteUpActive) {
    display_config_button_pulse(buttonUpText,DISPLAY_CONFIG_BUTTON_2_X,DISPLAY_CONFIG_OPT_1_Y,&buttonConfigDisplayBackliteUpActive);
  }

  if (buttonConfigDisplayBackliteMinimumDownActive) {
    display_config_button_pulse(buttonDownText,DISPLAY_CONFIG_BUTTON_1_X,DISPLAY_CONFIG_OPT_2_Y,&buttonConfigDisplayBackliteMinimumDownActive);
  }

  if (buttonConfigDisplayBackliteMinimumUpActive) {
    display_config_button_pulse(buttonUpText,DISPLAY_CONFIG_BUTTON_2_X,DISPLAY_CONFIG_OPT_2_Y,&buttonConfigDisplayBackliteMinimumUpActive);
  }

  if ((displayTimeoutConfig != displayTimeoutConfigDisplayed) || newPage || newTab) {
    displayTimeoutConfigDisplayed = displayTimeoutConfig;

    switch (displayTimeoutConfig) {
      case DISPLAY_TIMEOUT_OFF:
        display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
        display_config_button(button60sText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button5mText,  DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button10mText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        break;
      case DISPLAY_TIMEOUT_60S:
        display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button60sText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
        display_config_button(button5mText,  DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button10mText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        break;
      case DISPLAY_TIMEOUT_5M:
        display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button60sText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button5mText,  DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
        display_config_button(button10mText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        break;
      case DISPLAY_TIMEOUT_10M:
        display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button60sText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button5mText , DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(button10mText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
        break;
    }
  }

}


// ####################################################################################################
// Display Page Display Configration Tab Two (Time)
// ####################################################################################################

void display_page_config_display_tab_two(const bool newPage, const bool newTab) {

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    // DST Sync
    display_config_label2(timeDst1Text, timeDst2Text, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_1_Y);

    // TZ Sync
    display_config_label2(timeTzS1Text, timeTzS2Text, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_2_Y);

    // TZ Config
    display_config_label2(timeTz1Text, timeTz2Text, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_3_Y);

    dstSyncConfig                 = deviceDttm.dstSync;
    tzSyncConfig                  = deviceDttm.tzSync;
    configDispSaveEnabled         = false;
    tzIdxConfig                   = deviceDttm.tzIdx;

  }

  // DST Sync
  if ((dstSyncConfig != dstSyncConfigPrevDisplay) || newPage || newTab) {
    dstSyncConfigPrevDisplay = dstSyncConfig;
    if (dstSyncConfig == DST_SYNC_AUTO) {
      display_config_button(buttonAutoText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
    }
    else {
      display_config_button(buttonAutoText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    }
    if (clockMode == CLOCK_SLAVE) {
      if (dstSyncConfig == DST_SYNC_MASTER) {
        display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }
    else {
      display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
    }
    if (dstSyncConfig == DST_SYNC_ON) {
      display_config_button(buttonOnText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
    }
    else {
      display_config_button(buttonOnText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    }
    if (dstSyncConfig == DST_SYNC_OFF) {
      display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
    }
    else {
      display_config_button(buttonOffText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    }
  }

  // Timezone Sync
  if ((tzSyncConfig != tzSyncConfigPrevDisplay) || newPage || newTab) {
    tzSyncConfigPrevDisplay = tzSyncConfig;
    if (tzSyncConfig == TZ_SYNC_LOCAL) {
      display_config_button(buttonLocalText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
    }
    else {
      display_config_button(buttonLocalText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    }
    if (clockMode == CLOCK_SLAVE) {
      if (tzSyncConfig == TZ_SYNC_MASTER) {
        display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }
    else {
      display_config_button(buttonMasterText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
    }
    if (tzSwitchInstalled) {
      if (tzSyncConfig == TZ_SYNC_SWITCH) {
        display_config_button(buttonSwitchText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonSwitchText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }
    else {
      display_config_button(buttonSwitchText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
    }
  }

  // Timezone configuration
  if ((tzIdxConfig != tzIdxConfigPrevDisplay)     ||
      (tzSyncConfig  != tzSyncConfigIndexPrevDisplay) || newPage || newTab) {
    tzIdxConfigPrevDisplay       = tzIdxConfig;
    tzSyncConfigIndexPrevDisplay = tzSyncConfig;
    if (tzSyncConfig == TZ_SYNC_LOCAL) {
      if (tzIdxConfig == TZ_EST) {
        display_config_button(tzNameShort[1], DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[1], DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_AST) {
        display_config_button(tzNameShort[2], DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[2], DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_NST) {
        display_config_button(tzNameShort[3], DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[3], DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_GMT) {
        display_config_button(tzNameShort[0], DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[0], DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }
    else {
      if (tzIdxConfig == TZ_EST) {
        display_config_button(tzNameShort[1], DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREYHIGHLIGHT, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[1], DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_AST) {
        display_config_button(tzNameShort[2], DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREYHIGHLIGHT, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[2], DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_NST) {
        display_config_button(tzNameShort[3], DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREYHIGHLIGHT, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[3], DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      }
      if (tzIdxConfig == TZ_GMT) {
        display_config_button(tzNameShort[0], DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREYHIGHLIGHT, ARROW_MODE_NONE);
      }
      else {
        display_config_button(tzNameShort[0], DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      }
    }
  }

}


// ####################################################################################################
// Display Page Display Configration Tab Three - Outputs
// ####################################################################################################

void display_page_config_display_tab_three(const bool newPage, const bool newTab) {

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    // Buzzer Mode
    display_config_label2(dispBuzzerModeText1, dispBuzzerModeText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_1_Y);

    // Buzzer Trigger
    display_config_label2(dispBuzzerTriggerText1, dispBuzzerTriggerText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_2_Y);

    // Relay Mode
    display_config_label2(dispRelayModeText1, dispRelayModeText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_3_Y);

    // Relay Trigger
    display_config_label2(dispRelayTriggerText1, dispRelayTriggerText2, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_4_Y);

    configDispSaveEnabled = false;
    buzzerModeConfig      = buzzerMode;
    buzzerTriggerConfig   = buzzerTrigger;
    relayModeConfig       = relayMode;
    relayTriggerConfig    = relayTrigger;

  }

  if ((buzzerModeConfig != buzzerModeDisplayed) || newPage || newTab) {
    buzzerModeDisplayed = buzzerModeConfig;
    switch (buzzerModeConfig) {
      case BUZZER_MODE_OFF:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
        break;
      case BUZZER_MODE_SOLID:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        if (buzzerTriggerConfig & BUZZER_TRIGGER_FIRE) {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        if (buzzerTriggerConfig & BUZZER_TRIGGER_POWER) {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        break;
      case BUZZER_MODE_PULSE:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        if (buzzerTriggerConfig & BUZZER_TRIGGER_FIRE) {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        if (buzzerTriggerConfig & BUZZER_TRIGGER_POWER) {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        break;
    }
  }

  if ((buzzerTriggerConfig != buzzerTriggerDisplayed) || newPage || newTab) {
    buzzerTriggerDisplayed = buzzerTriggerConfig;
    if (buzzerModeConfig == BUZZER_MODE_OFF) {
      display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
    }
    else {
      if (buzzerTriggerConfig & BUZZER_TRIGGER_FIRE) {
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
      if (buzzerTriggerConfig & BUZZER_TRIGGER_POWER) {
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }

  }

  if ((relayModeConfig != relayModeDisplayed) || newPage || newTab) {
    relayModeDisplayed = relayModeConfig;
    switch (relayModeConfig) {
      case RELAY_MODE_OFF:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
        break;
      case RELAY_MODE_SOLID:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        if (relayTriggerConfig & RELAY_TRIGGER_FIRE) {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        if (relayTriggerConfig & RELAY_TRIGGER_POWER) {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        break;
      case RELAY_MODE_PULSE:
        display_config_button(buttonOffText,   DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonSolidText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        display_config_button(buttonPulseText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        if (relayTriggerConfig & RELAY_TRIGGER_FIRE) {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        if (relayTriggerConfig & RELAY_TRIGGER_POWER) {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
        }
        else {
          display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
        }
        break;
     }
  }

  if ((relayTriggerConfig != relayTriggerDisplayed) || newPage || newTab) {
    relayTriggerDisplayed = relayTriggerConfig;
    if (relayModeConfig == RELAY_MODE_OFF) {
      display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
      display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_GREY, ARROW_MODE_NONE);
    }
    else {
      if (relayTriggerConfig & RELAY_TRIGGER_FIRE) {
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonFireText,  DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
      if (buzzerTriggerConfig & BUZZER_TRIGGER_POWER) {
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
      }
      else {
        display_config_button(buttonPowerText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
      }
    }

  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_DISPLAY
// ####################################################################################################

void touch_page_config_display(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  // Display Config Save Button
  if (configDispSaveEnabled) {
    if ((xS > PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X) && (xS < (PAGE_CONFIG_DISPLAY_BUTTON_SAVE_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_CONFIG_DISPLAY_BUTTON_SAVE_Y)) {
      message_log(INFO, "...Display config save touched");
      buttonMillis                   = millis();
      buttonActiveDisplay            = false;
      buttonConfigDisplaySaveActive  = true;
      configDispSaveEnabled          = false;
      switch (displayPageTab) {
        case DISPLAY_PAGE_TAB_ONE:
          save_config_display();
          break;
        case DISPLAY_PAGE_TAB_TWO:
          save_config_display_time();
          break;
        case DISPLAY_PAGE_TAB_THREE:
          save_config_display_outputs();
          break;
      }
      return;
    }
  }

  // Tab specific buttons
  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      return touch_page_config_display_tab_one(xS,yS);
    case DISPLAY_PAGE_TAB_TWO:
      return touch_page_config_display_tab_two(xS,yS);
    case DISPLAY_PAGE_TAB_THREE:
      return touch_page_config_display_tab_three(xS,yS);
  }

  return;

}

// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_DISPLAY - Tab One - Display
// ####################################################################################################

void touch_page_config_display_tab_one(const uint32_t xS,const uint32_t yS) {

  // Display Config Backlite Down
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config backlite down");
    buttonMillis                          = millis();
    buttonActiveDisplay                   = false;
    buttonConfigDisplayBackliteDownActive = true;
    rotary_encoder_decrement();
    return;
  }

  // Display Config Backlite Up
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config backlite up");
    buttonMillis                        = millis();
    buttonActiveDisplay                 = false;
    buttonConfigDisplayBackliteUpActive = true;
    rotary_encoder_increment();
    return;
  }

  // Display Config Backlite Minimum Down
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config backlite minimum down");
    buttonMillis                                 = millis();
    buttonActiveDisplay                          = false;
    buttonConfigDisplayBackliteMinimumDownActive = true;
    backlite_minimum_decrement();
    return;
  }

  // Display Config Backlite Minimum Up
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config backlite minimum up");
    buttonMillis                               = millis();
    buttonActiveDisplay                        = false;
    buttonConfigDisplayBackliteMinimumUpActive = true;
    backlite_minimum_increment();
    return;
  }

  // Display Config Display Timeout Off
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config display timeout off");
    displayTimeoutConfig = DISPLAY_TIMEOUT_OFF;
    if (displayTimeoutConfig != displayTimeout) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Display Config Display Timeout 60s
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config display timeout 60s");
    displayTimeoutConfig = DISPLAY_TIMEOUT_60S;
    if (displayTimeoutConfig != displayTimeout) {
      configDispSaveEnabled = true;
   }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Display Config Display Timeout 5m
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config display timeout 5m");
    displayTimeoutConfig = DISPLAY_TIMEOUT_5M;
    if (displayTimeoutConfig != displayTimeout) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Display Config Display Timeout 10m
  if ((xS > DISPLAY_CONFIG_BUTTON_4_X) && (xS < (DISPLAY_CONFIG_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config display timeout 10m");
    displayTimeoutConfig = DISPLAY_TIMEOUT_10M;
    if (displayTimeoutConfig != displayTimeout) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  return;

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_DISPLAY - Tab Two - Time
// ####################################################################################################

void touch_page_config_display_tab_two(const uint32_t xS,const uint32_t yS) {

  // Display Config DST Sync
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "..Display config opt 2 button 1");
    dstSyncConfig = DST_SYNC_AUTO;
    configDispSaveEnabled = true;
    return;
  }
  if (clockMode == CLOCK_SLAVE) {
    if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 2 button 2");
      dstSyncConfig         = DST_SYNC_MASTER;
      configDispSaveEnabled = true;
      return;
    }
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config opt 2 button 3");
    dstSyncConfig         = DST_SYNC_ON;
    configDispSaveEnabled = true;
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_4_X) && (xS < (DISPLAY_CONFIG_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config opt 2 button 4");
    dstSyncConfig         = DST_SYNC_OFF;
    configDispSaveEnabled = true;
    return;
  }

  // Display Config Timezone Sync
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "..Display config opt 3 button 1");
    tzSyncConfig          = TZ_SYNC_LOCAL;
    configDispSaveEnabled = true;
    return;
  }
  if (clockMode == CLOCK_SLAVE) {
    if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 3 button 2");
      tzSyncConfig          = TZ_SYNC_MASTER;
      configDispSaveEnabled = true;
      return;
    }
  }
  if (tzSwitchInstalled && (clockMode == CLOCK_MASTER)) {
    if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 3 button 3");
      tzSyncConfig          = TZ_SYNC_SWITCH;
      configDispSaveEnabled = true;
      return;
    }
  }

  // Display Config Time Zone
  if (tzSyncConfig == TZ_SYNC_LOCAL) {
    if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
        message_log(INFO, "..Display config opt 3 button 1");
      tzIdxConfig           = TZ_EST;
      configDispSaveEnabled = true;
      return;
    }
    if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 3 button 2");
      tzIdxConfig           = TZ_AST;
      configDispSaveEnabled = true;
      return;
    }
    if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 3 button 3");
      tzIdxConfig           = TZ_NST;
      configDispSaveEnabled = true;
      return;
    }
    if ((xS > DISPLAY_CONFIG_BUTTON_4_X) && (xS < (DISPLAY_CONFIG_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
        (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
      message_log(INFO, "...Display config opt 3 button 4");
      tzIdxConfig           = TZ_GMT;
      configDispSaveEnabled = true;
      return;
    }
  }

  return;

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_DISPLAY - Tab Three - Outputs
// ####################################################################################################

void touch_page_config_display_tab_three(const uint32_t xS,const uint32_t yS) {

  // Buzzer Mode
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config buzzer mode off");
    buzzerModeConfig      = BUZZER_MODE_OFF;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config buzzer mode solid");
    buzzerModeConfig      = BUZZER_MODE_SOLID;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config buzzer mode pulse");
    buzzerModeConfig = BUZZER_MODE_PULSE;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Buzzer Trigger
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config buzzer trigger fire");
     buzzerTriggerConfig = (buzzerTrigger_t)(buzzerTriggerConfig ^ BUZZER_TRIGGER_FIRE);
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config buzzer trigger power");
     buzzerTriggerConfig = (buzzerTrigger_t)(buzzerTriggerConfig ^ BUZZER_TRIGGER_POWER);
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Relay Mode
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config relay mode off");
    relayModeConfig = RELAY_MODE_OFF;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config relay mode solid");
    relayModeConfig = RELAY_MODE_SOLID;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config relay mode pulse");
    relayModeConfig = RELAY_MODE_PULSE;
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }

  // Relay Trigger
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config relay trigger fire");
     relayTriggerConfig = (relayTrigger_t)(relayTriggerConfig ^ RELAY_TRIGGER_FIRE);
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Display config relay trigger power");
     relayTriggerConfig = (relayTrigger_t)(relayTriggerConfig ^ RELAY_TRIGGER_POWER);
    if ((buzzerModeConfig != buzzerMode) || (buzzerTriggerConfig != buzzerTrigger) ||
        (relayModeConfig  != relayMode)  || (relayTriggerConfig  != relayTrigger)) {
      configDispSaveEnabled = true;
    }
    else {
      configDispSaveEnabled = false;
    }
    return;
  }
    
}


// ####################################################################################################
// Save Timezone configuration
// ####################################################################################################

void save_tz(const tzSync_t newTzSync, const tzIdx_t newTzIdx) {

  char logBuf[LOG_BUF_LEN];

  if (newTzSync != deviceDttm.tzSync) {

    snprintf(logBuf, sizeof(logBuf), "%s timezone sync changed from %s to %s", deviceLocationName,
             TZ_SYNC_NAMES[deviceDttm.tzSync], TZ_SYNC_NAMES[newTzSync]);
    message_log(INFO, logBuf);
    activity_log(logBuf);

    deviceDttm.tzSync = newTzSync;
    if (newTzSync == TZ_SYNC_MASTER) {
      deviceDttm.tzIdx = deviceDttm.tzIdxMaster;
      tzIdxConfig      = deviceDttm.tzIdxMaster;
    }

  }

  if ((newTzIdx != deviceDttm.tzIdx) && (newTzSync != TZ_SYNC_MASTER)) {

    snprintf(logBuf, sizeof(logBuf), "%s timezone changed from %s to %s", deviceLocationName,
             tzNameShort[deviceDttm.tzIdx], tzNameShort[newTzIdx]);
    message_log(INFO, logBuf);
    activity_log(logBuf);

    clockSwTz        = newTzIdx;
    deviceDttm.tzIdx = newTzIdx;

    if (!prefDisplay.putUChar(NVS_CLOCK_TZ, newTzIdx)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }

  }

  if (deviceDttm.tzSync == TZ_SYNC_SWITCH) {
    tzIdxConfig = newTzIdx;
  }

  if (clockMode == CLOCK_MASTER) {
    udp_data_dttm_send();
  }

}


// ####################################################################################################
// Save display time settings to NVS
// ####################################################################################################

void save_config_display_time(void) {

  char logBuf[LOG_BUF_LEN];

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
      message_log(ERROR, logBuf);
      return;  
  }

  if (deviceDttm.dstSync != dstSyncConfig) {
    save_dst_sync();
  }

  if ((deviceDttm.tzIdx != tzIdxConfig) || (deviceDttm.tzSync != tzSyncConfig)) {
    save_tz(tzSyncConfig, tzIdxConfig);
  }

  prefDisplay.end();

}


// ####################################################################################################
// Save display output settings to NVS
// ####################################################################################################

void save_config_display_outputs(void) {

  char logBuf[LOG_BUF_LEN];

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
    return;  
  }

  if (!prefDisplay.putUChar(NVS_DISPLAY_BUZZER_MODE,    buzzerModeConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }
  if (!prefDisplay.putUChar(NVS_DISPLAY_BUZZER_TRIGGER, buzzerTriggerConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }
  if (!prefDisplay.putUChar(NVS_DISPLAY_RELAY_MODE,     relayModeConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }
  if (!prefDisplay.putUChar(NVS_DISPLAY_RELAY_TRIGGER,  relayTriggerConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

  buzzerMode    = buzzerModeConfig;
  buzzerTrigger = buzzerTriggerConfig;
  relayMode     = relayModeConfig;
  relayTrigger  = relayTriggerConfig;

  prefDisplay.end();

}


// ####################################################################################################
// Save display settings to NVS
// ####################################################################################################

void save_config_display(void) {

  char logBuf[LOG_BUF_LEN];

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
    return;  
  }

  if (!prefDisplay.putUChar(NVS_DISPLAY_BACKLITE_MINIMUM, displayBackliteMinimumConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_DISPLAY_BACKLITE_MINIMUM,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }
  if (!prefDisplay.putUChar(NVS_DISPLAY_TIMEOUT, displayTimeoutConfig)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_DISPLAY_TIMEOUT,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

  displayBackliteMinimum = displayBackliteMinimumConfig;
  displayTimeout         = displayTimeoutConfig;

  prefDisplay.end();

}


// ####################################################################################################
// Save DST sync configuraiton
// ####################################################################################################

void save_dst_sync(void) {

  char logBuf[LOG_BUF_LEN];


  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
      message_log(ERROR, logBuf);
      return;  
  }

  if (deviceDttm.dstSync == dstSyncConfig) {
    return;
  }

  snprintf(logBuf, sizeof(logBuf), "%s DST sync changed from %s to %s", deviceLocationName,
           DST_SYNC_NAMES[deviceDttm.dstSync ], DST_SYNC_NAMES[dstSyncConfig]);
  message_log(INFO, logBuf);
  activity_log(logBuf);

  deviceDttm.dstSync = dstSyncConfig;
  if (!prefDisplay.putUChar(NVS_CLOCK_DST_SYNC, deviceDttm.dstSync)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST_SYNC,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

  if (deviceDttm.dstSync == DST_SYNC_MASTER) {
    deviceDttm.dst = deviceDttm.dstMaster;
  }
  else if (deviceDttm.dstSync == DST_SYNC_ON) {
    deviceDttm.dst = true;
  }
  else if (deviceDttm.dstSync == DST_SYNC_OFF) {
    deviceDttm.dst = false;
  }

  if (clockMode == CLOCK_MASTER) {
    udp_data_dttm_send();
  }

  prefDisplay.end();

}


// ####################################################################################################
// Display backlite minimum increase
// ####################################################################################################

void backlite_minimum_increment(void) {

  if (displayBackliteMinimumConfig > LCD_BACKLITE_KNEE) {
    if ((displayBackliteMinimumConfig + LCD_BACKLITE_INCR_LARGE) > LCD_BACKLITE_MAXIMUM) {
      displayBackliteMinimumConfig = LCD_BACKLITE_MAXIMUM;
    }
    else {
      displayBackliteMinimumConfig = displayBackliteMinimumConfig + LCD_BACKLITE_INCR_LARGE;
    }
  }
  else {
    if ((displayBackliteMinimumConfig + LCD_BACKLITE_INCR_SMALL) > LCD_BACKLITE_MAXIMUM) {
      displayBackliteMinimumConfig = LCD_BACKLITE_MAXIMUM;
    }
    else {
      displayBackliteMinimumConfig = displayBackliteMinimumConfig + LCD_BACKLITE_INCR_SMALL;
    }
  }

  // Adjust backlite if it is less than the new minimum
  if (displayBacklite < displayBackliteMinimumConfig) {
    displayBacklite = displayBackliteMinimumConfig;
  }

}


// ####################################################################################################
// Display backlite minimum decrease
// ####################################################################################################

void backlite_minimum_decrement(void) {

  if (displayBackliteMinimumConfig > LCD_BACKLITE_KNEE) {
    if ((displayBackliteMinimumConfig - LCD_BACKLITE_INCR_LARGE) < LCD_BACKLITE_MINIMUM) {
      displayBackliteMinimumConfig = LCD_BACKLITE_MINIMUM;
    }
    else {
      displayBackliteMinimumConfig = displayBackliteMinimumConfig - LCD_BACKLITE_INCR_LARGE;
    }
  }
  else {
    if ((displayBackliteMinimumConfig - LCD_BACKLITE_INCR_SMALL) < LCD_BACKLITE_MINIMUM) {
      displayBackliteMinimumConfig = LCD_BACKLITE_MINIMUM;
    }
    else {
      displayBackliteMinimumConfig = displayBackliteMinimumConfig - LCD_BACKLITE_INCR_SMALL;
    }
  }


}
