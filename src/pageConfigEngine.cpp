// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageConfigEngine.h"
#include "pageEngine.h"
#include "pageDisplay.h"
#include "touch.h"
#include "engine.h"
#include "pageDisplayUtilities.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_CONFIG_ENGINE_SAVE_X              DISPLAY_BUTTON_SAVE_X
#define PAGE_CONFIG_ENGINE_SAVE_Y              DISPLAY_BUTTON_SAVE_Y

#define PAGE_CONFIG_ENGINE_HM_HEADER_RUN_X     (DISPLAY_LCD_WIDTH / 4)
#define PAGE_CONFIG_ENGINE_HM_HEADER_SET_X     ((DISPLAY_LCD_WIDTH * 3) / 4)
#define PAGE_CONFIG_ENGINE_HOUR_METER_RUN_X    (PAGE_CONFIG_ENGINE_HM_HEADER_RUN_X - (ENGINE_HOUR_METER_WIDTH / 2))
#define PAGE_CONFIG_ENGINE_HOUR_METER_SET_X    (PAGE_CONFIG_ENGINE_HM_HEADER_SET_X - (ENGINE_HOUR_METER_WIDTH / 2))

#define PAGE_CONFIG_ENGINE_HEADER_RUN_Y        (DISPLAY_HEADER_LINE_Y          + 15)
#define PAGE_CONFIG_ENGINE_HEADER_SET_Y        PAGE_CONFIG_ENGINE_HEADER_RUN_Y
#define PAGE_CONFIG_ENGINE_HOUR_METER_RUN_Y    (PAGE_CONFIG_ENGINE_HEADER_RUN_Y     + 30)
#define PAGE_CONFIG_ENGINE_HOUR_METER_SET_Y    PAGE_CONFIG_ENGINE_HOUR_METER_RUN_Y

// Centered vertical line splitting the display
#define PAGE_CONFIG_ENGINE_HM_LINE_1_START_X   DISPLAY_LCD_WIDTH / 2
#define PAGE_CONFIG_ENGINE_HM_LINE_1_START_Y   PAGE_CONFIG_ENGINE_HEADER_RUN_Y
#define PAGE_CONFIG_ENGINE_HM_LINE_1_END_X     PAGE_CONFIG_ENGINE_HM_LINE_1_START_X
#define PAGE_CONFIG_ENGINE_HM_LINE_1_END_Y     (PAGE_CONFIG_ENGINE_HOUR_METER_RUN_Y + ENGINE_HOUR_METER_HEIGHT + 10)

// Horizontal line under Hour Meter
#define PAGE_CONFIG_ENGINE_HM_LINE_2_START_X   10
#define PAGE_CONFIG_ENGINE_HM_LINE_2_START_Y   (PAGE_CONFIG_ENGINE_HM_LINE_1_END_Y + 1)
#define PAGE_CONFIG_ENGINE_HM_LINE_2_END_X     (PAGE_CONFIG_ENGINE_HM_LINE_1_END_X - 10)
#define PAGE_CONFIG_ENGINE_HM_LINE_2_END_Y     PAGE_CONFIG_ENGINE_HM_LINE_2_START_Y

#define PAGE_CONFIG_ENGINE_BUTTON_GAP          DISPLAY_BUTTON_SPACING

