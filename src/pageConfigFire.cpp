// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "fire.h"
#include "pageConfigFire.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"
#include "pageFire.h"
#include "touch.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_CONFIG_FIRE_BUTTON_RESET_X      DISPLAY_BUTTON_SAVE_X
#define PAGE_CONFIG_FIRE_BUTTON_RESET_Y      DISPLAY_BUTTON_SAVE_Y
#define PAGE_CONFIG_FIRE_BUTTON_WIDTH        DISPLAY_BUTTON_WIDTH
#define PAGE_CONFIG_FIRE_BUTTON_HEIGHT       DISPLAY_BUTTON_HEIGHT
#define PAGE_CONFIG_FIRE_BUTTON_MENU_X       DISPLAY_LCD_WIDTH              - PAGE_CONFIG_FIRE_BUTTON_WIDTH
#define PAGE_CONFIG_FIRE_BUTTON_MENU_Y       DISPLAY_LCD_HEIGHT             - PAGE_CONFIG_FIRE_BUTTON_HEIGHT
#define PAGE_CONFIG_FIRE_BUTTON_SAVE_X       PAGE_CONFIG_FIRE_BUTTON_MENU_X - PAGE_CONFIG_FIRE_BUTTON_WIDTH - DISPLAY_BUTTON_SPACING
#define PAGE_CONFIG_FIRE_BUTTON_SAVE_Y       PAGE_CONFIG_FIRE_BUTTON_MENU_Y

#define PAGE_CONFIG_FIRE_BUTTON_OPTION_SPACING_X  30
#define PAGE_CONFIG_FIRE_BUTTON_OPTION_SPACING_Y  15
#define PAGE_CONFIG_FIRE_OPT_HEADER_SPACING_Y     20
#define PAGE_CONFIG_FIRE_OPT_BUTTON_SPACING_Y     10

// Tab 1
#define PAGE_CONFIG_FIRE_OPT_1_START_X        0
#define PAGE_CONFIG_FIRE_OPT_1_END_X         (PAGE_CONFIG_FIRE_OPT_1_START_X + (DISPLAY_CONFIG_BUTTON_WIDTH * 2) + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_1_HEADER_Y      (DISPLAY_HEADER_LINE_Y + PAGE_CONFIG_FIRE_OPT_HEADER_SPACING_Y)
#define PAGE_CONFIG_FIRE_OPT_1_HEADER_X      (PAGE_CONFIG_FIRE_OPT_1_START_X + ((PAGE_CONFIG_FIRE_OPT_1_END_X-PAGE_CONFIG_FIRE_OPT_1_START_X)/2))
#define PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X     PAGE_CONFIG_FIRE_OPT_1_START_X
#define PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y    (PAGE_CONFIG_FIRE_OPT_1_HEADER_Y + (DISPLAY_FONT_HEIGHT * 2) + PAGE_CONFIG_FIRE_OPT_BUTTON_SPACING_Y)
#define PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X    (DISPLAY_CONFIG_BUTTON_WIDTH  + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_Y     PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y

#define PAGE_CONFIG_FIRE_OPT_2_START_X       (PAGE_CONFIG_FIRE_OPT_1_END_X + PAGE_CONFIG_FIRE_BUTTON_OPTION_SPACING_X)
#define PAGE_CONFIG_FIRE_OPT_2_END_X         (PAGE_CONFIG_FIRE_OPT_2_START_X + (DISPLAY_CONFIG_BUTTON_WIDTH * 2) + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_2_HEADER_Y       PAGE_CONFIG_FIRE_OPT_1_HEADER_Y
#define PAGE_CONFIG_FIRE_OPT_2_HEADER_X      (PAGE_CONFIG_FIRE_OPT_2_START_X + ((PAGE_CONFIG_FIRE_OPT_2_END_X-PAGE_CONFIG_FIRE_OPT_2_START_X)/2))
#define PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X     PAGE_CONFIG_FIRE_OPT_2_START_X
#define PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_Y     PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y
#define PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X    (PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X   + DISPLAY_CONFIG_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_Y     PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y

