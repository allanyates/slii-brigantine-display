// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "activityLog.h"
#include "fire.h"
#include "pageDisplayUtilities.h"
#include "modbusServer.h"
#include "pageDisplay.h"
#include <WiFiMulti.h>


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_FIRE_ITEM_WIDTH               70
#define PAGE_FIRE_ITEM_HEIGHT              DISPLAY_FONT_HEIGHT
#define FIRE_CONTROLLER_STATUS_TIMEOUT_MS  5000


// ####################################################################################################
// Constants
// ####################################################################################################

const char* enbDisText[] = {
  "Disable",
  "Enable"
};

const char displayValueStatusFail[] = "Offline";
// https://xbm.jazzychad.net/
const unsigned char bitmapCheckmark[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0xc0, 0x00, 0xe0,
  0x00, 0x70, 0x00, 0x38, 0x00, 0x1c, 0x00, 0x0e, 0x06, 0x07, 0x8e, 0x03,
  0xdc, 0x01, 0xf8, 0x00, 0x70, 0x00, 0x20, 0x00
};


// ####################################################################################################
// Global Variables
// ####################################################################################################

bool            fireStationEnvSensorInstalled[STATION_COUNT];
bool            fireStationEnvReadingValid[STATION_COUNT];
float           fireStationEnvTemperature[STATION_COUNT];
float           fireStationEnvHumidity[STATION_COUNT];
bool            fireStationInstalled[STATION_COUNT];
bool            fireStationType[STATION_COUNT];
bool            fireStationSynced[STATION_COUNT];
bool            fireStationSmokeInstalled[STATION_COUNT];
bool            fireStationCoInstalled[STATION_COUNT];
bool            fireStationHeatInstalled[STATION_COUNT];
bool            fireStationSmokeAlarm[STATION_COUNT];
bool            fireStationSmokeFault[STATION_COUNT];
bool            fireStationCoAlarm[STATION_COUNT];
bool            fireStationCoFault[STATION_COUNT];
bool            fireStationHeatAlarm[STATION_COUNT];
bool            fireStationSilenced[STATION_COUNT];
bool            fireStationVerify[STATION_COUNT];

bool            fireFault;
bool            fireAlarm;
firePwrStatus_t firePwrStatPri;
firePwrStatus_t firePwrStatAlt;
TimerHandle_t   fireControllerStatusTimer;
uint16_t        fireIoModeConfig[IO_COUNT];
bool            fireSmokeAutoVerify;
bool            fireControllerStatus;
bool            fireSilenceTimerActive;
bool            fireControllerFirstConnect;
bool            smokeActionEnable;
bool            coActionEnable;
bool            fireControllerStatusPrev;
uniqueId_t      fireNewFault;
uniqueId_t      fireNewAlarm;
uniqueId_t      fireNewSilence;
uniqueId_t      fireNewVerify;
bool            fireNoFault;
bool            fireNoAlarm;
uniqueId_t      fireNewFaultPrev;
uniqueId_t      fireNewAlarmPrev;
uniqueId_t      fireNewSilencePrev;
uniqueId_t      fireNewVerifyPrev;
bool            fireNoFaultPrev;
bool            fireNoAlarmPrev;
uint16_t        fireAlarmTimeout;
uint16_t        fireSilenceDuration;
uint16_t        fireAutoVerifySilenceDuration;
uint16_t        fireAutoVerifyDuration;
fireTimer_t     fireSilenceTimer;
bool            firePowerPrimary;
bool            firePowerAlternate;
bool            fireStationInitiatedSilence;
fireTimer_t     fireAutoVerifyTimer;
fireTimer_t     fireAlarmTimer;
float           fireCurrent3v;
float           fireCurrent5v;
float           fireCurrent12v;
uint16_t        fireIoMode[IO_COUNT];
bool            fireAlarmAllFire;
bool            fireAlarmAllCo;
bool            fireAlarmTimerActive;
bool            fireAutoVerifyTimerActive;
bool            fireAlarmAllFireConfig;
bool            fireAlarmAllCoConfig;
bool            fireStationInitiatedSilenceConfig;
bool            fireSmokeAutoVerifyConfig;
TFT_eSprite     displayButtonOption  = TFT_eSprite(&tft);;
TFT_eSprite     displayButtonOption2 = TFT_eSprite(&tft);;
TFT_eSprite     displayFire          = TFT_eSprite(&tft);;
TFT_eSprite     displayItemFire      = TFT_eSprite(&tft);