#define PAGE_CONFIG_ENGINE_BUTTON_1_X          ((DISPLAY_LCD_WIDTH / 2) - (2 * DISPLAY_CONFIG_BUTTON_WIDTH) - DISPLAY_BUTTON_SPACING - PAGE_CONFIG_ENGINE_BUTTON_GAP)
#define PAGE_CONFIG_ENGINE_BUTTON_2_X          (PAGE_CONFIG_ENGINE_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_ENGINE_BUTTON_3_X          PAGE_CONFIG_ENGINE_BUTTON_1_X
#define PAGE_CONFIG_ENGINE_BUTTON_4_X          PAGE_CONFIG_ENGINE_BUTTON_2_X
#define PAGE_CONFIG_ENGINE_BUTTON_5_X          ((DISPLAY_LCD_WIDTH / 2) + PAGE_CONFIG_ENGINE_BUTTON_GAP)
#define PAGE_CONFIG_ENGINE_BUTTON_6_X          (PAGE_CONFIG_ENGINE_BUTTON_5_X + DISPLAY_CONFIG_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_ENGINE_BUTTON_7_X          PAGE_CONFIG_ENGINE_BUTTON_5_X
#define PAGE_CONFIG_ENGINE_BUTTON_8_X          PAGE_CONFIG_ENGINE_BUTTON_6_X
#define PAGE_CONFIG_ENGINE_BUTTON_1_Y          (PAGE_CONFIG_ENGINE_HOUR_METER_RUN_Y + ENGINE_HOUR_METER_HEIGHT + 27)
#define PAGE_CONFIG_ENGINE_BUTTON_2_Y          PAGE_CONFIG_ENGINE_BUTTON_1_Y
#define PAGE_CONFIG_ENGINE_BUTTON_3_Y          (PAGE_CONFIG_ENGINE_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT + DISPLAY_BUTTON_SPACING)
#define PAGE_CONFIG_ENGINE_BUTTON_4_Y          PAGE_CONFIG_ENGINE_BUTTON_3_Y
#define PAGE_CONFIG_ENGINE_BUTTON_5_Y          PAGE_CONFIG_ENGINE_BUTTON_2_Y
#define PAGE_CONFIG_ENGINE_BUTTON_6_Y          PAGE_CONFIG_ENGINE_BUTTON_2_Y
#define PAGE_CONFIG_ENGINE_BUTTON_7_Y          PAGE_CONFIG_ENGINE_BUTTON_3_Y
#define PAGE_CONFIG_ENGINE_BUTTON_8_Y          PAGE_CONFIG_ENGINE_BUTTON_3_Y

#define PAGE_CONFIG_ENGINE_HM_BOX_X            (PAGE_CONFIG_ENGINE_BUTTON_1_X - 5)
#define PAGE_CONFIG_ENGINE_HM_BOX_Y            (PAGE_CONFIG_ENGINE_BUTTON_1_Y - 5)
#define PAGE_CONFIG_ENGINE_HM_BOX_WIDTH        ((DISPLAY_CONFIG_BUTTON_WIDTH * 4) + (DISPLAY_BUTTON_SPACING * 2) + (PAGE_CONFIG_ENGINE_BUTTON_GAP * 2) + 5 + 5)
#define PAGE_CONFIG_ENGINE_HM_BOX_HEIGHT       (DISPLAY_CONFIG_BUTTON_HEIGHT * 2 + DISPLAY_BUTTON_SPACING + 5 + 5)

// Horizontal line pointing out from buttons
#define PAGE_CONFIG_ENGINE_HM_LINE_3_START_X   (PAGE_CONFIG_ENGINE_BUTTON_6_X + DISPLAY_CONFIG_BUTTON_WIDTH + 5)
#define PAGE_CONFIG_ENGINE_HM_LINE_3_START_Y   (PAGE_CONFIG_ENGINE_BUTTON_6_Y + DISPLAY_CONFIG_BUTTON_HEIGHT + (DISPLAY_BUTTON_SPACING/2))
#define PAGE_CONFIG_ENGINE_HM_LINE_3_END_X     (PAGE_CONFIG_ENGINE_HM_LINE_3_START_X + 20)
#define PAGE_CONFIG_ENGINE_HM_LINE_3_END_Y     PAGE_CONFIG_ENGINE_HM_LINE_3_START_Y

// Horizontal line point up from buttons up to Meter Set
#define PAGE_CONFIG_ENGINE_HM_LINE_4_START_X   PAGE_CONFIG_ENGINE_HM_LINE_3_END_X
#define PAGE_CONFIG_ENGINE_HM_LINE_4_START_Y   PAGE_CONFIG_ENGINE_HM_LINE_3_END_Y
#define PAGE_CONFIG_ENGINE_HM_LINE_4_END_X     PAGE_CONFIG_ENGINE_HM_LINE_4_START_X
#define PAGE_CONFIG_ENGINE_HM_LINE_4_END_Y     (PAGE_CONFIG_ENGINE_HM_LINE_1_END_Y + 1)

