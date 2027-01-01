// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "pageClimate.h"
#include "display.h"
#include "fire.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"
#include <TFT_eSPI.h>


// ####################################################################################################
// Constants
// ####################################################################################################

const char climateCol0Header[]          = "Location";
const char climateCol1Header[]          = "Status";
const char climateCol2Header[]          = "Sensor";
const char climateCol3Header[]          = "Temperature";
const char climateCol4Header[]          = "Humidity";
const char climateHeaderText[]          = "Climate";
const char climateFireControllerLabel[] = "Fire Controller:";
const char climateCol0MaxValue[]        = "Midship Mess";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static uint16_t climateCol0Width;
static uint8_t  climateCol1Width;
static uint8_t  climateCol2Width;
static uint8_t  climateCol3Width;
static uint8_t  climateCol4Width;
static float    climateEnvHumidityDisplayed[STATION_COUNT];
static float    climateEnvTemperatureDisplayed[STATION_COUNT];
static bool     climateFireControllerStatusDisplayed;
static uint8_t  climateFireControllerStatusWidth;
static bool     climateFireStationSyncedDisplayed[STATION_COUNT];
static status_t climateEnvDisplayed[STATION_COUNT];
static uint16_t climateCol1X;
static uint16_t climateCol2X;
static uint16_t climateCol3X;
static uint16_t climateCol4X;

static TFT_eSprite climateValCol1 = TFT_eSprite(&tft);
static TFT_eSprite climateValCol2 = TFT_eSprite(&tft);
static TFT_eSprite climateValCol3 = TFT_eSprite(&tft);
static TFT_eSprite climateValCol4 = TFT_eSprite(&tft);


// ####################################################################################################
// Display Page Climate
// ####################################################################################################

void display_page_climate_configure(void) {

  uint8_t i;

  message_log(INFO, "Configuring display page climate...");

  tft.setFreeFont(DISPLAY_FONT);
  climateCol1Width                 = tft.textWidth(climateCol1Header);
  climateCol2Width                 = tft.textWidth(climateCol2Header);
  climateCol3Width                 = tft.textWidth(climateCol3Header);
  climateCol4Width                 = tft.textWidth(climateCol4Header);
  climateFireControllerStatusWidth = tft.textWidth(climateFireControllerLabel) + 5;

  climateCol1X = climateCol0Width + DISPLAY_HEADER_X_INTERVAL;
  climateCol2X = climateCol1X     + climateCol1Width           + DISPLAY_HEADER_X_INTERVAL;
  climateCol3X = climateCol2X     + climateCol2Width           + DISPLAY_HEADER_X_INTERVAL;
  climateCol4X = climateCol3X     + climateCol3Width           + DISPLAY_HEADER_X_INTERVAL;

  climateValCol1.setColorDepth(1);
  climateValCol1.createSprite(climateCol1Width, DISPLAY_FONT_HEIGHT);
  climateValCol1.setTextDatum(TL_DATUM);
  climateValCol1.setFreeFont(DISPLAY_FONT);

  climateValCol2.setColorDepth(1);
  climateValCol2.createSprite(climateCol2Width, DISPLAY_FONT_HEIGHT);
  climateValCol2.setTextDatum(TC_DATUM);
  climateValCol2.setFreeFont(DISPLAY_FONT);

  climateValCol3.setColorDepth(1);
  climateValCol3.createSprite(climateCol3Width, DISPLAY_FONT_HEIGHT);
  climateValCol3.setTextDatum(TR_DATUM);
  climateValCol3.setFreeFont(DISPLAY_FONT);

  climateValCol4.setColorDepth(1);
  climateValCol4.createSprite(climateCol4Width, DISPLAY_FONT_HEIGHT);
  climateValCol4.setTextDatum(TR_DATUM);
  climateValCol4.setFreeFont(DISPLAY_FONT);

  climateCol0Width = 0;
  for (i = 0; i < STATION_COUNT; i++) {
    tft.setFreeFont(DISPLAY_FONT);
    if (tft.textWidth(STATION_SHORT_NAMES[i]) > climateCol0Width) {
      climateCol0Width = tft.textWidth(STATION_SHORT_NAMES[i]);
    }
  }

  message_log(INFO, "...Display page climate configuration complete");

}