// ####################################################################################################
// Function Prototypes
// ####################################################################################################



// ####################################################################################################
// Configure Fire
// ####################################################################################################

void fire_configure(void) {

  firePwrStatPri             = FIRE_POWER_OFFLINE;
  firePwrStatAlt             = FIRE_POWER_OFFLINE;
  fireControllerStatus       = false;
  fireControllerFirstConnect = true;
  smokeActionEnable          = false;
  coActionEnable             = false;
  fireAlarm                  = false;
  fireFault                  = false;

  displayButtonOption.setColorDepth(1);
  displayButtonOption.createSprite(DISPLAY_CONFIG_BUTTON_WIDTH,DISPLAY_CONFIG_BUTTON_HEIGHT);
  displayButtonOption.setTextDatum(MC_DATUM);
  displayButtonOption.setFreeFont(DISPLAY_FONT);

  displayButtonOption2.setColorDepth(1);
  displayButtonOption2.createSprite(DISPLAY_CONFIG_BUTTON_WIDTH,DISPLAY_CONFIG_BUTTON_HEIGHT);
  displayButtonOption2.setTextDatum(MC_DATUM);
  displayButtonOption2.setFreeFont(DISPLAY_FONT);

  displayFire.setColorDepth(1);
  displayFire.createSprite(PAGE_FIRE_ITEM_WIDTH,DISPLAY_FONT_HEIGHT); // 70
  displayFire.setTextDatum(TL_DATUM);
  displayFire.setFreeFont(DISPLAY_FONT);

  displayItemFire.setColorDepth(1);
  displayItemFire.createSprite(PAGE_FIRE_ITEM_WIDTH,PAGE_FIRE_ITEM_HEIGHT);
  displayItemFire.setTextDatum(TL_DATUM);
  displayItemFire.setFreeFont(DISPLAY_FONT);

}


// ####################################################################################################
// Silence On
// ####################################################################################################

void fire_silence_on(void) {

  // Activate buzzer
  buzzer_on();

  // Display to full brightness
  display_full_brightness();

  // Display fire page
  displayPage = DISPLAY_PAGE_FIRE;

  xTimerReset(displayPageTimeoutTimer, 0);

}


// ####################################################################################################
// Verify On
// ####################################################################################################

void fire_verify_on(void) {

  // Activate buzzer
  buzzer_on();

  // Display to full brightness
  displayBacklite = LCD_BACKLITE_MAXIMUM;
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

  // Display fire page
  displayPage = DISPLAY_PAGE_FIRE;

  xTimerReset(displayPageTimeoutTimer, 0);

}


// ####################################################################################################
// Alarm On
// ####################################################################################################

void fire_alarm_on(void) {

  // Activate buzzer
  buzzer_on();

  // Display to full brightness
  displayBacklite = LCD_BACKLITE_MAXIMUM;
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

  fireAlarm           = true;

  // Display fire page
  displayPage = DISPLAY_PAGE_FIRE;

  xTimerReset(displayPageTimeoutTimer, 0);

}


// ####################################################################################################
// Fault On
// ####################################################################################################

void fire_fault_on(void) {

  // Activate buzzer
  buzzer_on();

  // Display to full brightness
  displayBacklite = LCD_BACKLITE_MAXIMUM;

  fireFault           = true;

  // Display fire page
  displayPage = DISPLAY_PAGE_FIRE;

  xTimerReset(displayPageTimeoutTimer, 0);

}


// ####################################################################################################
// Fault Off
// ####################################################################################################

void fire_fault_off(void) {

  // Dectivate buzzer
  buzzer_off();

}


// ####################################################################################################
// Alarm Off
// ####################################################################################################

void fire_alarm_off(void) {

  // Deactivate buzzer
  buzzer_off();

}


// ####################################################################################################
// Send UDP message to fire controller from button press
// ####################################################################################################

void send_udp_to_fire_controller_button(buttonType_t button) {

  msgData_t          msgData = {};   // zeroed: unset buttons must read false

  // Don't send a message if controller offline
  if (!fireControllerStatus) {
    return;
  }

  msgData.msgDispToCtrl.alarmTestPressed  = false;
  msgData.msgDispToCtrl.silencePressed    = false;
  msgData.msgDispToCtrl.resetSmokePressed = false;
  msgData.msgDispToCtrl.resetCoPressed    = false;
  msgData.msgDispToCtrl.configChanged     = false;

  if (button == BUTTON_TYPE_ALARM_TEST) {
    msgData.msgDispToCtrl.alarmTestPressed = true;
  }

  if (button == BUTTON_TYPE_SILENCE) {
    msgData.msgDispToCtrl.silencePressed = true;
  }

  if (button == BUTTON_TYPE_RESET_SMOKE) {
    msgData.msgDispToCtrl.resetSmokePressed = true;
  }

  if (button == BUTTON_TYPE_RESET_CO) {
    msgData.msgDispToCtrl.resetCoPressed = true;
  }

  msgData.msgType = MSG_TYPE_FIRE_DISPLAY_COMMAND;
  brignet::send(msgData);   // outcome is reported to net_result()

}


