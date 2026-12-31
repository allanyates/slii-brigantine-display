// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "fire.h"
#include "pageFire.h"
#include "pageDisplayUtilities.h"
#include "activityLog.h"
#include "pageDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_FIRE_POWER_ALTERNATE_Y     DISPLAY_CONTROLLER_STATUS_Y - DISPLAY_LINE_INTERVAL
#define PAGE_FIRE_POWER_ALTERNATE_VAL_Y PAGE_FIRE_POWER_ALTERNATE_Y + DISPLAY_STATUS_VALUE_OFFSET_Y
#define PAGE_FIRE_POWER_PRIMARY_Y       PAGE_FIRE_POWER_ALTERNATE_Y - DISPLAY_LINE_INTERVAL
#define PAGE_FIRE_POWER_PRIMARY_VAL_Y   PAGE_FIRE_POWER_PRIMARY_Y   + DISPLAY_STATUS_VALUE_OFFSET_Y
#define PAGE_FIRE_SILENCE_TIMER_Y       PAGE_FIRE_POWER_PRIMARY_Y   - DISPLAY_LINE_INTERVAL
#define PAGE_FIRE_SILENCE_TIMER_VAL_Y   PAGE_FIRE_SILENCE_TIMER_Y   + DISPLAY_STATUS_VALUE_OFFSET_Y
#define PAGE_FIRE_SILENCE_TIMER_LENGTH  40
#define PAGE_FIRE_SPRITE_DELTA_Y        1
#define PAGE_FIRE_FIRE_ITEM_WIDTH       70
#define PAGE_FIRE_FIRE_ITEM_HEIGHT      DISPLAY_FONT_HEIGHT
#define PAGE_FIRE_CONTROLLER_STATUS_Y   DISPLAY_LCD_HEIGHT - DISPLAY_FONT_HEIGHT
#define PAGE_FIRE_BUTTON_RESET_SMOKE_X  DISPLAY_BUTTON_MENU_X
#define PAGE_FIRE_BUTTON_RESET_SMOKE_Y  (DISPLAY_BUTTON_MENU_Y          - DISPLAY_BUTTON_HEIGHT - DISPLAY_BUTTON_SPACING)
#define PAGE_FIRE_BUTTON_RESET_CO_X     DISPLAY_BUTTON_MENU_X
#define PAGE_FIRE_BUTTON_RESET_CO_Y     (PAGE_FIRE_BUTTON_RESET_SMOKE_Y - DISPLAY_BUTTON_HEIGHT - DISPLAY_BUTTON_SPACING)
#define PAGE_FIRE_BUTTON_ALARM_TEST_X   DISPLAY_BUTTON_MENU_X
#define PAGE_FIRE_BUTTON_ALARM_TEST_Y   (PAGE_FIRE_BUTTON_RESET_CO_Y    - DISPLAY_BUTTON_HEIGHT - DISPLAY_BUTTON_SPACING)
#define PAGE_FIRE_BUTTON_ACK_X          (DISPLAY_BUTTON_MENU_X           - DISPLAY_BUTTON_WIDTH  - DISPLAY_BUTTON_SPACING)
#define PAGE_FIRE_BUTTON_ACK_Y          DISPLAY_BUTTON_MENU_Y
#define PAGE_FIRE_BUTTON_SILENCE_X      (PAGE_FIRE_BUTTON_ACK_X         - DISPLAY_BUTTON_WIDTH  - DISPLAY_BUTTON_SPACING)
#define PAGE_FIRE_BUTTON_SILENCE_Y      DISPLAY_BUTTON_MENU_Y


// ####################################################################################################
// Constants
// ####################################################################################################

const char displayCol0Header[]       = "Location";
const char displayCol1Header[]       = "Status";
const char displayCol2Header[]       = "Smoke";
const char displayCol3Header[]       = "CO";
const char displayCol4Header[]       = "Heat";
const char displayCol0MaxValue[]     = "Midship Mess";
const char displaySilenceHeader[]    = "Silence:";
const char displayAutoVerifyHeader[] = "Auto Verify:";
const char displayAlarmHeader[]      = "Alarm:";

const char displayValueInstalled[]  = "Yes";
const char displayValueAlarm[]      = "Alarm";
const char displayValueSilenced[]   = "Silenced";
const char displayValueStatusNorm[] = "Online";
const char displayValuePowerNorm[]  = "Online";
const char displayValuePowerFail[]  = "Fault";
const char displayValueVerify[]     = "Verify";
const char displayValueSilence[]    = "Silence";

const char displaySilenceTimerHeader[]   = "Silence: ";
const char displayPowerPrimaryHeader[]   = "Power Primary: ";
const char displayPowerAlternateHeader[] = "Power Alternate: ";