// Vertical line to right of buttons
#define PAGE_CONFIG_ENGINE_HM_LINE_5_START_X   (PAGE_CONFIG_ENGINE_BUTTON_1_X + (DISPLAY_CONFIG_BUTTON_WIDTH * 4) + (DISPLAY_BUTTON_SPACING * 2) + (PAGE_CONFIG_ENGINE_BUTTON_GAP * 2) + 5)
#define PAGE_CONFIG_ENGINE_HM_LINE_5_START_Y   PAGE_CONFIG_ENGINE_BUTTON_1_Y
#define PAGE_CONFIG_ENGINE_HM_LINE_5_END_X     PAGE_CONFIG_ENGINE_HM_LINE_5_START_X
#define PAGE_CONFIG_ENGINE_HM_LINE_5_END_Y     (PAGE_CONFIG_ENGINE_HM_LINE_5_START_Y + (2*DISPLAY_CONFIG_BUTTON_HEIGHT) + DISPLAY_BUTTON_SPACING)

// Vertical line to left of buttons
#define PAGE_CONFIG_ENGINE_HM_LINE_7_START_X   (PAGE_CONFIG_ENGINE_BUTTON_1_X - 5)
#define PAGE_CONFIG_ENGINE_HM_LINE_7_START_Y   PAGE_CONFIG_ENGINE_HM_LINE_5_START_Y
#define PAGE_CONFIG_ENGINE_HM_LINE_7_END_X     PAGE_CONFIG_ENGINE_HM_LINE_7_START_X
#define PAGE_CONFIG_ENGINE_HM_LINE_7_END_Y     PAGE_CONFIG_ENGINE_HM_LINE_5_END_Y

// Horizontal line under Meter Set
#define PAGE_CONFIG_ENGINE_HM_LINE_6_START_X   (DISPLAY_LCD_WIDTH / 2) + 10
#define PAGE_CONFIG_ENGINE_HM_LINE_6_START_Y   (PAGE_CONFIG_ENGINE_HM_LINE_1_END_Y + 1)
#define PAGE_CONFIG_ENGINE_HM_LINE_6_END_X     (DISPLAY_LCD_WIDTH - 10)
#define PAGE_CONFIG_ENGINE_HM_LINE_6_END_Y     PAGE_CONFIG_ENGINE_HM_LINE_6_START_Y

// Centered vertical line splitting the display
#define PAGE_CONFIG_ENGINE_SPLIT_LINE_START_X  (DISPLAY_LCD_WIDTH/2)
#define PAGE_CONFIG_ENGINE_SPLIT_LINE_START_Y  (SYSTEM_LINE_Y + 5)
#define PAGE_CONFIG_ENGINE_SPLIT_LINE_END_X    SYSTEM_SPLIT_LINE_START_X
#define PAGE_CONFIG_ENGINE_SPLIT_LINE_END_Y    (DISPLAY_LCD_HEIGHT - BUTTON_HEIGHT - 5)

#define PAGE_CONFIG_ENGINE_ADJ_X               (PAGE_CONFIG_ENGINE_BUTTON_1_X - 25)
#define PAGE_CONFIG_ENGINE_ADJ_Y               (PAGE_CONFIG_ENGINE_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT + (DISPLAY_BUTTON_SPACING / 2) - (DISPLAY_FONT_HEIGHT / 2))

#define PAGE_CONFIG_ENGINE_HOUR_METER_MIN      0
#define PAGE_CONFIG_ENGINE_HOUR_METER_MAX      99999.9

// Tab 3
#define PAGE_CONFIG_ENGINE_SETTINGS_1_X  0
#define PAGE_CONFIG_ENGINE_SETTINGS_2_X  280
#define PAGE_CONFIG_ENGINE_SETTINGS_1_Y  (DISPLAY_HEADER_LINE_Y           + 20)
#define PAGE_CONFIG_ENGINE_SETTINGS_2_Y  (PAGE_CONFIG_ENGINE_SETTINGS_1_Y + DISPLAY_LINE_INTERVAL)
#define PAGE_CONFIG_ENGINE_SETTINGS_3_Y  (PAGE_CONFIG_ENGINE_SETTINGS_2_Y + DISPLAY_LINE_INTERVAL)
#define PAGE_CONFIG_ENGINE_SETTINGS_4_Y  (PAGE_CONFIG_ENGINE_SETTINGS_3_Y + DISPLAY_LINE_INTERVAL)


// ####################################################################################################
// Constants
// ####################################################################################################