#define PAGE_CONFIG_FIRE_OPT_3_START_X        PAGE_CONFIG_FIRE_OPT_1_START_X
#define PAGE_CONFIG_FIRE_OPT_3_END_X         (PAGE_CONFIG_FIRE_OPT_3_START_X + (DISPLAY_CONFIG_BUTTON_WIDTH * 2) + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_3_HEADER_Y      (PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT + PAGE_CONFIG_FIRE_OPT_HEADER_SPACING_Y)
#define PAGE_CONFIG_FIRE_OPT_3_HEADER_X       PAGE_CONFIG_FIRE_OPT_1_HEADER_X
#define PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_X     PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X
#define PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y    (PAGE_CONFIG_FIRE_OPT_3_HEADER_Y + (DISPLAY_FONT_HEIGHT * 2) + PAGE_CONFIG_FIRE_OPT_BUTTON_SPACING_Y)
#define PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_X     PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X
#define PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_Y     PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y

#define PAGE_CONFIG_FIRE_OPT_4_START_X        PAGE_CONFIG_FIRE_OPT_3_END_X + PAGE_CONFIG_FIRE_BUTTON_OPTION_SPACING_X;
#define PAGE_CONFIG_FIRE_OPT_4_END_X         (PAGE_CONFIG_FIRE_OPT_3_END_X + (DISPLAY_CONFIG_BUTTON_WIDTH * 2) + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_FIRE_OPT_4_HEADER_Y       PAGE_CONFIG_FIRE_OPT_3_HEADER_Y
#define PAGE_CONFIG_FIRE_OPT_4_HEADER_X       PAGE_CONFIG_FIRE_OPT_2_HEADER_X
#define PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_X     PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X
#define PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_Y     PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y
#define PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_X     PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X
#define PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_Y     PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y

// Tab 3
#define PAGE_CONFIG_FIRE_SETTINGS_1_X  0
#define PAGE_CONFIG_FIRE_SETTINGS_2_X  235
#define PAGE_CONFIG_FIRE_SETTINGS_1_Y  DISPLAY_HEADER_LINE_Y   + 20
#define PAGE_CONFIG_FIRE_SETTINGS_2_Y  PAGE_CONFIG_FIRE_SETTINGS_1_Y + DISPLAY_LINE_INTERVAL
#define PAGE_CONFIG_FIRE_SETTINGS_3_Y  PAGE_CONFIG_FIRE_SETTINGS_2_Y + DISPLAY_LINE_INTERVAL
#define PAGE_CONFIG_FIRE_SETTINGS_4_Y  PAGE_CONFIG_FIRE_SETTINGS_3_Y + DISPLAY_LINE_INTERVAL


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageConfigFireHeaderText[]            = "Fire Alarm Configuration";

const char fireConfigTab1Text[]                  = "General";
const char fireConfigTab2Text[]                  = "I/O";
const char fireConfigTab3Text[]                  = "Settings";

const char fireConfigButtonAlarmFireText[]       = "Alm Fire";
const char fireConfigButtonAlarmCoText[]         = "Alm CO";
const char fireConfigButtonEnableText[]          = "Enable";
const char fireConfigButtonDisableText[]         = "Disable";
const char fireConfigButtonNoneText[]            = "None";
const char fireConfigButtonFaultText[]           = "Fault";
const char fireConfigButtonAlarmText[]           = "Alarm";
const char fireConfigButtonConfigFireResetText[] = "Reset";
const char fireConfigButtonOutput1Text[]         = "Output #1";
const char fireConfigButtonOutput2Text[]         = "Output #2";

const char fireConfigOption1aText[]              = "Smoke Detector";
const char fireConfigOption1bText[]              = "Auto-Verify";
const char fireConfigOption2aText[]              = "Station Initiated";
const char fireConfigOption2bText[]              = "Silence";
const char fireConfigOption3aText[]              = "All Alarms On";
const char fireConfigOption3bText[]              = "Fire Detected";
const char fireConfigOption4aText[]              = "All Alarms On";
const char fireConfigOption4bText[]              = "CO Detected";
const char fireConfigOption5aText[]              = "Input";
const char fireConfigOption5bText[]              = "#1";
const char fireConfigOption6aText[]              = "Input";
const char fireConfigOption6bText[]              = "#2";
const char fireConfigOption7aText[]              = "Output";
const char fireConfigOption7bText[]              = "#1";
const char fireConfigOption8aText[]              = "Output";
const char fireConfigOption8bText[]              = "#2";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static bool configFireSaveEnabled;
static bool configFireSaveEnabledDisplay;
static bool buttonConfigFireResetActive;
static bool buttonConfigFireSaveActive;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_config_fire_tab_one  (const bool newPage, const bool newTab);
void display_page_config_fire_tab_two  (const bool newPage, const bool newTab);
void display_page_config_fire_tab_three(const bool newPage, const bool newTab);
void touch_page_config_fire_tab_one    (const uint32_t xS,const uint32_t yS);
void touch_page_config_fire_tab_two    (const uint32_t xS,const uint32_t yS);
void touch_page_config_fire_tab_three  (const uint32_t xS,const uint32_t yS);