const char buttonAckText[]         = "Ack";
const char buttonSilenceText1[]    = "Silence";
const char buttonSilenceText2[]    = "Smoke";
const char buttonResetSmokeText1[] = "Reset";
const char buttonResetSmokeText2[] = "Smoke";
const char buttonResetCoText1[]    = "Reset";
const char buttonResetCoText2[]    = "CO";
const char buttonAlarmTestText1[]  = "Alarm";
const char buttonAlarmTestText2[]  = "Test";
const char pageFireHeaderText[]    = "Fire Alarm";

const char pageFireControllerStatusHeader[] = "Fire Controller: ";



// ####################################################################################################
// Global Variables
// ####################################################################################################

TFT_eSprite displayTimer         = TFT_eSprite(&tft);

static firePwrStatus_t firePwrStatPriPrevDisplay;
static firePwrStatus_t firePwrStatAltPrevDisplay;
static uint8_t         fireSilenceTimerPrevDisplay;
static bool            fireSilenceTimerActivePrevDisplay;
static bool            fireAutoVerifyTimerActivePrevDisplay;
static bool            fireAlarmTimerActivePrevDisplay;
static bool            fireStationSyncedPrevDisplay[STATION_COUNT];
static status_t        fireStationSmokePrevDisplay[STATION_COUNT];
static status_t        fireStationCoPrevDisplay[STATION_COUNT];
static status_t        fireStationHeatPrevDisplay[STATION_COUNT];
static bool            fireControllerStatusPrevDisplay;
static bool            smokeActionEnablePrevDisplay;
static bool            coActionEnablePrevDisplay;
static fireTimer_t     fireAutoVerifyTimerPrevDisplay;
static fireTimer_t     fireAlarmTimerPrevDisplay;
static bool            buttonFireResetCoActive;
static bool            buttonFireAlarmTestActive;
static bool            buttonFireSilenceActive;
static bool            buttonFireResetSmokeActive;
static bool            buttonFireAckActive;
static bool            buzzerOnPrevDisplay;
static uint16_t        displayCol0Width;
static uint8_t         displayCol1Width;
static uint8_t         displayCol2Width;
static uint8_t         displayCol3Width;
static uint8_t         displayCol4Width;
static uint16_t        displayCol1X;
static uint16_t        displayCol2X;
static uint16_t        displayCol3X;
static uint16_t        displayCol4X;
static uint16_t        displayCol5X;
static TFT_eSprite     displayValCol1 = TFT_eSprite(&tft);
static TFT_eSprite     displayValCol2 = TFT_eSprite(&tft);
static TFT_eSprite     displayValCol3 = TFT_eSprite(&tft);
static TFT_eSprite     displayValCol4 = TFT_eSprite(&tft);


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void fire_config_button  (const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);
void fire_config_button  (const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);
void fire_config_button_2(const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);


// ####################################################################################################
// Fire Ack button pressed
// ####################################################################################################

void button_pressed_fire_ack(void) {

  msgData_t msgData = {};

  // Deactivate buzzer
  buzzer_off();

  // Send message to deactivate buzzer on other displays
  msgData.msgType               = MSG_TYPE_BUZZER;
  msgData.msgBuzzer.buzzerState = BUZZER_OFF;

  brignet::send(msgData);

}


// ####################################################################################################
// Fire Controller reset
// ####################################################################################################

void fire_controller_reset(void) {

  msgData_t msgData = {};
  char         logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Fire Controller Reset pressed", deviceLocationName);
  activity_log(logBuf);

  // Send message to deactivate buzzer on other displays
  msgData.msgType                  = MSG_TYPE_RESET;
  msgData.msgReset.resetController = true;

  brignet::send(msgData);

}


// ####################################################################################################
// Reset Smoke button pressed
// ####################################################################################################

void button_pressed_fire_reset_smoke(void) {

  char logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Fire Smoke Reset pressed", deviceLocationName);
  activity_log(logBuf);

  message_log(INFO, "Fire reset smoke button pressed");
  send_udp_to_fire_controller_button(BUTTON_TYPE_RESET_SMOKE);

}


// ####################################################################################################
// Alarm test button pressed
// ####################################################################################################

void button_pressed_fire_alarm_test(void) {

  char logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Fire Alarm Test pressed", deviceLocationName);
  activity_log(logBuf);

  message_log(INFO, "Fire reset alarm test button pressed");
  buzzer_on();
  send_udp_to_fire_controller_button(BUTTON_TYPE_ALARM_TEST);

}


// ####################################################################################################
// Reset CO button pressed
// ####################################################################################################

void button_pressed_fire_reset_co(void) {

  char logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Fire CO Reset pressed", deviceLocationName);
  activity_log(logBuf);

  message_log(INFO, "Fire reset CO button pressed");
  send_udp_to_fire_controller_button(BUTTON_TYPE_RESET_CO);

}


// ####################################################################################################
// Silence button pressed
// ####################################################################################################