const char configEngineTab1Text[]                = "Engine";
const char configEngineTab2Text[]                = "Generator";
const char configEngineTab3Text[]                = "Settings";
const char configEngineRunHeaderText[]           = "Engine Run Hour Meter";
const char configEngineSetHeaderText[]           = "Hour Meter Set";
const char configEngineAdjustText[]              = "Adj";
const char configEngineButtonP0Text[]            = "0.1";
const char configEngineButtonP1Text[]            = "1";
const char configEngineButtonP10Text[]           = "10";
const char configEngineButtonP100Text[]          = "100";
const char configEngineButtonM0Text[]            = "0.1";
const char configEngineButtonM1Text[]            = "1";
const char configEngineButtonM10Text[]           = "10";
const char configEngineButtonM100Text[]          = "100";
const char pageConfigEngineHeaderText[]          = "Engine & Generator Configuration";
const char configEngineButtonSaveText[]          = "Save";
const char configEngineEngAltPolesText[]         = "Engine Alternator Poles:";
const char configEngineEngAltPulleyRatioText[]   = "Engine Alternator Pulley Ratio:";
const char configEngineGenAltTemperatureText[]   = "Generator Alternator Temperature:";
const char configEngineEngAltTemperatureText[]   = "Engine Alternator Temperature:";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static bool    pageConfigEngineButtonM0Active;
static bool    pageConfigEngineButtonM1Active;
static bool    pageConfigEngineButtonM10Active;
static bool    pageConfigEngineButtonM100Active;
static bool    pageConfigEngineButtonP0Active;
static bool    pageConfigEngineButtonP1Active;
static bool    pageConfigEngineButtonP10Active;
static bool    pageConfigEngineButtonP100Active;
static float   pageConfigEngineHourMeterConfig;
static float   pageConfigEngineHourMeterConfigDisplayed;
static bool    pageConfigEngineHourMeterChanged;
static bool    pageConfigEngineSaveEnabled;
static bool    pageConfigEngineSaveEnabledDisplay;
static float   pageConfigEngineHourMeterDisplayed;
static bool    pageConfigEngineButtonSaveActive;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void touch_page_PAGE_CONFIG_ENGINE_tab_one    (const uint32_t xS,const uint32_t yS);
void touch_page_PAGE_CONFIG_ENGINE_tab_two    (const uint32_t xS,const uint32_t yS);
void touch_page_PAGE_CONFIG_ENGINE_tab_three  (const uint32_t xS,const uint32_t yS);
void display_page_PAGE_CONFIG_ENGINE_tab_one  (const bool newPage, const bool newTab);
void display_page_PAGE_CONFIG_ENGINE_tab_two  (const bool newPage, const bool newTab);
void display_page_PAGE_CONFIG_ENGINE_tab_three(const bool newPage, const bool newTab);


// ####################################################################################################
// Display Page Engine Configration
// ####################################################################################################