// ####################################################################################################
// Display Page Climate
// ####################################################################################################

void display_page_climate(const bool newPage) {

  uint8_t  i;
  char     buffer[LOG_BUF_LEN];
  uint8_t  datum;
  bool     forceStationUpdate;

  tft.setTextDatum(TL_DATUM);
  displayItem.setTextDatum(TL_DATUM);

  if (newPage) {
    display_draw_header(climateHeaderText);
    display_draw_button_menu_inactive();
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (newPage) {
    tft.setTextDatum(TL_DATUM);
    tft.setFreeFont(DISPLAY_FONT);
    tft.setBitmapColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(climateCol0Header, 0, DISPLAY_LINE_1_Y);
    tft.drawString(climateCol1Header, climateCol1X, DISPLAY_LINE_1_Y);
    tft.drawString(climateCol2Header, climateCol2X, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(climateCol3Header, climateCol3X + climateCol3Width / 2, DISPLAY_LINE_1_Y);
    tft.drawString(climateCol4Header, climateCol4X + climateCol4Width / 2, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TL_DATUM);
    tft.drawLine(0,                               DISPLAY_SEPARATOR_Y,
                 climateCol0Width,                DISPLAY_SEPARATOR_Y, TFT_WHITE);
    tft.drawLine(climateCol1X,                    DISPLAY_SEPARATOR_Y,
                 climateCol1X + climateCol1Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);
    tft.drawLine(climateCol2X,                    DISPLAY_SEPARATOR_Y,
                 climateCol2X + climateCol2Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);
    tft.drawLine(climateCol3X,                    DISPLAY_SEPARATOR_Y,
                 climateCol3X + climateCol3Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);
    tft.drawLine(climateCol4X,                    DISPLAY_SEPARATOR_Y,
                 climateCol4X + climateCol4Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);
    tft.drawString(climateFireControllerLabel, 0, DISPLAY_CONTROLLER_STATUS_Y);

    climateFireControllerStatusDisplayed = fireControllerStatus;

  }

  forceStationUpdate = false;

  // Controller status
  if ((fireControllerStatus != climateFireControllerStatusDisplayed) || newPage) {
    climateFireControllerStatusDisplayed = fireControllerStatus;
    forceStationUpdate = true;
    if (fireControllerStatus) {
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueOnline, 0, 0);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.pushSprite(climateFireControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
    }
    else {
      displayItem.fillSprite(0);
      displayItem.drawString(displayValueStatusFail, 0, 0);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.pushSprite(climateFireControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
    }
  }

  datum = DISPLAY_LINE_2_Y;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  for (i = 0; i < STATION_COUNT; i++) {

    if (fireStationInstalled[i] && (fireStationType[i] == STATION_TYPE_LARGE)) {

      if (newPage || forceStationUpdate) {
        tft.drawString(STATION_SHORT_NAMES[i], 0, datum);
      }

      if (fireStationSynced[i]) {

        if (!climateFireStationSyncedDisplayed[i] || newPage || forceStationUpdate) {
          climateFireStationSyncedDisplayed[i] = true;
          climateValCol1.fillSprite(TFT_BLACK);
          climateValCol1.drawString(displayValueOnline, 0, 0);
          climateValCol1.setBitmapColor(TFT_GREEN, TFT_BLACK);
          climateValCol1.pushSprite(climateCol1X, datum - DISPLAY_SPRITE_DELTA_Y);
        }

        if (fireStationEnvSensorInstalled[i] && fireStationEnvReadingValid[i]) {

          if ((climateEnvDisplayed[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
            climateEnvDisplayed[i] = STATUS_INSTALLED;
            climateValCol2.fillSprite(0);
            climateValCol2.drawXBitmap((climateCol2Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                       bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
            climateValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
            climateValCol2.pushSprite(climateCol2X, datum - DISPLAY_SPRITE_DELTA_Y);

            if ((fireStationEnvTemperature[i] != climateEnvTemperatureDisplayed[i]) || newPage || forceStationUpdate) {
              climateEnvTemperatureDisplayed[i] = fireStationEnvTemperature[i];
              snprintf(buffer, sizeof(buffer), "%3.0fC", climateEnvTemperatureDisplayed[i]);
              climateValCol3.fillSprite(0);
              climateValCol3.drawString(buffer, climateCol3Width - 30, 0);
              climateValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
              climateValCol3.pushSprite(climateCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }

            if ((fireStationEnvHumidity[i] != climateEnvHumidityDisplayed[i]) || newPage || forceStationUpdate) {
              climateEnvHumidityDisplayed[i] = fireStationEnvHumidity[i];
              snprintf(buffer, sizeof(buffer), "%3.0f%%", climateEnvHumidityDisplayed[i]);
              climateValCol4.fillSprite(0);
              climateValCol4.drawString(buffer, climateCol4Width - 15, 0);
              climateValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
              climateValCol4.pushSprite(climateCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }

        }
        else {
          if ((climateEnvDisplayed[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            climateEnvDisplayed[i] = STATUS_NOTINSTALLED;
            climateValCol2.fillSprite(0);
            climateValCol2.drawString(displayValueDash, climateCol2Width / 2, 0);
            climateValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
            climateValCol2.pushSprite(climateCol2X, datum - DISPLAY_SPRITE_DELTA_Y);

            climateValCol3.fillSprite(0);
            climateValCol3.drawString(displayValueDash, climateCol3Width / 2, 0);
            climateValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
            climateValCol3.pushSprite(climateCol3X, datum - DISPLAY_SPRITE_DELTA_Y);

            climateValCol4.fillSprite(0);
            climateValCol4.drawString(displayValueDash, climateCol4Width / 2, 0);
            climateValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
            climateValCol4.pushSprite(climateCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }
      }
      else {

        // Not synced
        if (climateFireStationSyncedDisplayed[i] || newPage || forceStationUpdate) {
          climateFireStationSyncedDisplayed[i] = false;
          climateValCol1.setFreeFont(DISPLAY_FONT);
          climateValCol1.fillSprite(0);
          if (fireControllerStatus) {
            climateValCol1.drawString(displayValueOffline, 0, 0);
            climateValCol1.setBitmapColor(TFT_RED, TFT_BLACK);
          }
          else {
            climateValCol1.drawString(displayValueDash, climateCol1Width / 2, 0);
            climateValCol1.setBitmapColor(TFT_WHITE, TFT_BLACK);
          }
          climateValCol1.pushSprite(climateCol1X, datum - DISPLAY_SPRITE_DELTA_Y);

          climateValCol2.fillSprite(0);
          climateValCol2.drawString(displayValueDash, climateCol2Width / 2, 0);
          climateValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
          climateValCol2.pushSprite(climateCol2X, datum - DISPLAY_SPRITE_DELTA_Y);

          climateValCol3.fillSprite(0);
          climateValCol3.drawString(displayValueDash, climateCol3Width / 2, 0);
          climateValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
          climateValCol3.pushSprite(climateCol3X, datum - DISPLAY_SPRITE_DELTA_Y);

          climateValCol4.fillSprite(0);
          climateValCol4.drawString(displayValueDash, climateCol4Width / 2, 0);
          climateValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
          climateValCol4.pushSprite(climateCol4X, datum - DISPLAY_SPRITE_DELTA_Y);

        }
      }
      datum += DISPLAY_LINE_INTERVAL;
    }

  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CLIMATE
// ####################################################################################################

void touch_page_climate(const uint32_t xS,const uint32_t yS) {

  return;
  
}