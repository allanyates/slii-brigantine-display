// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageEngine.h"
#include "engine.h"
#include "pageDisplayUtilities.h"
#include "touch.h"
#include "pageDisplay.h"
#include "pageConfigEngine.h"
#include <printHelpers.h>        // https://github.com/RobTillaart/printHelpers


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_ENGINE_ENG_HEADER_X      (DISPLAY_LCD_WIDTH / 4)
#define PAGE_ENGINE_GEN_HEADER_X      ((DISPLAY_LCD_WIDTH * 3) / 4)
#define PAGE_ENGINE_ENG_HEADER_Y      (DISPLAY_HEADER_LINE_Y + 15)
#define PAGE_ENGINE_GEN_HEADER_Y      DISPLAY_CONFIG_ENGINE_HEADER_RUN_Y

#define PAGE_ENGINE_ENG_HOUR_METER_X  (PAGE_ENGINE_ENG_HEADER_X - (ENGINE_HOUR_METER_WIDTH / 2))
#define PAGE_ENGINE_GEN_HOUR_METER_X  (PAGE_ENGINE_GEN_HEADER_X - (ENGINE_HOUR_METER_WIDTH / 2))
#define PAGE_ENGINE_ENG_HOUR_METER_Y  (PAGE_ENGINE_ENG_HEADER_Y  + 30)
#define PAGE_ENGINE_GEN_HOUR_METER_Y  PAGE_ENGINE_ENG_HOUR_METER_Y

#define PAGE_ENGINE_LINE_SPACING      DISPLAY_LINE_INTERVAL
#define PAGE_ENGINE_LINE_Y            DISPLAY_HEADER_LINE_Y
#define PAGE_ENGINE_LINE_1_Y          (PAGE_ENGINE_ENG_HOUR_METER_Y + ENGINE_HOUR_METER_HEIGHT + 20)
#define PAGE_ENGINE_LINE_2_Y          (PAGE_ENGINE_LINE_1_Y         + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_LINE_3_Y          (PAGE_ENGINE_LINE_2_Y         + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_LINE_4_Y          (PAGE_ENGINE_LINE_3_Y         + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_LINE_5_Y          (PAGE_ENGINE_LINE_4_Y         + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_COL_1_INDENT      20
#define PAGE_ENGINE_ENG_COL_1_X       PAGE_ENGINE_COL_1_INDENT
#define PAGE_ENGINE_ENG_COL_2_X       (PAGE_ENGINE_ENG_COL_1_X + 100)
#define PAGE_ENGINE_GEN_COL_1_X       ((DISPLAY_LCD_WIDTH / 2) + PAGE_ENGINE_COL_1_INDENT)
#define PAGE_ENGINE_GEN_COL_2_X       ((DISPLAY_LCD_WIDTH / 2) + PAGE_ENGINE_ENG_COL_2_X)
#define PAGE_ENGINE_TIME_FONT         FM9

#define PAGE_ENGINE_ROW_1_Y           (DISPLAY_HEADER_LINE_Y + 15)
#define PAGE_ENGINE_ROW_2_Y           (PAGE_ENGINE_ROW_1_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_3_Y           (PAGE_ENGINE_ROW_2_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_4_Y           (PAGE_ENGINE_ROW_3_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_5_Y           (PAGE_ENGINE_ROW_4_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_6_Y           (PAGE_ENGINE_ROW_5_Y + PAGE_ENGINE_LINE_SPACING + 3)
#define PAGE_ENGINE_ROW_7_Y           (PAGE_ENGINE_ROW_6_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_8_Y           (PAGE_ENGINE_ROW_7_Y + PAGE_ENGINE_LINE_SPACING)
#define PAGE_ENGINE_ROW_9_Y           (PAGE_ENGINE_ROW_8_Y + PAGE_ENGINE_LINE_SPACING)

#define PAGE_ENGINE_HIST_SEP_Y        (PAGE_ENGINE_ROW_5_Y + PAGE_ENGINE_LINE_SPACING)

#define PAGE_ENGINE_COL_1_X           0
#define PAGE_ENGINE_COL_2_X           60
#define PAGE_ENGINE_COL_3_X           160
#define PAGE_ENGINE_COL_4_X           240
#define PAGE_ENGINE_COL_5_X           320
#define PAGE_ENGINE_COL_6_X           400

#define PAGE_ENGINE_HIST_COL_1_X      0
#define PAGE_ENGINE_HIST_COL_2_X      180
#define PAGE_ENGINE_HIST_COL_3_X      300
#define PAGE_ENGINE_HIST_COL_4_X      390