void display_page_config_engine(const bool newPage) {

  char logBuf[LOG_BUF_LEN];
  bool newTab;

  newTab = false;

  if (newPage) {
    display_draw_header(pageConfigEngineHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(configEngineTab1Text,configEngineTab2Text,configEngineTab3Text,TABS_TWO_BUTTON);
    displayPageTab              = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev          = DISPLAY_PAGE_TAB_ONE;
    pageConfigEngineSaveEnabled = false;
  }

  if (displayPageTab != displayPageTabPrev) {
    snprintf(logBuf,sizeof(logBuf),"curr tab %u, new tab %u",displayPageTabPrev,displayPageTab);
    message_log(INFO,logBuf);
    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    newTab  = true;
    message_log(INFO,"new tab");
  }

  if (newPage || newTab) {
    tab_select_render();
  }

  // Menu button
  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  // Save button
  if ((pageConfigEngineSaveEnabled != pageConfigEngineSaveEnabledDisplay) || newPage || newTab) {
    pageConfigEngineSaveEnabledDisplay = pageConfigEngineSaveEnabled;
    if (pageConfigEngineSaveEnabled) {
      display_draw_button(configEngineButtonSaveText,PAGE_CONFIG_ENGINE_SAVE_X,PAGE_CONFIG_ENGINE_SAVE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button(configEngineButtonSaveText,PAGE_CONFIG_ENGINE_SAVE_X,PAGE_CONFIG_ENGINE_SAVE_Y,BUTTON_STATE_GREY);
    }
  }
  if (pageConfigEngineButtonSaveActive) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      display_draw_button(configEngineButtonSaveText,PAGE_CONFIG_ENGINE_SAVE_X,PAGE_CONFIG_ENGINE_SAVE_Y,BUTTON_STATE_ACTIVE);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      display_draw_button(configEngineButtonSaveText,PAGE_CONFIG_ENGINE_SAVE_X,PAGE_CONFIG_ENGINE_SAVE_Y,BUTTON_STATE_GREY);
      pageConfigEngineButtonSaveActive = false;
    }
  }

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_PAGE_CONFIG_ENGINE_tab_one(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_PAGE_CONFIG_ENGINE_tab_two(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_PAGE_CONFIG_ENGINE_tab_three(newPage, newTab);
      break;
  }
}


// ####################################################################################################
// Display Page Engine Configration Tab One - Main Engine
//
// Current hour meter reading only originates from display in engine room
// Any display can set a new starting point; broadcast back to engine room display
// ####################################################################################################

void display_page_PAGE_CONFIG_ENGINE_tab_one(const bool newPage, const bool newTab) {

  char buffer[LOG_BUF_LEN];

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(configEngineRunHeaderText, PAGE_CONFIG_ENGINE_HM_HEADER_RUN_X, PAGE_CONFIG_ENGINE_HEADER_RUN_Y);
    tft.drawString(configEngineSetHeaderText, PAGE_CONFIG_ENGINE_HM_HEADER_SET_X, PAGE_CONFIG_ENGINE_HEADER_SET_Y);

    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_1_START_X, PAGE_CONFIG_ENGINE_HM_LINE_1_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_1_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_1_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_2_START_X, PAGE_CONFIG_ENGINE_HM_LINE_2_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_2_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_2_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_3_START_X, PAGE_CONFIG_ENGINE_HM_LINE_3_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_3_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_3_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_4_START_X, PAGE_CONFIG_ENGINE_HM_LINE_4_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_4_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_4_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_5_START_X, PAGE_CONFIG_ENGINE_HM_LINE_5_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_5_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_5_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_6_START_X, PAGE_CONFIG_ENGINE_HM_LINE_6_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_6_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_6_END_Y,   TFT_WHITE);
    tft.drawLine(PAGE_CONFIG_ENGINE_HM_LINE_7_START_X, PAGE_CONFIG_ENGINE_HM_LINE_7_START_Y,
                 PAGE_CONFIG_ENGINE_HM_LINE_7_END_X,   PAGE_CONFIG_ENGINE_HM_LINE_7_END_Y,   TFT_WHITE);

    display_draw_button(configEngineButtonSaveText, PAGE_CONFIG_ENGINE_SAVE_X, PAGE_CONFIG_ENGINE_SAVE_Y, BUTTON_STATE_GREY);

    pageConfigEngineSaveEnabled      = false;
    pageConfigEngineButtonM0Active   = false;
    pageConfigEngineButtonM1Active   = false;
    pageConfigEngineButtonM10Active  = false;
    pageConfigEngineButtonM100Active = false;
    pageConfigEngineButtonP0Active   = false;
    pageConfigEngineButtonP1Active   = false;
    pageConfigEngineButtonP10Active  = false;
    pageConfigEngineButtonP100Active = false;
    pageConfigEngineHourMeterChanged = false;

    display_config_button(configEngineButtonM0Text,   PAGE_CONFIG_ENGINE_BUTTON_1_X, PAGE_CONFIG_ENGINE_BUTTON_1_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_DOWN);
    display_config_button(configEngineButtonM1Text,   PAGE_CONFIG_ENGINE_BUTTON_2_X, PAGE_CONFIG_ENGINE_BUTTON_2_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_DOWN);
    display_config_button(configEngineButtonM10Text,  PAGE_CONFIG_ENGINE_BUTTON_3_X, PAGE_CONFIG_ENGINE_BUTTON_3_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_DOWN);
    display_config_button(configEngineButtonM100Text, PAGE_CONFIG_ENGINE_BUTTON_4_X, PAGE_CONFIG_ENGINE_BUTTON_4_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_DOWN);
    display_config_button(configEngineButtonP0Text,   PAGE_CONFIG_ENGINE_BUTTON_5_X, PAGE_CONFIG_ENGINE_BUTTON_5_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_UP);
    display_config_button(configEngineButtonP1Text,   PAGE_CONFIG_ENGINE_BUTTON_6_X, PAGE_CONFIG_ENGINE_BUTTON_6_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_UP);
    display_config_button(configEngineButtonP10Text,  PAGE_CONFIG_ENGINE_BUTTON_7_X, PAGE_CONFIG_ENGINE_BUTTON_7_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_UP);
    display_config_button(configEngineButtonP100Text, PAGE_CONFIG_ENGINE_BUTTON_8_X, PAGE_CONFIG_ENGINE_BUTTON_8_Y, BUTTON_MODE_INACTIVE, ARROW_MODE_UP);

    //displayValCol2.drawXBitmap((displayCol2Width / 2) - (BITMAP_CHECKMARK_WIDTH / 2), 0,
    //                           bitmapCheckmark, BITMAP_CHECKMARK_WIDTH, BITMAP_CHECKMARK_HEIGHT, 1);

    tft.drawString(configEngineAdjustText,PAGE_CONFIG_ENGINE_ADJ_X,PAGE_CONFIG_ENGINE_ADJ_Y);

  }

  // Current hour meter reading
  if ((engineCtx.engineHourMeter != pageConfigEngineHourMeterDisplayed) || newPage || newTab) {
    pageConfigEngineHourMeterDisplayed = engineCtx.engineHourMeter;
    snprintf(buffer,sizeof(buffer),"%07.1f",pageConfigEngineHourMeterDisplayed);
    message_log(INFO,buffer);
    sprHourMeter.fillSprite(0);
    sprHourMeter.drawString(buffer, ENGINE_HOUR_METER_WIDTH / 2, 0);
    sprHourMeter.setBitmapColor(TFT_WHITE, TFT_BLACK);
    sprHourMeter.pushSprite(PAGE_CONFIG_ENGINE_HOUR_METER_RUN_X, PAGE_CONFIG_ENGINE_HOUR_METER_RUN_Y);
    if (!pageConfigEngineHourMeterChanged) {
      sprHourMeter.setBitmapColor(DISPLAY_BUTTON_COLOUR_GREY, TFT_BLACK);
      sprHourMeter.pushSprite(PAGE_CONFIG_ENGINE_HOUR_METER_SET_X, PAGE_CONFIG_ENGINE_HOUR_METER_SET_Y);
      pageConfigEngineHourMeterConfig = pageConfigEngineHourMeterDisplayed;
    }
  }

  if (pageConfigEngineHourMeterChanged) {
    if (pageConfigEngineHourMeterConfig != pageConfigEngineHourMeterConfigDisplayed) {
      pageConfigEngineHourMeterConfigDisplayed = pageConfigEngineHourMeterConfig;
      snprintf(buffer,sizeof(buffer),"%07.1f",pageConfigEngineHourMeterConfigDisplayed);
      sprHourMeter.fillSprite(0);
      sprHourMeter.drawString(buffer, ENGINE_HOUR_METER_WIDTH / 2, 0);
      sprHourMeter.setBitmapColor(TFT_WHITE, TFT_BLACK);
      sprHourMeter.pushSprite(PAGE_CONFIG_ENGINE_HOUR_METER_SET_X, PAGE_CONFIG_ENGINE_HOUR_METER_SET_Y);
    }
  }

  display_config_button_pulse(configEngineButtonM0Text,   PAGE_CONFIG_ENGINE_BUTTON_1_X, PAGE_CONFIG_ENGINE_BUTTON_1_Y, &pageConfigEngineButtonM0Active);
  //display_config_button_pulse(configEngineButtonM1Text,   PAGE_CONFIG_ENGINE_BUTTON_2_X, PAGE_CONFIG_ENGINE_BUTTON_2_Y, &pageConfigEngineButtonM1Active);
  //display_config_button_pulse(configEngineButtonM10Text,  PAGE_CONFIG_ENGINE_BUTTON_3_X, PAGE_CONFIG_ENGINE_BUTTON_3_Y, &pageConfigEngineButtonM10Active);
  //display_config_button_pulse(configEngineButtonM100Text, PAGE_CONFIG_ENGINE_BUTTON_4_X, PAGE_CONFIG_ENGINE_BUTTON_4_Y, &pageConfigEngineButtonM100Active);
  //display_config_button_pulse(configEngineButtonP0Text,   PAGE_CONFIG_ENGINE_BUTTON_5_X, PAGE_CONFIG_ENGINE_BUTTON_5_Y, &pageConfigEngineButtonP0Active);
  //display_config_button_pulse(configEngineButtonP1Text,   PAGE_CONFIG_ENGINE_BUTTON_6_X, PAGE_CONFIG_ENGINE_BUTTON_6_Y, &pageConfigEngineButtonP1Active);
  //display_config_button_pulse(pageConfigEngineButtonP10Text,  PAGE_CONFIG_ENGINE_BUTTON_7_X, PAGE_CONFIG_ENGINE_BUTTON_7_Y, &pageConfigEngineButtonP10Active);
  //display_config_button_pulse(pageConfigEngineButtonP100Text, PAGE_CONFIG_ENGINE_BUTTON_8_X, PAGE_CONFIG_ENGINE_BUTTON_8_Y, &pageConfigEngineButtonP100Active);

}


