// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <CRC32.h>               // https://github.com/RobTillaart/CRC
#include <TFT_eSPI.h>
#include <Preferences.h>
#include "Free_Fonts.h"
#include "display.h"
#include "pageDisplay.h"
#include "engine.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define ENGINE_NVS_ALTERNATOR_POLE_COUNT_DEFAULT  6
#define ENGINE_HOUR_METER_FONT                    7


// ####################################################################################################
// Constants
// ####################################################################################################

const char *engineStateText[]       = { "Unknown", "Power Off", "Power On", "Running" };
const char *generatorStateText[]    = { "Unknown", "Power Off", "Power On", "Running" };
const char  engineTimeInvalidText[] = "--:--:--";


// ####################################################################################################
// Global Variables
// ####################################################################################################

engineCtx_t     engineCtx;
engineDisplay_t engineDisplay;
engineHistory_t engineHistory;
uint8_t         engineHistCol1Width;
uint8_t         engineHistCol2Width;
uint8_t         engineHistCol3Width;
uint8_t         engineHistCol4Width;
TFT_eSprite     sprHourMeter         = TFT_eSprite(&tft);


// ####################################################################################################
// Configure Engine
// ####################################################################################################

void engine_configure(void) {

  message_log(INFO,"Configure engine & generator...");

  engineCtx.active = false;

  engineCtx.engineState    = ENGINE_STATE_UNKNOWN;
  engineCtx.generatorState = ENGINE_STATE_UNKNOWN;

  // Test data for display formatting development
  engineDisplay.engineRunTimeValid         = false;;
  engineDisplay.engineRunTime              = 0;
  engineDisplay.engineRunTimeHist1Valid    = true;
  engineDisplay.engineRunTimeHist1         = 52;
  engineDisplay.engineRunTimeHist2Valid    = false;
  engineDisplay.engineRunTimeHist2         = 0;
  engineDisplay.engineRunTimeHist3Valid    = false;
  engineDisplay.engineRunTimeHist3         = 0;
  engineDisplay.generatorRunTimeValid      = 0;
  engineDisplay.generatorRunTime           = 0;
  engineDisplay.generatorRunTimeHist1      = 0;
  engineDisplay.generatorRunTimeHist2Valid = true;
  engineDisplay.generatorRunTimeHist2      = 5678;
  engineDisplay.generatorRunTimeHist3Valid = false;
  engineDisplay.generatorRunTimeHist3      = 0;

  engineCtx.engineAltPulleyRatio = 2.35;
  engineCtx.engineAltPoleCount   = 12;

  // Width of engine history columns
  tft.setFreeFont(FM9);
  engineHistCol1Width = tft.textWidth("YY-MM-DD HH:MM");
  tft.setFreeFont(DISPLAY_FONT);
  engineHistCol2Width = tft.textWidth("Engine Off");
  engineHistCol3Width = tft.textWidth("Duration");
  engineHistCol4Width = tft.textWidth("Max RPM");

  sprHourMeter.setColorDepth(1);
  sprHourMeter.createSprite(ENGINE_HOUR_METER_WIDTH,ENGINE_HOUR_METER_HEIGHT);
  sprHourMeter.setTextDatum(TC_DATUM);
  sprHourMeter.setTextFont(ENGINE_HOUR_METER_FONT);

}

// ####################################################################################################
// Get current engine settings from NVS
// ####################################################################################################

void engine_nvs_read(void) {

  char logBuf[LOG_BUF_LEN];

  message_log(INFO, "Read engine NVS settings...");

  if (deviceMode != DEVICE_MODE_ENGINE) {
	  message_log(INFO, "...Not in engine mode, skipping NVS read");
	  return;
  }
  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
      message_log(ERROR, logBuf);
      return;  
  }

  if (!prefDisplay.isKey(ENGINE_NVS_ALTERNATOR_POLE_COUNT)) {
    message_log(INFO, "...Alterator pole count not in NVS; defaulting");
    engineCtx.engineAltPoleCount = ENGINE_NVS_ALTERNATOR_POLE_COUNT_DEFAULT;
    if (!prefDisplay.putUChar(ENGINE_NVS_ALTERNATOR_POLE_COUNT, engineCtx.engineAltPoleCount)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",ENGINE_NVS_ALTERNATOR_POLE_COUNT,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
  }
  else {
    engineCtx.engineAltPoleCount = prefDisplay.getUChar(ENGINE_NVS_ALTERNATOR_POLE_COUNT, ENGINE_NVS_ALTERNATOR_POLE_COUNT_DEFAULT);
    message_log(INFO, "...Alternator pole count retrieved from NVS");
  }

 engineCtx.engineHourMeter = 123.5;

  prefDisplay.end();

}


// ####################################################################################################
// Save current engine settings to NVS
// ####################################################################################################

void engine_nvs_write(void) {

}


// ####################################################################################################
// Send UDP engine data update
// ####################################################################################################

void send_data_engine_update(configEngineDataAction_t action, float hours) {

  msgData_t msgData = {};

  msgData.msgType             = MSG_TYPE_ENGINE_UPDATE;
  msgData.msgEngineUpd.action = action;
  if (action == UPDATE_HOUR_METER_ENGINE) {
    msgData.msgEngineUpd.engineHourMeter = hours;
  }
  else {
    msgData.msgEngineUpd.generatorHourMeter = hours;
  }

  // The engine display applies it directly; any other display sends it there
  if (deviceMode == DEVICE_MODE_ENGINE) {
    engine_hour_meter_set(msgData.msgEngineUpd);
  }
  else {
    brignet::send(msgData);
  }

}


void engine_hour_meter_set(const msgEngineUpd_t &update) {

  if (update.action == UPDATE_HOUR_METER_ENGINE) {
    engineCtx.engineHourMeter = update.engineHourMeter;
  }
  else {
    engineCtx.generatorHourMeter = update.generatorHourMeter;
  }
  message_log(INFO, "Engine hour meter updated");

}