// ####################################################################################################
// Send UDP message to fire controller from config change
// ####################################################################################################

void send_udp_to_fire_controller_config(void) {

  msgData_t          msgData = {};   // zeroed: unset buttons must read false
  char               logBuf[LOG_BUF_LEN];
  uint8_t            i;
  bool               modeChanged;

  // Don't send a message if controller offline
  if (!fireControllerStatus) {
    return;
  }

  if (fireSmokeAutoVerifyConfig != fireSmokeAutoVerify) {
    snprintf(logBuf, sizeof(logBuf), "Fire config Smoke Auto-Verify changed from %s to %s",
             enbDisText[fireSmokeAutoVerify], enbDisText[fireSmokeAutoVerifyConfig]);
    message_log(INFO, logBuf);
    activity_log(logBuf);
  }
  if (fireStationInitiatedSilenceConfig != fireStationInitiatedSilence) {
    snprintf(logBuf, sizeof(logBuf), "Fire config Station Initiated Silence changed from %s to %s",
             enbDisText[fireStationInitiatedSilence], enbDisText[fireStationInitiatedSilenceConfig]);
    message_log(INFO, logBuf);
    activity_log(logBuf);
  }
  if (fireAlarmAllFireConfig != fireAlarmAllFire) {
    snprintf(logBuf, sizeof(logBuf), "Fire config Alarm All Fire changed from %s to %s",
             enbDisText[fireAlarmAllFire], enbDisText[fireAlarmAllFireConfig]);
    message_log(INFO, logBuf);
    activity_log(logBuf);
  }
  if (fireAlarmAllCoConfig != fireAlarmAllCo) {
    snprintf(logBuf, sizeof(logBuf), "Fire config Alarm All CO changed from %s to %s",
             enbDisText[fireAlarmAllCo], enbDisText[fireAlarmAllCoConfig]);
    message_log(INFO, logBuf);
    activity_log(logBuf);
  }

  for (i = 0; i < IO_COUNT; i++) {

    if (fireIoModeConfig[i] == fireIoMode[i]) {
      continue;
    }

    snprintf(logBuf, sizeof(logBuf), "Fire config IO %u changed from", i);
    modeChanged = false;

    if (fireIoMode[i] & (1 << FIRE_IO_MODE_FAULT)) {
      strcat(logBuf, " Fault");
      modeChanged = true;
    }
    if (fireIoMode[i] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
      if (modeChanged) {
        strcat(logBuf, "/AlarmFire");
      }
      else {
        strcat(logBuf, " AlarmFire");
      }
      modeChanged = true;
    }
    if (fireIoMode[i] & (1 << FIRE_IO_MODE_ALARM_CO)) {
      if (modeChanged) {
        strcat(logBuf, "/AlarmCO");
      }
      else {
        strcat(logBuf, " AlarmCO");
      }
      modeChanged = true;
    }
    if (fireIoMode[i] & (1 << FIRE_IO_MODE_OUTPUT1)) {
      if (modeChanged) {
        strcat(logBuf, "/Output#1");
      }
      else {
        strcat(logBuf, " Output#1");
      }
      modeChanged = true;
    }
    if (fireIoMode[i] & (1 << FIRE_IO_MODE_OUTPUT2)) {
      if (modeChanged) {
        strcat(logBuf, "/Output#2");
      }
      else {
        strcat(logBuf, " Output#2");
      }
      modeChanged = true;
    }
    if (!modeChanged) {
       strcat(logBuf, " <none>");
    }

    strcat(logBuf, " to");
    modeChanged = false;

    if (fireIoModeConfig[i] & (1 << FIRE_IO_MODE_FAULT)) {
      strcat(logBuf, " Fault");
      modeChanged = true;
    }
    if (fireIoModeConfig[i] & (1 << FIRE_IO_MODE_ALARM_FIRE)) {
      if (modeChanged) {
        strcat(logBuf, "/AlarmFire");
      }
      else {
        strcat(logBuf, " AlarmFire");
      }
      modeChanged = true;
    }
    if (fireIoModeConfig[i] & (1 << FIRE_IO_MODE_ALARM_CO)) {
      if (modeChanged) {
        strcat(logBuf, "/AlarmCO");
      }
      else {
        strcat(logBuf, " AlarmCO");
      }
      modeChanged = true;
    }
    if (fireIoModeConfig[i] & (1 << FIRE_IO_MODE_OUTPUT1)) {
      if (modeChanged) {
        strcat(logBuf, "/Output#1");
      }
      else {
        strcat(logBuf, " Output#1");
      }
      modeChanged = true;
    }
    if (fireIoModeConfig[i] & (1 << FIRE_IO_MODE_OUTPUT2)) {
      if (modeChanged) {
        strcat(logBuf, "/Output#2");
      }
      else {
        strcat(logBuf, " Output#2");
      }
      modeChanged = true;
    }
    if (!modeChanged) {
       strcat(logBuf, " <none>");
    }

    message_log(INFO, logBuf);
    activity_log(logBuf);

  }

  msgData.msgDispToCtrl.configChanged           = true;
  msgData.msgDispToCtrl.autoVerifySmokeEnabled  = fireSmokeAutoVerifyConfig;
  msgData.msgDispToCtrl.stationInitiatedSilence = fireStationInitiatedSilenceConfig;
  msgData.msgDispToCtrl.alarmAllFire            = fireAlarmAllFireConfig;
  msgData.msgDispToCtrl.alarmAllCo              = fireAlarmAllCoConfig;

  for (i = 0; i < IO_COUNT; i++) {
    msgData.msgDispToCtrl.ioMode[i] = fireIoModeConfig[i];
  }

  msgData.msgType = MSG_TYPE_FIRE_DISPLAY_COMMAND;
  brignet::send(msgData);   // outcome is reported to net_result()

}