// ####################################################################################################
// Display Page Engine Configration Tab Two - Generator
// ####################################################################################################

void display_page_PAGE_CONFIG_ENGINE_tab_two(const bool newPage, const bool newTab) {
}


// ####################################################################################################
// Display Page Engine Configration Tab Three - Settings
// ####################################################################################################

void display_page_PAGE_CONFIG_ENGINE_tab_three(const bool newPage, const bool newTab) {

  char valueFormatted[FORMATTED_VALUE_LEN];

  if (newPage || newTab) {

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(configEngineEngAltPolesText,       PAGE_CONFIG_ENGINE_SETTINGS_1_X, PAGE_CONFIG_ENGINE_SETTINGS_1_Y);
    tft.drawString(configEngineEngAltPulleyRatioText, PAGE_CONFIG_ENGINE_SETTINGS_1_X, PAGE_CONFIG_ENGINE_SETTINGS_2_Y);
    tft.drawString(configEngineGenAltTemperatureText, PAGE_CONFIG_ENGINE_SETTINGS_1_X, PAGE_CONFIG_ENGINE_SETTINGS_3_Y);
    tft.drawString(configEngineEngAltTemperatureText, PAGE_CONFIG_ENGINE_SETTINGS_1_X, PAGE_CONFIG_ENGINE_SETTINGS_4_Y);

    snprintf(valueFormatted,sizeof(valueFormatted),"%u",engineCtx.engineAltPoleCount);
    tft.drawString(valueFormatted, PAGE_CONFIG_ENGINE_SETTINGS_2_X, PAGE_CONFIG_ENGINE_SETTINGS_1_Y);

    snprintf(valueFormatted,sizeof(valueFormatted),"%4.2f",engineCtx.engineAltPulleyRatio);
    tft.drawString(valueFormatted, PAGE_CONFIG_ENGINE_SETTINGS_2_X, PAGE_CONFIG_ENGINE_SETTINGS_2_Y);

  }

}