// ####################################################################################################
// Display Page Fire Configuration
// ####################################################################################################

void display_page_config_fire(const bool newPage) {

  bool    newTab;
  uint8_t i;

  newTab = false;

  if (newPage) {

    displayPageTab     = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev = displayPageTab;

    display_draw_header(pageConfigFireHeaderText);
    display_draw_tabs(fireConfigTab1Text,fireConfigTab2Text,fireConfigTab3Text,TABS_TWO_BUTTON);

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    display_draw_button_menu_inactive();

    if (displayPageTab != DISPLAY_PAGE_TAB_THREE) {
      display_draw_button(displayButtonSave,PAGE_CONFIG_FIRE_BUTTON_SAVE_X, PAGE_CONFIG_FIRE_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
    }

    fireSmokeAutoVerifyConfig         = fireSmokeAutoVerify;
    fireStationInitiatedSilenceConfig = fireStationInitiatedSilence;
    fireAlarmAllFireConfig            = fireAlarmAllFire;
    fireAlarmAllCoConfig              = fireAlarmAllCo;
    for (i = 0; i < IO_COUNT; i++) {
      fireIoModeConfig[i] = fireIoMode[i];
    }
    configFireSaveEnabled        = false;
    configFireSaveEnabledDisplay = false;
    buttonConfigFireResetActive = false;

  }

  if (displayPageTab != displayPageTabPrev) {

    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    fireSmokeAutoVerifyConfig         = fireSmokeAutoVerify;
    fireStationInitiatedSilenceConfig = fireStationInitiatedSilence;
    fireAlarmAllFireConfig            = fireAlarmAllFire;
    fireAlarmAllCoConfig              = fireAlarmAllCo;
    for (i = 0; i < IO_COUNT; i++) {
      fireIoModeConfig[i] = fireIoMode[i];
    }
    newTab = true;

  }

  if (newPage || newTab) {
    tab_select_render();
  }

  if ((configFireSaveEnabled != configFireSaveEnabledDisplay) || newPage || newTab) {
    configFireSaveEnabledDisplay = configFireSaveEnabled;
    if (configFireSaveEnabledDisplay) {
      display_draw_button(displayButtonSave,PAGE_CONFIG_FIRE_BUTTON_SAVE_X,PAGE_CONFIG_FIRE_BUTTON_SAVE_Y,BUTTON_STATE_ACTIVE);
    }
    else {
      display_draw_button(displayButtonSave,PAGE_CONFIG_FIRE_BUTTON_SAVE_X,PAGE_CONFIG_FIRE_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
    }
  }

  if (buttonConfigFireSaveActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(displayButtonSave,PAGE_CONFIG_FIRE_BUTTON_SAVE_X,PAGE_CONFIG_FIRE_BUTTON_SAVE_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      display_draw_button(displayButtonSave,PAGE_CONFIG_FIRE_BUTTON_SAVE_X,PAGE_CONFIG_FIRE_BUTTON_SAVE_Y,BUTTON_STATE_GREY);
      buttonConfigFireSaveActive = false;
    }
  }

  if (buttonConfigFireResetActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(displayButtonReset,PAGE_CONFIG_FIRE_BUTTON_RESET_X,PAGE_CONFIG_FIRE_BUTTON_RESET_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      message_log(INFO, "Resetting fire controller");
      fire_controller_reset();
      buttonConfigFireResetActive = false;
      display_draw_button(displayButtonReset,PAGE_CONFIG_FIRE_BUTTON_RESET_X,PAGE_CONFIG_FIRE_BUTTON_RESET_Y,BUTTON_STATE_INACTIVE);
    }
  }


  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_config_fire_tab_one(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_config_fire_tab_two(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_config_fire_tab_three(newPage, newTab);
      break;
  }

}


// ####################################################################################################
// Display Page Fire Configration Tab One - General
// ####################################################################################################

void display_page_config_fire_tab_one(const bool newPage, const bool newTab) {

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    display_config_labelh2(fireConfigOption1aText, fireConfigOption1bText, PAGE_CONFIG_FIRE_OPT_1_HEADER_X, PAGE_CONFIG_FIRE_OPT_1_HEADER_Y);
    display_config_labelh2(fireConfigOption2aText, fireConfigOption2bText, PAGE_CONFIG_FIRE_OPT_2_HEADER_X, PAGE_CONFIG_FIRE_OPT_2_HEADER_Y);
    display_config_labelh2(fireConfigOption3aText, fireConfigOption3bText, PAGE_CONFIG_FIRE_OPT_3_HEADER_X, PAGE_CONFIG_FIRE_OPT_3_HEADER_Y);
    display_config_labelh2(fireConfigOption4aText, fireConfigOption4bText, PAGE_CONFIG_FIRE_OPT_4_HEADER_X, PAGE_CONFIG_FIRE_OPT_4_HEADER_Y);

  }

  if (fireSmokeAutoVerifyConfig) {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireStationInitiatedSilenceConfig) {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireAlarmAllFireConfig) {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireAlarmAllCoConfig) {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonDisableText, PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_X, PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_Y, BUTTON_MODE_ACTIVE,   ARROW_MODE_NONE);
    display_config_button(fireConfigButtonEnableText,  PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_X, PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

}


// ####################################################################################################
// Display Page Fire Configration Tab Two - I/O
// ####################################################################################################

void display_page_config_fire_tab_two(const bool newPage, const bool newTab) {

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);

    display_config_label2(fireConfigOption5aText, fireConfigOption5bText, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_1_Y);
    display_config_label2(fireConfigOption6aText, fireConfigOption6bText, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_2_Y);
    display_config_label2(fireConfigOption7aText, fireConfigOption7bText, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_3_Y);
    display_config_label2(fireConfigOption8aText, fireConfigOption8bText, DISPLAY_CONFIG_LINE_START_X, DISPLAY_CONFIG_OPT_4_Y);

  }

  if (fireIoModeConfig[0] & (1 << FIRE_IO_MODE_OUTPUT1)) {
    display_config_button(fireConfigButtonOutput1Text, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonOutput1Text, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[0] & (1 << FIRE_IO_MODE_OUTPUT2)) {
    display_config_button(fireConfigButtonOutput2Text, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonOutput2Text, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[0] & (1 << FIRE_IO_MODE_FAULT)) {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[0] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireIoModeConfig[1] & (1 << FIRE_IO_MODE_OUTPUT1)) {
    display_config_button(fireConfigButtonOutput1Text, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonOutput1Text, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[1] & (1 << FIRE_IO_MODE_OUTPUT2)) {
    display_config_button(fireConfigButtonOutput2Text, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonOutput2Text, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[1] & (1 << FIRE_IO_MODE_FAULT)) {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[1] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_4_X, DISPLAY_CONFIG_OPT_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireIoModeConfig[2] & (1 << FIRE_IO_MODE_FAULT)) {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[2] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[2] & (1 << FIRE_IO_MODE_ALARM_CO)) {
    display_config_button(fireConfigButtonAlarmCoText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmCoText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

  if (fireIoModeConfig[3] & (1 << FIRE_IO_MODE_FAULT)) {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonFaultText, DISPLAY_CONFIG_BUTTON_1_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[3] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmFireText, DISPLAY_CONFIG_BUTTON_2_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }
  if (fireIoModeConfig[3] & (1 << FIRE_IO_MODE_ALARM_CO)) {
    display_config_button(fireConfigButtonAlarmCoText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_ACTIVE, ARROW_MODE_NONE);
  }
  else {
    display_config_button(fireConfigButtonAlarmCoText, DISPLAY_CONFIG_BUTTON_3_X, DISPLAY_CONFIG_OPT_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_NONE);
  }

}


// ####################################################################################################
// Display Page Fire Configration Tab Three - Settings
// ####################################################################################################

void display_page_config_fire_tab_three(const bool newPage, const bool newTab) {

  char valueFormatted[FORMATTED_VALUE_LEN];

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);

    tft.drawString("Alarm Timeout:",               PAGE_CONFIG_FIRE_SETTINGS_1_X, PAGE_CONFIG_FIRE_SETTINGS_1_Y);
    tft.drawString("Silence Duration:",            PAGE_CONFIG_FIRE_SETTINGS_1_X, PAGE_CONFIG_FIRE_SETTINGS_2_Y);
    tft.drawString("Auto Verify Silence Duration:",PAGE_CONFIG_FIRE_SETTINGS_1_X, PAGE_CONFIG_FIRE_SETTINGS_3_Y);
    tft.drawString("Auto Verify Duration:",        PAGE_CONFIG_FIRE_SETTINGS_1_X, PAGE_CONFIG_FIRE_SETTINGS_4_Y);

    if (fireAlarmTimeout <= 60) {
     snprintf(valueFormatted, sizeof(valueFormatted), "%ds", fireAlarmTimeout);
    }
    else if (fireAlarmTimeout % 60 == 0) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm", (fireAlarmTimeout / 60) % 60);
    }
    else {
     snprintf(valueFormatted, sizeof(valueFormatted), "%dm %ds", (fireAlarmTimeout / 60) % 60, fireAlarmTimeout % 60);
    }
    tft.drawString(valueFormatted, PAGE_CONFIG_FIRE_SETTINGS_2_X, PAGE_CONFIG_FIRE_SETTINGS_1_Y);

    if (fireSilenceDuration <= 60) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%ds", fireSilenceDuration);
    }
    else if (fireSilenceDuration % 60 == 0) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm", (fireSilenceDuration / 60) % 60);
    }
    else {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm %ds", (fireSilenceDuration / 60) % 60, fireSilenceDuration % 60);
    }
    tft.drawString(valueFormatted, PAGE_CONFIG_FIRE_SETTINGS_2_X, PAGE_CONFIG_FIRE_SETTINGS_2_Y);

    if (fireAutoVerifySilenceDuration <= 60) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%ds", fireAutoVerifySilenceDuration);
    }
    else if (fireAutoVerifySilenceDuration % 60 == 0) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm", (fireAutoVerifySilenceDuration / 60) % 60);
    }
    else {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm %ds", (fireAutoVerifySilenceDuration / 60) % 60, fireAutoVerifySilenceDuration % 60);
    }
    tft.drawString(valueFormatted, PAGE_CONFIG_FIRE_SETTINGS_2_X, PAGE_CONFIG_FIRE_SETTINGS_3_Y);

    if (fireAutoVerifyDuration <= 60) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%ds", fireAutoVerifyDuration);
    }
    else if (fireAutoVerifyDuration % 60 == 0) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm", (fireAutoVerifyDuration / 60) % 60);
    }
    else {
      snprintf(valueFormatted, sizeof(valueFormatted), "%dm %ds", (fireAutoVerifyDuration / 60) % 60, fireAutoVerifyDuration % 60);
    }
    tft.drawString(valueFormatted, PAGE_CONFIG_FIRE_SETTINGS_2_X, PAGE_CONFIG_FIRE_SETTINGS_4_Y);

    display_draw_button(displayButtonReset,PAGE_CONFIG_FIRE_BUTTON_RESET_X,PAGE_CONFIG_FIRE_BUTTON_RESET_Y,BUTTON_STATE_INACTIVE);

  }


}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_FIRE
// ####################################################################################################