#define PAGE_ENGINE_SPLIT_LINE_START_X (DISPLAY_LCD_WIDTH/2)
#define PAGE_ENGINE_SPLIT_LINE_START_Y PAGE_ENGINE_LINE_Y + 5
#define PAGE_ENGINE_SPLIT_LINE_END_X   PAGE_ENGINE_SPLIT_LINE_START_X
#define PAGE_ENGINE_SPLIT_LINE_END_Y   (DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT - 5)


// ####################################################################################################
// Constants
// ####################################################################################################

const char engineTab1Text[]              = "Overview";
const char engineTab2Text[]              = "Engine";
const char engineTab3Text[]              = "Generator";
const char engineOverviewEngHeaderText[] = "Main Engine Run Hours";
const char engineOverviewGenHeaderText[] = "Generator Run Hours";
const char engineStartText[]             = "Start";
const char engineFinishText[]            = "Finish";
const char engineDurationText[]          = "Duration";
const char engineMaxRpmText[]            = "Max RPM";
const char pageEngineHeaderText[]        = "Main Engine & Generator";


// ####################################################################################################
// Global Variables
// ####################################################################################################


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void display_page_engine_tab_one       (const bool newPage, const bool newTab);
void display_page_engine_tab_two       (const bool newPage, const bool newTab);
void display_page_engine_tab_three     (const bool newPage, const bool newTab);
void touch_page_engine                 (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine          (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_one  (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_two  (const uint32_t xS,const uint32_t yS);
void touch_page_config_engine_tab_three(const uint32_t xS,const uint32_t yS);
void display_engine_time               (const bool valid,const uint32_t timeSecs, uint32_t *timeSecsDisplayed,
                                        const uint16_t x, const uint16_t y, const bool newPage, const bool newTab);


// ####################################################################################################
// Display Page Engine
// ####################################################################################################

void display_page_engine(const bool newPage) {

  bool newTab;

  newTab = false;

  if (newPage) {
    display_draw_header(pageEngineHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(engineTab1Text,engineTab2Text,engineTab3Text,TABS_ONE_BUTTON);
    displayPageTab     = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev = DISPLAY_PAGE_TAB_ONE;
  }

  if (displayPageTab != displayPageTabPrev) {
    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    newTab  = true;
  }

  if (newPage || newTab) {
    message_log(INFO,"call render");
    tab_select_render();
  }

  // Menu button
  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_engine_tab_one(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_engine_tab_two(newPage, newTab);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_engine_tab_three(newPage, newTab);
      break;
  }

}


// ####################################################################################################
// Display Page Engine Tab One - Overview
// ####################################################################################################

void display_page_engine_tab_one(const bool newPage, const bool newTab) {

  char buffer[LOG_BUF_LEN];

  if (newPage || newTab) {
    tft.setFreeFont(DISPLAY_FONT);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(engineOverviewEngHeaderText, PAGE_ENGINE_ENG_HEADER_X, PAGE_ENGINE_ENG_HEADER_Y);
    tft.drawString(engineOverviewGenHeaderText, PAGE_ENGINE_GEN_HEADER_X, PAGE_ENGINE_GEN_HEADER_Y);

    tft.drawLine(PAGE_ENGINE_SPLIT_LINE_START_X, PAGE_ENGINE_SPLIT_LINE_START_Y,
                 PAGE_ENGINE_SPLIT_LINE_END_X,   PAGE_ENGINE_SPLIT_LINE_END_Y,   TFT_WHITE);

    tft.setTextDatum(TL_DATUM);
    tft.drawString("State:",      PAGE_ENGINE_ENG_COL_1_X, PAGE_ENGINE_LINE_1_Y);
    tft.drawString("Run Time:",   PAGE_ENGINE_ENG_COL_1_X, PAGE_ENGINE_LINE_2_Y);
    tft.drawString("Run Hist 1:", PAGE_ENGINE_ENG_COL_1_X, PAGE_ENGINE_LINE_3_Y);
    tft.drawString("Run Hist 2:", PAGE_ENGINE_ENG_COL_1_X, PAGE_ENGINE_LINE_4_Y);
    tft.drawString("Run Hist 3:", PAGE_ENGINE_ENG_COL_1_X, PAGE_ENGINE_LINE_5_Y);

    tft.drawString("State:",      PAGE_ENGINE_GEN_COL_1_X, PAGE_ENGINE_LINE_1_Y);
    tft.drawString("Run Time:",   PAGE_ENGINE_GEN_COL_1_X, PAGE_ENGINE_LINE_2_Y);
    tft.drawString("Run Hist 1:", PAGE_ENGINE_GEN_COL_1_X, PAGE_ENGINE_LINE_3_Y);
    tft.drawString("Run Hist 2:", PAGE_ENGINE_GEN_COL_1_X, PAGE_ENGINE_LINE_4_Y);
    tft.drawString("Run Hist 3:", PAGE_ENGINE_GEN_COL_1_X, PAGE_ENGINE_LINE_5_Y);
  }

   // Engine hour meter reading
  if ((engineCtx.engineHourMeter != engineDisplay.engineHourMeter) || newPage || newTab) {
    engineDisplay.engineHourMeter = engineCtx.engineHourMeter;
    snprintf(buffer,sizeof(buffer),"%07.1f",engineDisplay.engineHourMeter);
    sprHourMeter.fillSprite(0);
    sprHourMeter.drawString(buffer, ENGINE_HOUR_METER_WIDTH / 2, 0);
    sprHourMeter.setBitmapColor(TFT_WHITE, TFT_BLACK);
    sprHourMeter.pushSprite(PAGE_ENGINE_ENG_HOUR_METER_X, PAGE_ENGINE_ENG_HOUR_METER_Y);
  }

   // Generator hour meter reading
  if ((engineCtx.generatorHourMeter != engineDisplay.generatorHourMeter) || newPage || newTab) {
    engineDisplay.generatorHourMeter = engineCtx.generatorHourMeter;
    snprintf(buffer,sizeof(buffer),"%07.1f",engineDisplay.generatorHourMeter);
    sprHourMeter.fillSprite(0);
    sprHourMeter.drawString(buffer, ENGINE_HOUR_METER_WIDTH / 2, 0);
    sprHourMeter.setBitmapColor(TFT_WHITE, TFT_BLACK);
    sprHourMeter.pushSprite(PAGE_ENGINE_GEN_HOUR_METER_X, PAGE_ENGINE_GEN_HOUR_METER_Y);
  }

  if ((engineCtx.engineState != engineDisplay.engineState) || newPage || newTab) {
    engineDisplay.engineState = engineCtx.engineState;
    displayItem.fillSprite(0);
    displayItem.setTextDatum(TL_DATUM);
    displayItem.drawString(engineStateText[engineDisplay.engineState], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_ENGINE_ENG_COL_2_X, PAGE_ENGINE_LINE_1_Y);
  }

  if ((engineCtx.generatorState != engineDisplay.generatorState) || newPage || newTab) {
    engineDisplay.generatorState = engineCtx.generatorState;
    displayItem.fillSprite(0);
    displayItem.setTextDatum(TL_DATUM);
    displayItem.drawString(generatorStateText[engineDisplay.generatorState], 0, 0);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_ENGINE_GEN_COL_2_X, PAGE_ENGINE_LINE_1_Y);
  }

  display_engine_time(engineDisplay.engineRunTimeValid,engineDisplay.engineRunTime,&engineDisplay.engineRunTime,
                      PAGE_ENGINE_ENG_COL_2_X,PAGE_ENGINE_LINE_2_Y,newPage,newTab);
  display_engine_time(engineDisplay.engineRunTimeHist1Valid,engineDisplay.engineRunTimeHist1,&engineDisplay.engineRunTimeHist1,
                      PAGE_ENGINE_ENG_COL_2_X,PAGE_ENGINE_LINE_3_Y,newPage,newTab);
  display_engine_time(engineDisplay.engineRunTimeHist2Valid,engineDisplay.engineRunTimeHist2,&engineDisplay.engineRunTimeHist2,
                      PAGE_ENGINE_ENG_COL_2_X,PAGE_ENGINE_LINE_4_Y,newPage,newTab);
  display_engine_time(engineDisplay.engineRunTimeHist3Valid,engineDisplay.engineRunTimeHist3,&engineDisplay.engineRunTimeHist3,
                      PAGE_ENGINE_ENG_COL_2_X,PAGE_ENGINE_LINE_5_Y,newPage,newTab);

  display_engine_time(engineDisplay.generatorRunTimeValid,engineDisplay.generatorRunTime,&engineDisplay.generatorRunTime,
                      PAGE_ENGINE_GEN_COL_2_X,PAGE_ENGINE_LINE_2_Y,newPage,newTab);
  display_engine_time(engineDisplay.generatorRunTimeHist1Valid,engineDisplay.generatorRunTimeHist1,&engineDisplay.generatorRunTimeHist1,
                      PAGE_ENGINE_GEN_COL_2_X,PAGE_ENGINE_LINE_3_Y,newPage,newTab);
  display_engine_time(engineDisplay.generatorRunTimeHist2Valid,engineDisplay.generatorRunTimeHist2,&engineDisplay.generatorRunTimeHist2,
                      PAGE_ENGINE_GEN_COL_2_X,PAGE_ENGINE_LINE_4_Y,newPage,newTab);
  display_engine_time(engineDisplay.generatorRunTimeHist3Valid,engineDisplay.generatorRunTimeHist3,&engineDisplay.generatorRunTimeHist2,
                      PAGE_ENGINE_GEN_COL_2_X,PAGE_ENGINE_LINE_5_Y,newPage,newTab);

}


// ####################################################################################################
// Display Page Engine Tab Two - Main Engine
// ####################################################################################################

void display_page_engine_tab_two(const bool newPage, const bool newTab) {

  char buffer[LOG_BUF_LEN];

  if (newPage || newTab) {
    tft.setFreeFont(DISPLAY_FONT);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("State:",      PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_1_Y);
    tft.drawString("RPM:",        PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_2_Y);
    tft.drawString("Hours:",      PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_3_Y);
    tft.drawString("Battery:",    PAGE_ENGINE_COL_3_X, PAGE_ENGINE_ROW_1_Y);
    tft.drawString("Alternator:", PAGE_ENGINE_COL_3_X, PAGE_ENGINE_ROW_2_Y);
    tft.drawString("Oil:",        PAGE_ENGINE_COL_5_X, PAGE_ENGINE_ROW_1_Y);
    tft.drawString("Water:",      PAGE_ENGINE_COL_5_X, PAGE_ENGINE_ROW_2_Y);


    tft.drawString("Engine On",  PAGE_ENGINE_HIST_COL_1_X, PAGE_ENGINE_ROW_5_Y);
    tft.drawString("Engine Off", PAGE_ENGINE_HIST_COL_2_X, PAGE_ENGINE_ROW_5_Y);
    tft.drawString("Duration",   PAGE_ENGINE_HIST_COL_3_X, PAGE_ENGINE_ROW_5_Y);
    tft.drawString("Max RPM",    PAGE_ENGINE_HIST_COL_4_X, PAGE_ENGINE_ROW_5_Y);

    tft.drawLine(PAGE_ENGINE_HIST_COL_1_X, PAGE_ENGINE_HIST_SEP_Y, PAGE_ENGINE_HIST_COL_1_X + engineHistCol1Width, PAGE_ENGINE_HIST_SEP_Y, TFT_WHITE);
    tft.drawLine(PAGE_ENGINE_HIST_COL_2_X, PAGE_ENGINE_HIST_SEP_Y, PAGE_ENGINE_HIST_COL_2_X + engineHistCol2Width, PAGE_ENGINE_HIST_SEP_Y, TFT_WHITE);
    tft.drawLine(PAGE_ENGINE_HIST_COL_3_X, PAGE_ENGINE_HIST_SEP_Y, PAGE_ENGINE_HIST_COL_3_X + engineHistCol3Width, PAGE_ENGINE_HIST_SEP_Y, TFT_WHITE);
    tft.drawLine(PAGE_ENGINE_HIST_COL_4_X, PAGE_ENGINE_HIST_SEP_Y, PAGE_ENGINE_HIST_COL_4_X + engineHistCol4Width, PAGE_ENGINE_HIST_SEP_Y, TFT_WHITE);

    tft.setFreeFont(FM9);

    tft.drawString("YY-MM-DD HH:MM", PAGE_ENGINE_HIST_COL_1_X, PAGE_ENGINE_ROW_6_Y);
    tft.drawString("HH:MM",          PAGE_ENGINE_HIST_COL_2_X, PAGE_ENGINE_ROW_6_Y);
    tft.drawString("HH:MM",          PAGE_ENGINE_HIST_COL_3_X, PAGE_ENGINE_ROW_6_Y);
    tft.drawString("DDDD",           PAGE_ENGINE_HIST_COL_4_X, PAGE_ENGINE_ROW_6_Y);

  }

  if ((engineCtx.engineState != engineDisplay.engineState) || newPage || newTab) {
    engineDisplay.engineState = engineCtx.engineState;
    displayItemShort.fillSprite(0);
    displayItemShort.setTextDatum(TL_DATUM);
    displayItemShort.drawString(engineStateText[engineDisplay.engineState], 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_2_X, PAGE_ENGINE_ROW_1_Y);
  }

  // Engine state
  if ((engineCtx.engineTachometer != engineDisplay.engineTachometer) || newPage || newTab) {
    engineDisplay.engineTachometer = engineCtx.engineTachometer;
    snprintf(buffer,sizeof(buffer),"%07.1f",engineDisplay.engineTachometer);
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_2_X, PAGE_ENGINE_ROW_2_Y);
  }

  // Engine tachometer / RPM
  if ((engineCtx.engineTachometer != engineDisplay.engineTachometer) || newPage || newTab) {
    engineDisplay.engineTachometer = engineCtx.engineTachometer;
    snprintf(buffer,sizeof(buffer),"%s",csi(engineDisplay.engineTachometer));
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_2_X, PAGE_ENGINE_ROW_3_Y);
  }

  // Engine hour meter reading
  if ((engineCtx.engineHourMeter != engineDisplay.engineHourMeter) || newPage || newTab) {
    engineDisplay.engineHourMeter = engineCtx.engineHourMeter;
    snprintf(buffer,sizeof(buffer),"%07.1f",engineDisplay.engineHourMeter);
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_2_X, PAGE_ENGINE_ROW_3_Y);
  }


  // Engine alternator current
  if ((engineCtx.engineAlternatorCurrent != engineDisplay.engineTachometer) || newPage || newTab) {
    engineDisplay.engineTachometer = engineCtx.engineTachometer;
    snprintf(buffer,sizeof(buffer),"%07.1f A",engineDisplay.engineTachometer);
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(PAGE_ENGINE_COL_5_X, PAGE_ENGINE_ROW_2_Y);
  }

  // Engine oil pressure
  if ((engineCtx.engineOilPressure != engineDisplay.engineOilPressure) || newPage || newTab) {
    engineDisplay.engineOilPressure = engineCtx.engineOilPressure;
    snprintf(buffer,sizeof(buffer),"%07.1f PSI",engineDisplay.engineOilPressure);
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_6_X, PAGE_ENGINE_ROW_1_Y);
  }

  // Engine water temperature
  if ((engineCtx.engineWaterTemperature != engineDisplay.engineWaterTemperature) || newPage || newTab) {
    engineDisplay.engineWaterTemperature = engineCtx.engineWaterTemperature;
    snprintf(buffer,sizeof(buffer),"%07.1f �F",engineDisplay.engineWaterTemperature);
    displayItemShort.fillSprite(0);
    displayItemShort.drawString(buffer, 0, 0);
    displayItemShort.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItemShort.pushSprite(PAGE_ENGINE_COL_6_X, PAGE_ENGINE_ROW_2_Y);
  }


}