// ####################################################################################################
// Increment/decrement engine hour meter
// ####################################################################################################

void engine_hour_meter_change(const float delta) {

  if (((pageConfigEngineHourMeterConfig + delta) < PAGE_CONFIG_ENGINE_HOUR_METER_MIN) ||
      ((pageConfigEngineHourMeterConfig + delta) > PAGE_CONFIG_ENGINE_HOUR_METER_MAX)) {
    return;
  }

  pageConfigEngineHourMeterConfig += delta;

}


// ####################################################################################################
// Check for button touched
// ####################################################################################################

void touch_page_config_engine(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  // Config Save Button
  if (pageConfigEngineSaveEnabled) {
    if ((xS > PAGE_CONFIG_ENGINE_SAVE_X) && (xS < (PAGE_CONFIG_ENGINE_SAVE_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_CONFIG_ENGINE_SAVE_Y)) {
      message_log(INFO, "...Display config save touched");
      buttonMillis                     = millis();
      buttonActiveDisplay              = false;
      pageConfigEngineButtonSaveActive = true;
      pageConfigEngineSaveEnabled      = false;
      switch (displayPageTab) {
        case DISPLAY_PAGE_TAB_ONE:
          send_data_engine_update(UPDATE_HOUR_METER_ENGINE, pageConfigEngineHourMeterConfig);
          break;
        case DISPLAY_PAGE_TAB_TWO:
          send_data_engine_update(UPDATE_HOUR_METER_GENERATOR, pageConfigEngineHourMeterConfig);
          break;
        case DISPLAY_PAGE_TAB_THREE:
          break;
      }
      return;
    }
  }

  // Tab specific buttons
  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      return touch_page_PAGE_CONFIG_ENGINE_tab_one(xS,yS);
    case DISPLAY_PAGE_TAB_TWO:
      return touch_page_PAGE_CONFIG_ENGINE_tab_two(xS,yS);
    case DISPLAY_PAGE_TAB_THREE:
      return touch_page_PAGE_CONFIG_ENGINE_tab_three(xS,yS);
  }

}