// ####################################################################################################
// Prepare to receive fire controller status
// ####################################################################################################

void fire_status_configure(void) {

  fireControllerStatus = false;
  fireFault            = true;
  fireAlarm            = false;

  // Create timer to monitor controller link status
  fireControllerStatusTimer = xTimerCreate(
                                "ControllerStatusTimer",                      // Timer name
                                pdMS_TO_TICKS(FIRE_CONTROLLER_STATUS_TIMEOUT_MS),  // Period
                                pdFALSE,                                      // Auto-reload (periodic timer)
                                NULL,                                         // Timer ID
                                fire_controller_status_timer_expire           // Callback function
                              );

  if (fireControllerStatusTimer == NULL) {
    message_log(INFO, "Failed to create controller status timer");
  }

}


// ####################################################################################################
// Process fire status from the controller
// ####################################################################################################

void fire_status_process(const msgCtrlToDisp_t &status) {

  char    logBuf[LOG_BUF_LEN];
  uint8_t i;
  bool    smokeActionEnableTemp;
  bool    coActionEnableTemp;

  // Restart controller status timer
  xTimerReset(fireControllerStatusTimer, 0);

  // Extract and store message for display
  smokeActionEnableTemp = false;
  coActionEnableTemp    = false;

  for (i = 0; i < STATION_COUNT; i++) {

    fireStationInstalled[i]          = status.stationInstalled[i];
    fireStationType[i]               = status.stationType[i];
    fireStationSynced[i]             = status.stationSynced[i];
    fireStationSmokeInstalled[i]     = status.stationSmokeInstalled[i];
    fireStationCoInstalled[i]        = status.stationCoInstalled[i];
    fireStationHeatInstalled[i]      = status.stationHeatInstalled[i];
    fireStationSmokeAlarm[i]         = status.stationSmokeAlarm[i];
    fireStationSmokeFault[i]         = status.stationSmokeFault[i];
    fireStationCoAlarm[i]            = status.stationCoAlarm[i];
    fireStationCoFault[i]            = status.stationCoFault[i];
    fireStationHeatAlarm[i]          = status.stationHeatAlarm[i];
    fireStationSilenced[i]           = status.stationSilenced[i];
    fireStationVerify[i]             = status.stationVerify[i];
    fireStationEnvSensorInstalled[i] = status.stationEnvSensorInstalled[i];
    fireStationEnvReadingValid[i]    = status.stationEnvReadingValid[i];
    fireStationEnvTemperature[i]     = status.stationEnvTemperature[i];
    fireStationEnvHumidity[i]        = status.stationEnvHumidity[i];

    if (fireStationInstalled[i]) {
      if (fireStationSynced[i]) {
        if (fireStationSmokeInstalled[i]) {
          smokeActionEnableTemp = true;
        }
        if (fireStationCoInstalled[i]) {
          coActionEnableTemp = true;
        }
      }
    }
  }

  smokeActionEnable = smokeActionEnableTemp;
  coActionEnable    = coActionEnableTemp;

  fireSilenceTimerActive        = status.silenceTimerActive;
  fireSilenceTimer              = status.silenceTimer;
  fireAutoVerifyTimerActive     = status.autoVerifyTimerActive;
  fireAutoVerifyTimer           = status.autoVerifyTimer;
  fireAlarmTimerActive          = status.alarmTimerActive;
  fireAlarmTimer                = status.alarmTimer;
  firePowerPrimary              = status.powerPrimary;
  firePowerAlternate            = status.powerAlternate;
  fireCurrent3v                 = status.current3v;
  fireCurrent5v                 = status.current5v;
  fireCurrent12v                = status.current12v;
  fireNewFault                  = status.newFault;
  fireNewAlarm                  = status.newAlarm;
  fireNewSilence                = status.newSilence;
  fireNewVerify                 = status.newVerify;
  fireNoFault                   = status.noFault;
  fireNoAlarm                   = status.noAlarm;
  fireSmokeAutoVerify           = status.autoVerifySmokeEnabled;
  fireStationInitiatedSilence   = status.stationInitiatedSilence;
  fireAlarmAllFire              = status.alarmAllFire;
  fireAlarmAllCo                = status.alarmAllCo;
  fireAlarmTimeout              = status.alarmTimeout;
  fireSilenceDuration           = status.silenceDuration;
  fireAutoVerifySilenceDuration = status.autoVerifySilenceDuration;
  fireAutoVerifyDuration        = status.autoVerifyDuration;

  if (fireStationEnvReadingValid[1]) {
    modbusTCPServer.holdingRegisterWrite( 0,fireStationEnvTemperature[1]); // PO's Mess Temperature
    modbusTCPServer.holdingRegisterWrite( 1,fireStationEnvHumidity[1]);    // PO's Mess Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite( 0,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite( 1,ENV_INVALID_READING);
  }
  if (fireStationEnvReadingValid[2]) {
    modbusTCPServer.holdingRegisterWrite( 2,fireStationEnvTemperature[2]); // Midship Mess Temperature
    modbusTCPServer.holdingRegisterWrite( 3,fireStationEnvHumidity[2]);    // Midship Mess Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite( 2,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite( 3,ENV_INVALID_READING);
  }
  if (fireStationEnvReadingValid[4]) {
    modbusTCPServer.holdingRegisterWrite( 4,fireStationEnvTemperature[4]); // Wardroom Mess Temperature
    modbusTCPServer.holdingRegisterWrite( 5,fireStationEnvHumidity[4]);    // Wardroom Mess Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite( 4,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite( 5,ENV_INVALID_READING);
  }
  if (fireStationEnvReadingValid[5]) {
    modbusTCPServer.holdingRegisterWrite( 6,fireStationEnvTemperature[5]); // Captain's Cabin Temperature
    modbusTCPServer.holdingRegisterWrite( 7,fireStationEnvHumidity[5]);    // Captain's Cabin Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite( 6,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite( 7,ENV_INVALID_READING);
  }
  if (fireStationEnvReadingValid[6]) {
    modbusTCPServer.holdingRegisterWrite( 8,fireStationEnvTemperature[6]); // Engine Room Temperature
    modbusTCPServer.holdingRegisterWrite( 9,fireStationEnvHumidity[6]);    // Engine Room Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite( 8,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite( 9,ENV_INVALID_READING);
  }
  if (fireStationEnvReadingValid[8]) {
    modbusTCPServer.holdingRegisterWrite(10,fireStationEnvTemperature[8]); // Deck House Temperature
    modbusTCPServer.holdingRegisterWrite(11,fireStationEnvHumidity[8]);    // Deck House Humidity
  }
  else {
    modbusTCPServer.holdingRegisterWrite(10,ENV_INVALID_READING);
    modbusTCPServer.holdingRegisterWrite(11,ENV_INVALID_READING);
  }

  // Good message from controller, so flag to controller as online
  if (!fireControllerStatusPrev  || fireControllerFirstConnect) {

    if (fireControllerFirstConnect) {
      message_log(INFO, "Fire Controller connecting for the first time");
      activity_log("Fire Controller connecting for the first time");
    }
    else {
      message_log(INFO, "Fire Controller newly online");
      activity_log("Fire Controller newly online");
    }
    fireControllerFirstConnect = false;

    if (!fireNoFault || !fireNoAlarm ) {

      // Display to full brightness
      displayBacklite = LCD_BACKLITE_MAXIMUM;
      ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

      // Display fire page
      displayPage = DISPLAY_PAGE_FIRE;

      buzzer_on();

      xTimerReset(displayPageTimeoutTimer, 0);

      message_log(INFO, "Fire controller came online with fault or alarm");
      activity_log("Fire controller came online with fault or alarm");

    }
  }

  fireControllerStatus     = true;
  fireControllerStatusPrev = true;

  for (i = 0; i < IO_COUNT; i++) {
    fireIoMode[i] = status.ioMode[i];
  }
  if (firePowerPrimary) {
    firePwrStatPri = FIRE_POWER_ACTIVE;
  }
  else {
    firePwrStatPri = FIRE_POWER_FAULT;
  }

  if (firePowerAlternate) {
    firePwrStatAlt = FIRE_POWER_ACTIVE;
  }
  else {
    firePwrStatAlt = FIRE_POWER_FAULT;
  }

  if (fireNoFault != fireNoFaultPrev) {
    snprintf(logBuf, sizeof(logBuf), "Fire no fault changed from %d to %d", fireNoFaultPrev, fireNoFault);
    message_log(INFO, logBuf);
    fireNoFaultPrev = fireNoFault;
  }

  if (fireNoAlarm != fireNoAlarmPrev) {
    snprintf(logBuf, sizeof(logBuf), "Fire no alarm changed from %d to %d", fireNoAlarmPrev, fireNoAlarm);
    message_log(INFO, logBuf);
    fireNoAlarmPrev = fireNoAlarm;
  }

  if ((fireNewFault != fireNewFaultPrev) && !fireNoFault) {
    snprintf(logBuf, sizeof(logBuf), "Fire new fault %lu, noFault=%d, noAlarm=%d", fireNewFault, fireNoFault, fireNoAlarm);
    message_log(INFO, logBuf);

    fire_fault_on();
  }

  if ((fireNewAlarm != fireNewAlarmPrev) && !fireNoAlarm) {
    snprintf(logBuf, sizeof(logBuf), "Fire new alarm %lu, noFault=%d, noAlarm=%d", fireNewAlarm, fireNoFault, fireNoAlarm);
    message_log(INFO, logBuf);
    fire_alarm_on();
  }

  if (fireNewSilence != fireNewSilencePrev) {
    snprintf(logBuf, sizeof(logBuf), "Fire new silence %lu", fireNewSilence);
    message_log(INFO, logBuf);
    fire_silence_on();
  }

  if (fireNewVerify != fireNewVerifyPrev) {
    snprintf(logBuf, sizeof(logBuf), "Fire new verify %lu", fireNewVerify);
    message_log(INFO, logBuf);
    fire_verify_on();
  }

  fireNewFaultPrev   = fireNewFault;
  fireNewAlarmPrev   = fireNewAlarm;
  fireNewSilencePrev = fireNewSilence;
  fireNewVerifyPrev  = fireNewVerify;

  fireFault = !fireNoFault;
  fireAlarm = !fireNoAlarm;

  if (fireNoFault && fireNoAlarm && !fireSilenceTimerActive && !fireAlarmTimerActive) {
    buzzer_off();
  }

}


// ####################################################################################################
// Fire Controller link status time expired
// ####################################################################################################

void fire_controller_status_timer_expire(const TimerHandle_t xTimer) {

  char logBuf[LOG_BUF_LEN];

  fireControllerStatus     = false;
  fireControllerStatusPrev = false;
  firePwrStatPri           = FIRE_POWER_OFFLINE;
  firePwrStatAlt           = FIRE_POWER_OFFLINE;
  fireFault                = true;
  fireAlarm                = false;

  buzzer_on();

  // Display to full brightness
  displayBacklite = LCD_BACKLITE_MAXIMUM;
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

  // Display fire page
  displayPage = DISPLAY_PAGE_FIRE;

  // Start page timeout timer
  xTimerReset(displayPageTimeoutTimer, 0);

  snprintf(logBuf, sizeof(logBuf), "Controller timeout; %ds", FIRE_CONTROLLER_STATUS_TIMEOUT_MS / 1000);
  message_log(WARN, logBuf);
  activity_log(logBuf);

}