// ####################################################################################################
// Display Page Engine Tab Three - Generator
// ####################################################################################################

void display_page_engine_tab_three(const bool newPage, const bool newTab) {

  if (newPage || newTab) {
    tft.setFreeFont(DISPLAY_FONT);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("Oil Pressure:",           PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_1_Y);
    tft.drawString("Battery Voltage:",        PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_2_Y);
    tft.drawString("Alternator Current:",     PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_3_Y);
    tft.drawString("Water Temperature:",      PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_4_Y);
    tft.drawString("Power On:",               PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_5_Y);
    tft.drawString("Running:",                PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_6_Y);
    tft.drawString("Low Oil Pressure:",       PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_7_Y);
    tft.drawString("High Water Temperature:", PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_8_Y);
    tft.drawString("Low Oil Pressure:",       PAGE_ENGINE_COL_1_X, PAGE_ENGINE_ROW_9_Y);
  }


}


// ####################################################################################################
// Display and engine/generator run time
// ####################################################################################################

void display_engine_time(const bool valid,const uint32_t timeSecs, uint32_t *timeSecsDisplayed,
                         const uint16_t x, const uint16_t y, const bool newPage, const bool newTab) {

  char timeFormatted[80];

  if (valid) {
    if ((timeSecs != *timeSecsDisplayed) || newPage || newTab) {
      *timeSecsDisplayed = timeSecs;
      displayItem.fillSprite(0);
      displayItem.setTextDatum(TL_DATUM);
      display_format_seconds(*timeSecsDisplayed, timeFormatted, sizeof(timeFormatted));
      displayItem.drawString(timeFormatted, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(x, y);
    }
  }
  else {
    displayItem.fillSprite(0);
    displayItem.setTextDatum(TL_DATUM);
    displayItem.setFreeFont(PAGE_ENGINE_TIME_FONT);
    displayItem.drawString(engineTimeInvalidText, 0, 0);
    displayItem.setFreeFont(DISPLAY_FONT);
    displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayItem.pushSprite(x, y);
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_ENGINE
// ####################################################################################################

void touch_page_engine(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  return;

}