void touch_page_config_fire(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  // Must be in read/write mode, not read-only mode to push buttons
  if (deviceModeFire != DEVICE_MODE_FIRE_RW) {
    return;
  }

  // Save button
  if (configFireSaveEnabled) {
    if ((xS > PAGE_CONFIG_FIRE_BUTTON_SAVE_X) && (xS < (PAGE_CONFIG_FIRE_BUTTON_SAVE_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_CONFIG_FIRE_BUTTON_SAVE_Y)) {
      message_log(INFO, "...Fire config save touched");
      buttonMillis                 = millis();
      buttonActiveDisplay          = false;
      buttonConfigFireSaveActive   = true;
      configFireSaveEnabled        = false;
      configFireSaveEnabledDisplay = false;
      send_udp_to_fire_controller_config();
      return;
    }
  }

  // Tab specific buttons
  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      return touch_page_config_fire_tab_one(xS,yS);
    case DISPLAY_PAGE_TAB_TWO:
      return touch_page_config_fire_tab_two(xS,yS);
    case DISPLAY_PAGE_TAB_THREE:
      return touch_page_config_fire_tab_three(xS,yS);
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_FIRE - Tab One (General)
// ####################################################################################################

void touch_page_config_fire_tab_one(const uint32_t xS,const uint32_t yS) {

  if ((xS > PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X) && (xS < (PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_1_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 1 button 1");
    fireSmokeAutoVerifyConfig = false;
    configFireSaveEnabled     = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X) && (xS < (PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_1_BUTTON_2_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 1 button 2");
    fireSmokeAutoVerifyConfig = true;
    configFireSaveEnabled     = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X) && (xS < (PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_2_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 2 button 1");
    fireStationInitiatedSilenceConfig = false;
    configFireSaveEnabled             = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X) && (xS < (PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_2_BUTTON_2_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 2 button 2");
    fireStationInitiatedSilenceConfig = true;
    configFireSaveEnabled             = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_X) && (xS < (PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_3_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 3 button 1");
    fireAlarmAllFireConfig = false;
    configFireSaveEnabled  = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_X) && (xS < (PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_3_BUTTON_2_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 3 button 2");
    fireAlarmAllFireConfig = true;
    configFireSaveEnabled  = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_X) && (xS < (PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_4_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 4 button 1");
    fireAlarmAllCoConfig  = false;
    configFireSaveEnabled = true;
    return;
  }
  if ((xS > PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_X) && (xS < (PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_Y) && (yS < (PAGE_CONFIG_FIRE_OPT_4_BUTTON_2_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab general option 4 button 2");
    fireAlarmAllCoConfig  = true;
    configFireSaveEnabled = true;
    return;
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_FIRE - Tab Two (I/O)
// ####################################################################################################

void touch_page_config_fire_tab_two(const uint32_t xS,const uint32_t yS) {

  // Input #1
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 1 button 1");
    fireIoModeConfig[0] ^=  (1 << FIRE_IO_MODE_OUTPUT1);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 1 button 2");
    fireIoModeConfig[0] ^=  (1 << FIRE_IO_MODE_OUTPUT2);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 1 button 3");
    fireIoModeConfig[0] ^=  (1 << FIRE_IO_MODE_FAULT);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_4_X) && (xS < (DISPLAY_CONFIG_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_1_Y)    && (yS < (DISPLAY_CONFIG_OPT_1_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 1 button 4");
    fireIoModeConfig[0] ^=  (1 << FIRE_IO_MODE_ALARM_FIRE);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }

  // Input #2
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 2 button 1");
    fireIoModeConfig[1] ^=  (1 << FIRE_IO_MODE_OUTPUT1);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 2 button 2");
    fireIoModeConfig[1] ^=  (1 << FIRE_IO_MODE_OUTPUT2);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 2 button 3");
    fireIoModeConfig[1] ^=  (1 << FIRE_IO_MODE_FAULT);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_4_X) && (xS < (DISPLAY_CONFIG_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_2_Y)    && (yS < (DISPLAY_CONFIG_OPT_2_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io input 2 button 4");
    fireIoModeConfig[1] ^=  (1 << FIRE_IO_MODE_ALARM_FIRE);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }

  // Output #1
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 1 button 1");
    fireIoModeConfig[2] ^=  (1 << FIRE_IO_MODE_FAULT);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 1 button 2");
    fireIoModeConfig[2] ^=  (1 << FIRE_IO_MODE_ALARM_FIRE);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_3_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 1 button 3");
    fireIoModeConfig[2] ^=  (1 << FIRE_IO_MODE_ALARM_CO);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
   return;
  }

  // Output #2
  if ((xS > DISPLAY_CONFIG_BUTTON_1_X) && (xS < (DISPLAY_CONFIG_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 2 button 1");
    fireIoModeConfig[3] ^=  (1 << FIRE_IO_MODE_FAULT);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_2_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_4_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 2 button 2");
    fireIoModeConfig[3] ^=  (1 << FIRE_IO_MODE_ALARM_FIRE);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }
  if ((xS > DISPLAY_CONFIG_BUTTON_3_X) && (xS < (DISPLAY_CONFIG_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > DISPLAY_CONFIG_OPT_4_Y)    && (yS < (DISPLAY_CONFIG_OPT_3_Y    + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Fire tab io output 2 button 3");
    fireIoModeConfig[3] ^=  (1 << FIRE_IO_MODE_ALARM_CO);
    if ((fireIoModeConfig[0] != fireIoMode[0]) || (fireIoModeConfig[1] != fireIoMode[1]) ||
        (fireIoModeConfig[2] != fireIoMode[2]) || (fireIoModeConfig[3] != fireIoMode[3])) {
      configFireSaveEnabled = true;
    }
    else {
      configFireSaveEnabled = false;
    }
    return;
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CONFIG_FIRE - Tab Three
// ####################################################################################################

void touch_page_config_fire_tab_three(const uint32_t xS,const uint32_t yS) {

  // Fire controller reset button
  if ((xS > PAGE_CONFIG_FIRE_BUTTON_RESET_X) && (xS < (PAGE_CONFIG_FIRE_BUTTON_RESET_X + DISPLAY_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_FIRE_BUTTON_RESET_Y)) {
    message_log(INFO, "...Fire controller reset button touched");
    buttonMillis                = millis();
    buttonActiveDisplay         = false;
    buttonConfigFireResetActive = true;
    return;
  }

}