// ####################################################################################################
// Check for button touched - Tab One - Main Engine
// ####################################################################################################

void touch_page_PAGE_CONFIG_ENGINE_tab_one(const uint32_t xS,const uint32_t yS) {

  if (!engineCtx.active && !(environment == ENVIRONMENT_DEVELOPMENT)) {
    return;
  }

  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_1_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_1_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_1_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_1_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine -0.1 touched");
    buttonMillis                 = millis();
    buttonActiveDisplay          = false;
    pageConfigEngineButtonM0Active   = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(-0.1);
    return;
  }

  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_2_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_2_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_2_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_2_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine -1 touched");
    buttonMillis                 = millis();
    buttonActiveDisplay          = false;
    pageConfigEngineButtonM1Active   = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(-1);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_3_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_3_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_3_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_3_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine -10 touched");
    buttonMillis                      = millis();
    buttonActiveDisplay               = false;
    pageConfigEngineButtonM10Active   = true;
    pageConfigEngineSaveEnabled       = true;
    pageConfigEngineHourMeterChanged  = true;
    engine_hour_meter_change(-10);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_4_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_4_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_4_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_4_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine -100 touched");
    buttonMillis                     = millis();
    buttonActiveDisplay              = false;
    pageConfigEngineButtonM100Active = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(-100);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_5_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_5_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_5_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_5_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine +0.1 touched");
    buttonMillis                     = millis();
    buttonActiveDisplay              = false;
    pageConfigEngineButtonP0Active   = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(0.1);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_6_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_6_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_6_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_6_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine +1 touched");
    buttonMillis                     = millis();
    buttonActiveDisplay              = false;
    pageConfigEngineButtonP1Active   = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(1);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_7_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_7_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_7_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_7_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine +10 touched");
    buttonMillis                     = millis();
    buttonActiveDisplay              = false;
    pageConfigEngineButtonP10Active  = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(10);
    return;
  }
  if ((xS > PAGE_CONFIG_ENGINE_BUTTON_8_X) && (xS < (PAGE_CONFIG_ENGINE_BUTTON_8_X + DISPLAY_CONFIG_BUTTON_WIDTH)) &&
      (yS > PAGE_CONFIG_ENGINE_BUTTON_8_Y) && (yS < (PAGE_CONFIG_ENGINE_BUTTON_8_Y + DISPLAY_CONFIG_BUTTON_HEIGHT))) {
    message_log(INFO, "...Config engine +100 touched");
    buttonMillis                     = millis();
    buttonActiveDisplay              = false;
    pageConfigEngineButtonP100Active = true;
    pageConfigEngineSaveEnabled      = true;
    pageConfigEngineHourMeterChanged = true;
    engine_hour_meter_change(100);
    return;
  }

}


// ####################################################################################################
// Check for button touched -  Tab Two - Generator
// ####################################################################################################

void touch_page_PAGE_CONFIG_ENGINE_tab_two(const uint32_t xS,const uint32_t yS) {

}


// ####################################################################################################
// Check for button touched - Tab Three
// ####################################################################################################

void touch_page_PAGE_CONFIG_ENGINE_tab_three(const uint32_t xS,const uint32_t yS) {

}
