// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "banner.h"
#include "display.h"
#include "pageDisplay.h"
#include "power.h"
#include "fire.h"
#include "Free_Fonts.h"

// ####################################################################################################
// Definitions
// ####################################################################################################

#define BANNER_INTERVAL_MS  500
#define BANNER_FONT         FSS12


// ####################################################################################################
// Constants
// ####################################################################################################

const char bannerAlarmText[]        = "Fire Alarm";
const char bannerFaultText[]        = "Fire Fault";
const char bannerSilenceText[]      = "Fire Detector Silenced";
const char bannerLowSoCText[]       = "Main Battery Low State-of-Charge";
const char bannerLowVoltText[]      = "Main Bus Undervolt";
const char bannerBattClockLowText[] = "Clock Battery Undervolt";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static uint32_t  bannerMillis;
static bool      bannerBlink;
bannerState_t    bannerState;
bannerMode_t     bannerMode;
TFT_eSprite      spriteBanner = TFT_eSprite(&tft);


// ####################################################################################################
// Configure Banner
// ####################################################################################################

void banner_configure(void) {

  spriteBanner.setColorDepth(1);
  spriteBanner.createSprite(BANNER_WIDTH,BANNER_HEIGHT);
  spriteBanner.setFreeFont(BANNER_FONT);
  spriteBanner.setTextDatum(MC_DATUM);

}


// ####################################################################################################
// Initialise Banner
// ####################################################################################################

void banner_initialise() {

  bannerState = BANNER_STATE_NONE;
  bannerMode  = BANNER_MODE_NONE;
  bannerBlink = true;

}


// ####################################################################################################
// Display Banner
// ####################################################################################################

void banner_display(const uint16_t x,const uint16_t y) {

  uint32_t currentMillis;

  if (fireFault || fireAlarm || fireSilenceTimerActive ||
      powerCtx.batteryLowSoCAlarm || powerCtx.batteryLowVoltageAlarm) {

    // Erase power message
    if (bannerMode == BANNER_MODE_POWER) {
      spriteBanner.fillSprite(0);
      spriteBanner.setBitmapColor(TFT_WHITE, TFT_BLACK);
      spriteBanner.pushSprite(x, y);
    }

    bannerMode = BANNER_DEVICE_MODE_FIRE;

    // Blinking logic
    currentMillis = millis();
    if ((currentMillis - bannerMillis) > BANNER_INTERVAL_MS) {
      bannerMillis = currentMillis;
      spriteBanner.fillSprite(0);
      if (bannerBlink) {
        bannerBlink = false;
        spriteBanner.setTextDatum(MC_DATUM);
        if (fireAlarm && (bannerState != BANNER_STATE_ALARM) && (deviceMode == DEVICE_MODE_FIRE)) {
          spriteBanner.setFreeFont(BANNER_FONT);
          spriteBanner.drawString(bannerAlarmText, BANNER_WIDTH / 2, BANNER_HEIGHT / 2);
          spriteBanner.setBitmapColor(TFT_RED, TFT_BLACK);
          spriteBanner.pushSprite(x, y);
          bannerState = BANNER_STATE_ALARM;
        }
        else if (fireFault && (bannerState != BANNER_STATE_FAULT) && (deviceMode == DEVICE_MODE_FIRE)) {
          spriteBanner.setFreeFont(BANNER_FONT);
          spriteBanner.drawString(bannerFaultText, BANNER_WIDTH / 2, BANNER_HEIGHT / 2);
          spriteBanner.setBitmapColor(TFT_RED, TFT_BLACK);
          spriteBanner.pushSprite(x, y);
          bannerState = BANNER_STATE_FAULT;
        }
        else if (fireSilenceTimerActive && (bannerState != BANNER_STATE_SILENCE) && (deviceMode == DEVICE_MODE_FIRE)) {
          spriteBanner.setFreeFont(BANNER_FONT);
          spriteBanner.drawString(bannerSilenceText, BANNER_WIDTH / 2, BANNER_HEIGHT / 2);
          spriteBanner.setBitmapColor(TFT_ORANGE, TFT_BLACK);
          spriteBanner.pushSprite(x, y);
          bannerState = BANNER_STATE_SILENCE;
        }
      }
      else if (powerCtx.batteryLowSoCAlarmValid && powerCtx.batteryLowSoCAlarm && (bannerState != BANNER_STATE_LOWSOC)) {
        spriteBanner.setFreeFont(BANNER_FONT);
        spriteBanner.drawString(bannerLowSoCText, BANNER_WIDTH / 2, BANNER_HEIGHT / 2);
        spriteBanner.setBitmapColor(TFT_ORANGE, TFT_BLACK);
        spriteBanner.pushSprite(x, y);
        bannerState = BANNER_STATE_LOWSOC;
      }
      else if (powerCtx.batteryLowVoltageAlarmValid && powerCtx.batteryLowVoltageAlarm && (bannerState != BANNER_STATE_LOWVOLT)) {
        spriteBanner.setFreeFont(BANNER_FONT);
        spriteBanner.drawString(bannerLowVoltText, BANNER_WIDTH / 2, BANNER_HEIGHT / 2);
        spriteBanner.setBitmapColor(TFT_ORANGE, TFT_BLACK);
        spriteBanner.pushSprite(x, y);
        bannerState = BANNER_STATE_LOWVOLT;
      }
      else {
        spriteBanner.setBitmapColor(TFT_WHITE, TFT_BLACK);
        spriteBanner.pushSprite(x, y);
        bannerBlink = true;
        bannerState = BANNER_STATE_NONE;
      }
    }
  }
  else {
    if (bannerState != BANNER_STATE_NONE) {
      spriteBanner.fillSprite(0);
      spriteBanner.setBitmapColor(TFT_WHITE, TFT_BLACK);
      spriteBanner.pushSprite(x, y);
      bannerState = BANNER_STATE_NONE;
    }
    if (bannerMode == BANNER_DEVICE_MODE_FIRE) {
      bannerMode = BANNER_MODE_POSTFIRE;
    }
  }

}