void button_pressed_fire_silence(void) {

  msgData_t msgData = {};
  char         logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Fire Silence pressed", deviceLocationName);
  activity_log(logBuf);

  message_log(INFO, "Fire silence button pressed");
  send_udp_to_fire_controller_button(BUTTON_TYPE_SILENCE);

  // Deactivate buzzer
  buzzer_off();

  // Send message to deactivate buzzer on other displays
  msgData.msgType               = MSG_TYPE_BUZZER;
  msgData.msgBuzzer.buzzerState = BUZZER_OFF;

  brignet::send(msgData);

}


// ####################################################################################################
// Display Page Fire
// ####################################################################################################

void display_page_fire(const bool newPage) {

  uint8_t i;
  uint8_t   displayFaultWidth;
  uint8_t   displayAlarmWidth;
  uint8_t   displayOfflineWidth;
  uint8_t   displayControllerStatusWidth;
  uint8_t   displayVerifyWidth;
  uint8_t   displaySilencedWidth;
  uint8_t   displayPowerPrimaryWidth;
  uint8_t   displayPowerAlternateWidth;
  uint8_t   datum;
  char      timerString[PAGE_FIRE_SILENCE_TIMER_LENGTH];
  bool      forceStationUpdate;

  // Ensure we are on the default datum
  tft.setTextDatum(TL_DATUM);

  tft.setFreeFont(DISPLAY_FONT);
  displayCol0Width             = tft.textWidth(displayCol0MaxValue);
  displayCol1Width             = tft.textWidth(displayCol1Header);
  displayCol2Width             = tft.textWidth(displayCol2Header);
  displayCol3Width             = tft.textWidth(displayCol3Header);
  displayCol4Width             = tft.textWidth(displayCol4Header);
  displayFaultWidth            = tft.textWidth(displayValueFault);
  displayAlarmWidth            = tft.textWidth(displayValueAlarm);
  displayOfflineWidth          = tft.textWidth(displayValueOffline);
  displaySilencedWidth         = tft.textWidth(displayValueSilenced);
  displayVerifyWidth           = tft.textWidth(displayValueVerify);
  displayControllerStatusWidth = tft.textWidth(pageFireControllerStatusHeader);
  displayPowerPrimaryWidth     = tft.textWidth(displayPowerPrimaryHeader);
  displayPowerAlternateWidth   = tft.textWidth(displayPowerAlternateHeader);

  if (displayPowerPrimaryWidth > displayControllerStatusWidth) {
    displayControllerStatusWidth = displayPowerPrimaryWidth;
  }
  if (displayPowerAlternateWidth > displayControllerStatusWidth) {
    displayControllerStatusWidth = displayPowerAlternateWidth;
  }
  displayControllerStatusWidth += 5;

  if (displayOfflineWidth > displayCol1Width) {
    displayCol1Width = displayOfflineWidth;
  }

  if (displayFaultWidth > displayCol2Width) {
    displayCol2Width = displayFaultWidth;
  }
  if (displayAlarmWidth > displayCol2Width) {
    displayCol2Width = displayAlarmWidth;
  }
  if (displaySilencedWidth > displayCol2Width) {
    displayCol2Width = displaySilencedWidth;
  }
  if (displayVerifyWidth > displayCol2Width) {
    displayCol2Width = displayVerifyWidth;
  }

  if (displayFaultWidth > displayCol3Width) {
    displayCol3Width = displayFaultWidth;
  }
  if (displayAlarmWidth > displayCol3Width) {
    displayCol3Width = displayAlarmWidth;
  }

  if (displayFaultWidth > displayCol4Width) {
    displayCol4Width = displayFaultWidth;
  }
  if (displayAlarmWidth > displayCol4Width) {
    displayCol4Width = displayAlarmWidth;
  }

  // Page One column start x position
  displayCol1X = displayCol0Width + DISPLAY_HEADER_X_INTERVAL;
  displayCol2X = displayCol1X + displayCol1Width + DISPLAY_HEADER_X_INTERVAL;
  displayCol3X = displayCol2X + displayCol2Width + DISPLAY_HEADER_X_INTERVAL;
  displayCol4X = displayCol3X + displayCol3Width + DISPLAY_HEADER_X_INTERVAL;
  displayCol5X = displayCol4X + displayCol4Width + DISPLAY_HEADER_X_INTERVAL;

  displayValCol1.setColorDepth(1);
  displayValCol1.createSprite(displayCol1Width, DISPLAY_FONT_HEIGHT);
  displayValCol1.setTextDatum(TL_DATUM);
  displayValCol1.setFreeFont(DISPLAY_FONT);

  displayValCol2.setColorDepth(1);
  displayValCol2.createSprite(displayCol2Width, DISPLAY_FONT_HEIGHT);
  displayValCol2.setTextDatum(TC_DATUM);
  displayValCol2.setFreeFont(DISPLAY_FONT);

  displayValCol3.setColorDepth(1);
  displayValCol3.createSprite(displayCol3Width, DISPLAY_FONT_HEIGHT);
  displayValCol3.setTextDatum(TC_DATUM);
  displayValCol3.setFreeFont(DISPLAY_FONT);

  displayValCol4.setColorDepth(1);
  displayValCol4.createSprite(displayCol4Width, DISPLAY_FONT_HEIGHT);
  displayValCol4.setTextDatum(TC_DATUM);
  displayValCol4.setFreeFont(DISPLAY_FONT);

  displayTimer.setColorDepth(1);
  displayTimer.createSprite(displayControllerStatusWidth, DISPLAY_FONT_HEIGHT);
  displayTimer.setTextDatum(TL_DATUM);
  displayTimer.setFreeFont(DISPLAY_FONT);

  if (newPage) {
    display_draw_header(pageFireHeaderText);
    tft.setFreeFont(DISPLAY_FONT);
    tft.drawString(displayCol0Header, 0, DISPLAY_LINE_1_Y);
    tft.drawString(displayCol1Header, displayCol1X, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(displayCol2Header, displayCol2X + displayCol2Width / 2, DISPLAY_LINE_1_Y);
    tft.drawString(displayCol3Header, displayCol3X + displayCol3Width / 2, DISPLAY_LINE_1_Y);
    tft.drawString(displayCol4Header, displayCol4X + displayCol4Width / 2, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TL_DATUM);

    tft.drawLine(0,                               DISPLAY_SEPARATOR_Y,
                 displayCol0Width,                DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(displayCol1X,                    DISPLAY_SEPARATOR_Y,
                 displayCol1X + displayCol1Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(displayCol2X,                    DISPLAY_SEPARATOR_Y,
                 displayCol2X + displayCol2Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(displayCol3X,                    DISPLAY_SEPARATOR_Y,
                 displayCol3X + displayCol3Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(displayCol4X,                    DISPLAY_SEPARATOR_Y,
                 displayCol4X + displayCol4Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawString(pageFireControllerStatusHeader, 0, DISPLAY_CONTROLLER_STATUS_Y);
    tft.drawString(displayPowerPrimaryHeader,      0, PAGE_FIRE_POWER_PRIMARY_Y);
    tft.drawString(displayPowerAlternateHeader,    0, PAGE_FIRE_POWER_ALTERNATE_Y);

    // Ack Button
    display_draw_button(buttonAckText,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREY);

    // Menu button
    display_draw_button_menu_inactive();

    fireSilenceTimerActivePrevDisplay    = false;
    fireAutoVerifyTimerActivePrevDisplay = false;
    fireAlarmTimerActivePrevDisplay      = false;
    buzzerOnPrevDisplay                  = false;
      buttonFireResetSmokeActive  = false;
      buttonFireResetCoActive     = false;
      buttonFireSilenceActive     = false;
      buttonFireAckActive         = false;

  }

  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    if (buzzerOn != buzzerOnPrevDisplay) {
      buzzerOnPrevDisplay = buzzerOn;
      if (buzzerOn) {
        display_draw_button(buttonAckText,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREEN);
        message_log(INFO, "Fire ack button enabled");
      }
      else {
        display_draw_button(buttonAckText,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREY);
        message_log(INFO, "Fire ack button disabled");
      }
    }
    xSemaphoreGive(buzzerMutex);
  }

  forceStationUpdate = false;

  // Controller status
  if ((fireControllerStatus != fireControllerStatusPrevDisplay) || newPage) {
    fireControllerStatusPrevDisplay = fireControllerStatus;
    forceStationUpdate = true;
    if (fireControllerStatus) {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueStatusNorm, 0, 0);
      displayItem.pushSprite(displayControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
    }
    else {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueStatusFail, 0, 0);
      displayItem.pushSprite(displayControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      for (i = 0; i < STATION_COUNT; i++) {
        fireStationSynced[i]  = false;
      }
    }
  }

  if ((smokeActionEnable != smokeActionEnablePrevDisplay) ||
      (coActionEnable    != coActionEnablePrevDisplay)) {
    forceStationUpdate = true;
  }

  if (newPage || forceStationUpdate) {

    smokeActionEnablePrevDisplay = smokeActionEnable;
    coActionEnablePrevDisplay    = coActionEnable;

    // Silence Button
    if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(buttonSilenceText1,buttonSilenceText2,PAGE_FIRE_BUTTON_SILENCE_X,PAGE_FIRE_BUTTON_SILENCE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(buttonSilenceText1,buttonSilenceText2,PAGE_FIRE_BUTTON_SILENCE_X,PAGE_FIRE_BUTTON_SILENCE_Y,BUTTON_STATE_GREY);
    }

    // Reset Smoke Button
     if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(buttonResetSmokeText1,buttonResetSmokeText2,PAGE_FIRE_BUTTON_RESET_SMOKE_X,PAGE_FIRE_BUTTON_RESET_SMOKE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(buttonResetSmokeText1,buttonResetSmokeText2,PAGE_FIRE_BUTTON_RESET_SMOKE_X,PAGE_FIRE_BUTTON_RESET_SMOKE_Y,BUTTON_STATE_GREY);
    }

    // Reset CO Button
    if (fireControllerStatus && coActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(buttonResetCoText1,buttonResetCoText2,PAGE_FIRE_BUTTON_RESET_CO_X,PAGE_FIRE_BUTTON_RESET_CO_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(buttonResetCoText1,buttonResetCoText2,PAGE_FIRE_BUTTON_RESET_CO_X,PAGE_FIRE_BUTTON_RESET_CO_Y,BUTTON_STATE_GREY);
    }

    // Alarm Test Button
    if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(buttonAlarmTestText1,buttonAlarmTestText2,PAGE_FIRE_BUTTON_ALARM_TEST_X,PAGE_FIRE_BUTTON_ALARM_TEST_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(buttonAlarmTestText1,buttonAlarmTestText2,PAGE_FIRE_BUTTON_ALARM_TEST_X,PAGE_FIRE_BUTTON_ALARM_TEST_Y,BUTTON_STATE_GREY);
    }

  }

  // Power Primary Status
  if ((firePwrStatPri != firePwrStatPriPrevDisplay) || newPage) {

    firePwrStatPriPrevDisplay = firePwrStatPri;

    if (firePwrStatPri == FIRE_POWER_ACTIVE) {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValuePowerNorm, 0, 0);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else if (firePwrStatPri == FIRE_POWER_FAULT) {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValuePowerFail, 0, 0);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
    }
  }

  if ((firePwrStatAlt != firePwrStatAltPrevDisplay) || newPage) {

    firePwrStatAltPrevDisplay = firePwrStatAlt;

    if (firePwrStatAlt == FIRE_POWER_ACTIVE) {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValuePowerNorm, 0, 0);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
    }
    else if (firePwrStatAlt == FIRE_POWER_FAULT) {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValuePowerFail, 0, 0);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
    }
  }

  datum = DISPLAY_LINE_2_Y;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);

  for (i = 0; i < STATION_COUNT; i++) {

    if (fireStationInstalled[i]) {

      if (newPage || forceStationUpdate) {
        tft.drawString(STATION_SHORT_NAMES[i], 0, datum);
      }

      if (fireStationSynced[i]) {

        if (!fireStationSyncedPrevDisplay[i] || newPage || forceStationUpdate) {
          fireStationSyncedPrevDisplay[i] = true;
          displayValCol1.fillSprite(0);
          displayValCol1.drawString(displayValueOnline, 0, 0);
          displayValCol1.setBitmapColor(TFT_GREEN, TFT_BLACK);
          displayValCol1.pushSprite(displayCol1X, datum - DISPLAY_SPRITE_DELTA_Y);
        }

        if (fireStationSmokeInstalled[i]) {
          if (fireStationVerify[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_VERIFY) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_VERIFY;
              displayValCol2.fillSprite(0);
              displayValCol2.drawString(displayValueVerify, displayCol2Width / 2, 0);
              displayValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSmokeAlarm[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_ALARM;
              displayValCol2.fillSprite(0);
              displayValCol2.drawString(displayValueAlarm, displayCol2Width / 2, 0);
              displayValCol2.setBitmapColor(TFT_RED, TFT_BLACK);
              displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSmokeFault[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_FAULT) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_FAULT;
              displayValCol2.fillSprite(0);
              displayValCol2.drawString(displayValueFault, displayCol2Width / 2, 0);
              displayValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSilenced[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_SILENCED) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_SILENCED;
              displayValCol2.fillSprite(0);
              displayValCol2.drawString(displayValueSilenced, displayCol2Width / 2, 0);
              displayValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationSmokePrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_INSTALLED;
              displayValCol2.fillSprite(0);
              displayValCol2.drawXBitmap((displayCol2Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              displayValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
              displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }

          }
        }
        else {
          if ((fireStationSmokePrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationSmokePrevDisplay[i] = STATUS_NOTINSTALLED;
            displayValCol2.fillSprite(0);
            displayValCol2.drawString(displayValueDash, displayCol2Width / 2, 0);
            displayValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
            displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }

        if (fireStationCoInstalled[i]) {

          if (fireStationCoAlarm[i]) {
            if ((fireStationCoPrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_ALARM;
              displayValCol3.fillSprite(0);
              displayValCol3.drawString(displayValueAlarm, displayCol3Width / 2, 0);
              displayValCol3.setBitmapColor(TFT_RED, TFT_BLACK);
              displayValCol3.pushSprite(displayCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationCoFault[i]) {
            if ((fireStationCoPrevDisplay[i] != STATUS_FAULT) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_FAULT;
              displayValCol3.fillSprite(0);
              displayValCol3.drawString(displayValueFault, displayCol3Width / 2, 0);
              displayValCol3.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              displayValCol3.pushSprite(displayCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationCoPrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_INSTALLED;
              displayValCol3.fillSprite(0);
              displayValCol3.drawXBitmap((displayCol3Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              displayValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
              displayValCol3.pushSprite(displayCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
        }
        else {
          if ((fireStationCoPrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationCoPrevDisplay[i] = STATUS_NOTINSTALLED;
            displayValCol3.fillSprite(0);
            displayValCol3.drawString(displayValueDash, displayCol3Width / 2, 0);
            displayValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
            displayValCol3.pushSprite(displayCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }

        if (fireStationHeatInstalled[i]) {

          if (fireStationHeatAlarm[i]) {
            if ((fireStationHeatPrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationHeatPrevDisplay[i] = STATUS_ALARM;
              displayValCol4.fillSprite(TFT_BLACK);
              displayValCol4.setBitmapColor(TFT_RED, TFT_BLACK);
              displayValCol4.drawString(displayValueAlarm, displayCol4Width / 2, 0);
              displayValCol4.pushSprite(displayCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationHeatPrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationHeatPrevDisplay[i] = STATUS_INSTALLED;
              displayValCol4.fillSprite(TFT_BLACK);
              displayValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
              displayValCol4.drawXBitmap((displayCol4Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              displayValCol4.pushSprite(displayCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
        }
        else {
          if ((fireStationHeatPrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationHeatPrevDisplay[i] = STATUS_NOTINSTALLED;
            displayValCol4.fillSprite(TFT_BLACK);
            displayValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
            displayValCol4.drawString(displayValueDash, displayCol4Width / 2, 0);
            displayValCol4.pushSprite(displayCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }
      }
      else {

        // Not synced
        if (fireStationSyncedPrevDisplay[i] || newPage || forceStationUpdate) {
          fireStationSyncedPrevDisplay[i] = false;
          displayValCol1.fillSprite(0);
          displayValCol1.setFreeFont(DISPLAY_FONT);
          if (fireControllerStatus) {
            displayValCol1.drawString(displayValueOffline, 0, 0);
            displayValCol1.setBitmapColor(TFT_RED, TFT_BLACK);
          }
          else {
            displayValCol1.drawString(displayValueDash, displayCol1Width / 2, 0);
            displayValCol1.setBitmapColor(TFT_WHITE, TFT_BLACK);
          }
          displayValCol1.pushSprite(displayCol1X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationSmokePrevDisplay[i] = STATUS_NONE;
          displayValCol2.fillSprite(0);
          displayValCol2.drawString(displayValueDash, displayCol2Width / 2, 0);
          displayValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
          displayValCol2.pushSprite(displayCol2X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationCoPrevDisplay[i] = STATUS_NONE;
          displayValCol3.fillSprite(0);
          displayValCol3.drawString(displayValueDash, displayCol3Width / 2, 0);
          displayValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
          displayValCol3.pushSprite(displayCol3X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationHeatPrevDisplay[i] = STATUS_NONE;
          displayValCol4.fillSprite(0);
          displayValCol4.drawString(displayValueDash, displayCol4Width / 2, 0);
          displayValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
          displayValCol4.pushSprite(displayCol4X, datum - DISPLAY_SPRITE_DELTA_Y);

        }
      }
      datum += DISPLAY_LINE_INTERVAL;
    }

  }

  // Alarm timer
  if (fireAlarmTimerActive) {
    if ((fireAlarmTimerActive != fireAlarmTimerActivePrevDisplay) || newPage) {
      fireAlarmTimerActivePrevDisplay = fireAlarmTimerActive;
      displayTimer.fillSprite(0);
      displayTimer.drawString(displayAlarmHeader, 0, 0);
      displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
    }
    if ((fireAlarmTimer != fireAlarmTimerPrevDisplay) || newPage) {
      fireAlarmTimerPrevDisplay = fireAlarmTimer;
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      if (fireAlarmTimer <= 60) {
        snprintf(timerString, sizeof(timerString), "%ds", fireAlarmTimer);
      }
      else {
        snprintf(timerString, sizeof(timerString), "%dm %ds", (fireAlarmTimer / 60) % 60, fireAlarmTimer % 60);
      }
      displayItem.drawString(timerString, 0, 0);
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireAlarmTimerActive != fireAlarmTimerActivePrevDisplay) || newPage) {
      fireAlarmTimerActivePrevDisplay = fireAlarmTimerActive;
      if (!fireAutoVerifyTimerActivePrevDisplay && !fireSilenceTimerActivePrevDisplay) {
        displayTimer.fillSprite(0);
        displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }

  // Verify countdown timer (overridden by alarm timer)
  if (fireAutoVerifyTimerActive && !fireAlarmTimerActive) {
    if ((fireAutoVerifyTimerActive != fireAutoVerifyTimerActivePrevDisplay) || newPage) {
      fireAutoVerifyTimerActivePrevDisplay = fireAutoVerifyTimerActive;
      displayTimer.fillSprite(0);
      displayTimer.drawString(displayAutoVerifyHeader, 0, 0);
      displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
    }
    if ((fireAutoVerifyTimer != fireAutoVerifyTimerPrevDisplay) || newPage) {
      fireAutoVerifyTimerPrevDisplay = fireAutoVerifyTimer;
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      if (fireAutoVerifyTimer <= 60) {
        snprintf(timerString, sizeof(timerString), "%ds", fireAutoVerifyTimer);
      }
      else {
        snprintf(timerString, sizeof(timerString), "%dm %ds", (fireAutoVerifyTimer / 60) % 60, fireAutoVerifyTimer % 60);
      }
      displayItem.drawString(timerString, 0, 0);
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireAutoVerifyTimerActive != fireAutoVerifyTimerActivePrevDisplay) || newPage) {
      fireAutoVerifyTimerActivePrevDisplay = fireAutoVerifyTimerActive;
      if (!fireAlarmTimerActivePrevDisplay && !fireSilenceTimerActivePrevDisplay) {
        displayTimer.fillSprite(0);
        displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }

  // Silence countdown timer (overridden by verify countdown timer and alarm timer)
  if (fireSilenceTimerActive && !fireAutoVerifyTimerActive && !fireAlarmTimerActive) {
    if ((fireSilenceTimerActive != fireSilenceTimerActivePrevDisplay) || newPage) {
      fireSilenceTimerActivePrevDisplay = fireSilenceTimerActive;
      displayTimer.fillSprite(0);
      displayTimer.drawString(displaySilenceHeader, 0, 0);
      displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
    }
    if ((fireSilenceTimer != fireSilenceTimerPrevDisplay) || newPage) {
      fireSilenceTimerPrevDisplay = fireSilenceTimer;
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      if (fireSilenceTimer <= 60) {
        snprintf(timerString, sizeof(timerString), "%ds", fireSilenceTimer);
      }
      else {
        snprintf(timerString, sizeof(timerString), "%dm %ds", (fireSilenceTimer / 60) % 60, fireSilenceTimer % 60);
      }
      displayItem.drawString(timerString, 0, 0);
      displayItem.setBitmapColor(TFT_ORANGE, TFT_BLACK);
      displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireSilenceTimerActive != fireSilenceTimerActivePrevDisplay) || newPage) {
      fireSilenceTimerActivePrevDisplay = fireSilenceTimerActive;
      if (!fireAutoVerifyTimerActivePrevDisplay && !fireAlarmTimerActivePrevDisplay) {
        displayTimer.fillSprite(0);
        displayTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(displayControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }


  // Ack Button
  if (buttonFireAckActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(buttonAckText, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(buttonAckText, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2);
      displayButton.setBitmapColor(DISPLAY_BUTTON_COLOUR_GREY, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y);
      buttonFireAckActive = false;
    }
  }

  // Silence Button
  if (buttonFireSilenceActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(buttonSilenceText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonSilenceText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_SILENCE_X, PAGE_FIRE_BUTTON_SILENCE_Y);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(buttonSilenceText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonSilenceText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_SILENCE_X, PAGE_FIRE_BUTTON_SILENCE_Y);
      buttonFireSilenceActive = false;
    }
  }

  // Reset Smoke Button
  if (buttonFireResetSmokeActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(buttonResetSmokeText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonResetSmokeText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_SMOKE_X, PAGE_FIRE_BUTTON_RESET_SMOKE_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(buttonResetSmokeText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonResetSmokeText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_SMOKE_X, PAGE_FIRE_BUTTON_RESET_SMOKE_Y);
      buttonFireResetSmokeActive = false;
    }
  }

  // Reset CO Button
  if (buttonFireResetCoActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(buttonResetCoText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonResetCoText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_CO_X, PAGE_FIRE_BUTTON_RESET_CO_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      message_log(INFO, "put co button back");
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(buttonResetCoText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonResetCoText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_CO_X, PAGE_FIRE_BUTTON_RESET_CO_Y);
      buttonFireResetCoActive = false;
    }
  }

  // Alarm Test Button
  if (buttonFireAlarmTestActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(buttonAlarmTestText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonAlarmTestText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ALARM_TEST_X, PAGE_FIRE_BUTTON_ALARM_TEST_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(buttonAlarmTestText1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(buttonAlarmTestText2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ALARM_TEST_X, PAGE_FIRE_BUTTON_ALARM_TEST_Y);
      buttonFireAlarmTestActive = false;
    }
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  displayValCol1.deleteSprite();
  displayValCol2.deleteSprite();
  displayValCol3.deleteSprite();
  displayValCol4.deleteSprite();

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_FIRE
// ####################################################################################################

void touch_page_fire(const uint32_t xS,const uint32_t yS) {

  char logBuf[LOG_BUF_LEN];

  // Have to be in read/write mode, not read-only mode, to push fire buttons
  if (deviceModeFire != DEVICE_MODE_FIRE_RW) {
     return;
  }

  // Ack button
  if (buzzerOn) {
    if ((xS > PAGE_FIRE_BUTTON_ACK_X) && (xS < (PAGE_FIRE_BUTTON_ACK_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_FIRE_BUTTON_ACK_Y) && (yS < (PAGE_FIRE_BUTTON_ACK_Y + DISPLAY_BUTTON_HEIGHT))) {
      message_log(INFO, "...Fire ack button touched");
      snprintf(logBuf, sizeof(logBuf), "Display %s fire ack button pressed", deviceLocationName);
      activity_log(logBuf);
      buttonMillis        = millis();
      buttonActiveDisplay = false;
      buttonFireAckActive = true;
      button_pressed_fire_ack();
      return;
    }
  }

  // Fire controller must be online for other buttons
  if (!fireControllerStatus) {
     return;
  }

  if (smokeActionEnable) {
    // Silence Smokebutton pressed
    if ((xS > PAGE_FIRE_BUTTON_SILENCE_X) && (xS < (PAGE_FIRE_BUTTON_SILENCE_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_FIRE_BUTTON_SILENCE_Y) && (yS < (PAGE_FIRE_BUTTON_SILENCE_Y + DISPLAY_BUTTON_HEIGHT))) {
      message_log(INFO, "...Fire silence button touched");
      snprintf(logBuf, sizeof(logBuf), "Display %s fire silence button pressed", deviceLocationName);
      activity_log(logBuf);
      buttonMillis            = millis();
      buttonActiveDisplay     = false;
      buttonFireSilenceActive = true;
      button_pressed_fire_silence();
      return;
    }
    // Reset Smoke button pressed
    if ((xS > PAGE_FIRE_BUTTON_RESET_SMOKE_X) && (xS < (PAGE_FIRE_BUTTON_RESET_SMOKE_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_FIRE_BUTTON_RESET_SMOKE_Y) && (yS < (PAGE_FIRE_BUTTON_RESET_SMOKE_Y + DISPLAY_BUTTON_HEIGHT))) {
      message_log(INFO, "...Fire reset smoke button touched");
      snprintf(logBuf, sizeof(logBuf), "Display %s reset smoke button pressed", deviceLocationName);
      activity_log(logBuf);
      buttonMillis               = millis();
      buttonActiveDisplay        = false;
      buttonFireResetSmokeActive = true;
      button_pressed_fire_reset_smoke();
      return;
    }
    if ((xS > PAGE_FIRE_BUTTON_ALARM_TEST_X) && (xS < (PAGE_FIRE_BUTTON_ALARM_TEST_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_FIRE_BUTTON_ALARM_TEST_Y) && (yS < (PAGE_FIRE_BUTTON_ALARM_TEST_Y + DISPLAY_BUTTON_HEIGHT))) {
      message_log(INFO, "...Fire alarm test button touched");
      snprintf(logBuf, sizeof(logBuf), "Display %s fire alarm test button pressed", deviceLocationName);
      activity_log(logBuf);
      buttonMillis              = millis();
      buttonActiveDisplay       = false;
      buttonFireAlarmTestActive = true;
      button_pressed_fire_alarm_test();
      return;
    }
  }
  if (coActionEnable) {
    // Reset CO button pressed
    if ((xS > PAGE_FIRE_BUTTON_RESET_CO_X) && (xS < (PAGE_FIRE_BUTTON_RESET_CO_X + DISPLAY_BUTTON_WIDTH)) &&
        (yS > PAGE_FIRE_BUTTON_RESET_CO_Y) && (yS < (PAGE_FIRE_BUTTON_RESET_CO_Y + DISPLAY_BUTTON_HEIGHT))) {
      message_log(INFO, "...Fire reset CO button touched");
      snprintf(logBuf, sizeof(logBuf), "Display %s fire reset CO button pressed", deviceLocationName);
      activity_log(logBuf);
      buttonMillis            = millis();
      buttonActiveDisplay     = false;
      buttonFireResetCoActive = true;
      button_pressed_fire_reset_co();
      return;
    }
  }

}


