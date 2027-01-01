// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "fire.h"
#include "pageFire.h"
#include "pageDisplayUtilities.h"
#include "pageDisplay.h"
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

const char pageFireHeaderText[]         = "Fire Alarm";
const char fireCol0Header[]             = "Location";
const char fireCol1Header[]             = "Status";
const char fireCol2Header[]             = "Smoke";
const char fireCol3Header[]             = "CO";
const char fireCol4Header[]             = "Heat";
const char fireCol0MaxValue[]           = "Midship Mess";
const char fireSilenceHeader[]          = "Silence:";
const char fireAutoVerifyHeader[]       = "Auto Verify:";
const char fireAlarmHeader[]            = "Alarm:";
const char fireValueInstalled[]         = "Yes";
const char fireValueAlarm[]             = "Alarm";
const char fireValueSilenced[]          = "Silenced";
const char fireValueStatusNorm[]        = "Online";
const char fireValuePowerNorm[]         = "Online";
const char fireValuePowerFail[]         = "Fault";
const char fireValueVerify[]            = "Verify";
const char fireValueSilence[]           = "Silence";
const char fireSilenceTimerHeader[]     = "Silence: ";
const char firePowerPrimaryHeader[]     = "Power Primary: ";
const char firePowerAlternateHeader[]   = "Power Alternate: ";
const char fireButtonAck[]              = "Ack";
const char fireButtonSilence1[]         = "Silence";
const char fireButtonSilence2[]         = "Smoke";
const char fireButtonResetSmoke1[]      = "Reset";
const char fireButtonResetSmoke2[]      = "Smoke";
const char fireButtonResetCo1[]         = "Reset";
const char fireButtonResetCo2[]         = "CO";
const char fireButtonAlarmTest1[]       = "Alarm";
const char fireButtonAlarmTest2[]       = "Test";
const char fireControllerStatusHeader[] = "Fire Controller: ";


// ####################################################################################################
// Global Variables
// ####################################################################################################

TFT_eSprite fireTimer = TFT_eSprite(&tft);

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
static bool            fireSmokeActionEnablePrevDisplay;
static bool            fireCoActionEnablePrevDisplay;
static fireTimer_t     fireAutoVerifyTimerPrevDisplay;
static fireTimer_t     fireAlarmTimerPrevDisplay;
static bool            fireButtonFireResetCoActive;
static bool            fireButtonFireAlarmTestActive;
static bool            fireButtonFireSilenceActive;
static bool            fireButtonFireResetSmokeActive;
static bool            fireButtonFireAckActive;
static bool            buzzerOnPrevDisplay;
static uint16_t        fireCol0Width;
static uint8_t         fireCol1Width;
static uint8_t         fireCol2Width;
static uint8_t         fireCol3Width;
static uint8_t         fireCol4Width;
static uint16_t        fireCol1X;
static uint16_t        fireCol2X;
static uint16_t        fireCol3X;
static uint16_t        fireCol4X;
static uint16_t        fireCol5X;
static TFT_eSprite     fireValCol1 = TFT_eSprite(&tft);
static TFT_eSprite     fireValCol2 = TFT_eSprite(&tft);
static TFT_eSprite     fireValCol3 = TFT_eSprite(&tft);
static TFT_eSprite     fireValCol4 = TFT_eSprite(&tft);
static uint8_t         fireFaultWidth;
static uint8_t         fireAlarmWidth;
static uint8_t         fireOfflineWidth;
static uint8_t         fireControllerStatusWidth;
static uint8_t         fireVerifyWidth;
static uint8_t         fireSilencedWidth;
static uint8_t         firePowerPrimaryWidth;
static uint8_t         firePowerAlternateWidth;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void fire_config_button  (const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);
void fire_config_button  (const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);
void fire_config_button_2(const uint16_t x, const uint16_t y, const char *buttonText, const buttonMode_t buttonMode);
void button_pressed_fire_alarm_test (void);
void button_pressed_fire_reset_co   (void);
void button_pressed_fire_reset_smoke(void);
void button_pressed_fire_ack        (void);
void button_pressed_fire_silence    (void);


// ####################################################################################################
// Display Page Fire
// ####################################################################################################

void display_page_fire_configure(void) {

  uint8_t i;

  message_log(INFO, "Configuring display page fire...");

  fireCol1Width             = tft.textWidth(fireCol1Header);
  fireCol2Width             = tft.textWidth(fireCol2Header);
  fireCol3Width             = tft.textWidth(fireCol3Header);
  fireCol4Width             = tft.textWidth(fireCol4Header);
  fireFaultWidth            = tft.textWidth(displayValueFault);
  fireAlarmWidth            = tft.textWidth(fireValueAlarm);
  fireOfflineWidth          = tft.textWidth(displayValueOffline);
  fireSilencedWidth         = tft.textWidth(fireValueSilenced);
  fireVerifyWidth           = tft.textWidth(fireValueVerify);
  fireControllerStatusWidth = tft.textWidth(fireControllerStatusHeader);
  firePowerPrimaryWidth     = tft.textWidth(firePowerPrimaryHeader);
  firePowerAlternateWidth   = tft.textWidth(firePowerAlternateHeader);

  if (firePowerPrimaryWidth > fireControllerStatusWidth) {
    fireControllerStatusWidth = firePowerPrimaryWidth;
  }
  if (firePowerAlternateWidth > fireControllerStatusWidth) {
    fireControllerStatusWidth = firePowerAlternateWidth;
  }
  fireControllerStatusWidth += 5;

  if (fireOfflineWidth > fireCol1Width) {
    fireCol1Width = fireOfflineWidth;
  }

  if (fireFaultWidth > fireCol2Width) {
    fireCol2Width = fireFaultWidth;
  }
  if (fireAlarmWidth > fireCol2Width) {
    fireCol2Width = fireAlarmWidth;
  }
  if (fireSilencedWidth > fireCol2Width) {
    fireCol2Width = fireSilencedWidth;
  }
  if (fireVerifyWidth > fireCol2Width) {
    fireCol2Width = fireVerifyWidth;
  }

  if (fireFaultWidth > fireCol3Width) {
    fireCol3Width = fireFaultWidth;
  }
  if (fireAlarmWidth > fireCol3Width) {
    fireCol3Width = fireAlarmWidth;
  }

  if (fireFaultWidth > fireCol4Width) {
    fireCol4Width = fireFaultWidth;
  }
  if (fireAlarmWidth > fireCol4Width) {
    fireCol4Width = fireAlarmWidth;
  }

  fireCol0Width = 0;
  for (i = 0; i < STATION_COUNT; i++) {
    tft.setFreeFont(DISPLAY_FONT);
    if (tft.textWidth(STATION_SHORT_NAMES[i]) > fireCol0Width) {
      fireCol0Width = tft.textWidth(STATION_SHORT_NAMES[i]);
    }
  }

  // Page One column start x position
  fireCol1X = fireCol0Width                 + DISPLAY_HEADER_X_INTERVAL;
  fireCol2X = fireCol1X     + fireCol1Width + DISPLAY_HEADER_X_INTERVAL;
  fireCol3X = fireCol2X     + fireCol2Width + DISPLAY_HEADER_X_INTERVAL;
  fireCol4X = fireCol3X     + fireCol3Width + DISPLAY_HEADER_X_INTERVAL;
  fireCol5X = fireCol4X     + fireCol4Width + DISPLAY_HEADER_X_INTERVAL;

  fireValCol1.setColorDepth(1);
  fireValCol1.createSprite(fireCol1Width, DISPLAY_FONT_HEIGHT);
  fireValCol1.setTextDatum(TL_DATUM);
  fireValCol1.setFreeFont(DISPLAY_FONT);

  fireValCol2.setColorDepth(1);
  fireValCol2.createSprite(fireCol2Width, DISPLAY_FONT_HEIGHT);
  fireValCol2.setTextDatum(TC_DATUM);
  fireValCol2.setFreeFont(DISPLAY_FONT);

  fireValCol3.setColorDepth(1);
  fireValCol3.createSprite(fireCol3Width, DISPLAY_FONT_HEIGHT);
  fireValCol3.setTextDatum(TC_DATUM);
  fireValCol3.setFreeFont(DISPLAY_FONT);

  fireValCol4.setColorDepth(1);
  fireValCol4.createSprite(fireCol4Width, DISPLAY_FONT_HEIGHT);
  fireValCol4.setTextDatum(TC_DATUM);
  fireValCol4.setFreeFont(DISPLAY_FONT);

  fireTimer.setColorDepth(1);
  fireTimer.createSprite(fireControllerStatusWidth, DISPLAY_FONT_HEIGHT);
  fireTimer.setTextDatum(TL_DATUM);
  fireTimer.setFreeFont(DISPLAY_FONT);

  message_log(INFO, "...Display page fire configuration complete");

}


// ####################################################################################################
// Display Page Fire
// ####################################################################################################

void display_page_fire(const bool newPage) {

  uint8_t i;
  uint8_t datum;
  char    timerString[PAGE_FIRE_SILENCE_TIMER_LENGTH];
  bool    forceStationUpdate;

  // Ensure we are on the default datum
  tft.setTextDatum(TL_DATUM);
  tft.setFreeFont(DISPLAY_FONT);
 
  if (newPage) {
    display_draw_header(pageFireHeaderText);
    tft.setFreeFont(DISPLAY_FONT);
    tft.drawString(fireCol0Header, 0, DISPLAY_LINE_1_Y);
    tft.drawString(fireCol1Header, fireCol1X, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(fireCol2Header, fireCol2X + fireCol2Width / 2, DISPLAY_LINE_1_Y);
    tft.drawString(fireCol3Header, fireCol3X + fireCol3Width / 2, DISPLAY_LINE_1_Y);
    tft.drawString(fireCol4Header, fireCol4X + fireCol4Width / 2, DISPLAY_LINE_1_Y);
    tft.setTextDatum(TL_DATUM);

    tft.drawLine(0,                         DISPLAY_SEPARATOR_Y,
                 fireCol0Width,             DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(fireCol1X,                 DISPLAY_SEPARATOR_Y,
                 fireCol1X + fireCol1Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(fireCol2X,                 DISPLAY_SEPARATOR_Y,
                 fireCol2X + fireCol2Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(fireCol3X,                 DISPLAY_SEPARATOR_Y,
                 fireCol3X + fireCol3Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawLine(fireCol4X,                 DISPLAY_SEPARATOR_Y,
                 fireCol4X + fireCol4Width, DISPLAY_SEPARATOR_Y, TFT_WHITE);

    tft.drawString(fireControllerStatusHeader, 0, DISPLAY_CONTROLLER_STATUS_Y);
    tft.drawString(firePowerPrimaryHeader,     0, PAGE_FIRE_POWER_PRIMARY_Y);
    tft.drawString(firePowerAlternateHeader,   0, PAGE_FIRE_POWER_ALTERNATE_Y);

    // Ack Button
    display_draw_button(displayButtonAck,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREY);

    // Menu button
    display_draw_button_menu_inactive();

    fireSilenceTimerActivePrevDisplay    = false;
    fireAutoVerifyTimerActivePrevDisplay = false;
    fireAlarmTimerActivePrevDisplay      = false;
    buzzerOnPrevDisplay                  = false;
    fireButtonFireResetSmokeActive       = false;
    fireButtonFireResetCoActive          = false;
    fireButtonFireSilenceActive          = false;
    fireButtonFireAckActive              = false;

  }

  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    if (buzzerOn != buzzerOnPrevDisplay) {
      buzzerOnPrevDisplay = buzzerOn;
      if (buzzerOn) {
        display_draw_button(displayButtonAck,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREEN);
        message_log(INFO, "Fire ack button enabled");
      }
      else {
        display_draw_button(displayButtonAck,PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y,BUTTON_STATE_GREY);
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
      displayItem.drawString(displayValueOnline, 0, 0);
      displayItem.pushSprite(fireControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
    }
    else {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueOffline, 0, 0);
      displayItem.pushSprite(fireControllerStatusWidth, DISPLAY_CONTROLLER_STATUS_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      for (i = 0; i < STATION_COUNT; i++) {
        fireStationSynced[i]  = false;
      }
    }
  }

  if ((smokeActionEnable != fireSmokeActionEnablePrevDisplay) ||
      (coActionEnable    != fireCoActionEnablePrevDisplay)) {
    forceStationUpdate = true;
  }

  if (newPage || forceStationUpdate) {

    fireSmokeActionEnablePrevDisplay = smokeActionEnable;
    fireCoActionEnablePrevDisplay    = coActionEnable;

    // Silence Button
    if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(fireButtonSilence1,fireButtonSilence2,PAGE_FIRE_BUTTON_SILENCE_X,PAGE_FIRE_BUTTON_SILENCE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(fireButtonSilence1,fireButtonSilence2,PAGE_FIRE_BUTTON_SILENCE_X,PAGE_FIRE_BUTTON_SILENCE_Y,BUTTON_STATE_GREY);
    }

    // Reset Smoke Button
     if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(fireButtonResetSmoke1,fireButtonResetSmoke2,PAGE_FIRE_BUTTON_RESET_SMOKE_X,PAGE_FIRE_BUTTON_RESET_SMOKE_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(fireButtonResetSmoke1,fireButtonResetSmoke2,PAGE_FIRE_BUTTON_RESET_SMOKE_X,PAGE_FIRE_BUTTON_RESET_SMOKE_Y,BUTTON_STATE_GREY);
    }

    // Reset CO Button
    if (fireControllerStatus && coActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(fireButtonResetCo1,fireButtonResetCo2,PAGE_FIRE_BUTTON_RESET_CO_X,PAGE_FIRE_BUTTON_RESET_CO_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(fireButtonResetCo1,fireButtonResetCo2,PAGE_FIRE_BUTTON_RESET_CO_X,PAGE_FIRE_BUTTON_RESET_CO_Y,BUTTON_STATE_GREY);
    }

    // Alarm Test Button
    if (fireControllerStatus && smokeActionEnable && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
      display_draw_button2(fireButtonAlarmTest1,fireButtonAlarmTest2,PAGE_FIRE_BUTTON_ALARM_TEST_X,PAGE_FIRE_BUTTON_ALARM_TEST_Y,BUTTON_STATE_INACTIVE);
    }
    else {
      display_draw_button2(fireButtonAlarmTest1,fireButtonAlarmTest2,PAGE_FIRE_BUTTON_ALARM_TEST_X,PAGE_FIRE_BUTTON_ALARM_TEST_Y,BUTTON_STATE_GREY);
    }

  }

  // Power Primary Status
  if ((firePwrStatPri != firePwrStatPriPrevDisplay) || newPage) {

    firePwrStatPriPrevDisplay = firePwrStatPri;

    if (firePwrStatPri == FIRE_POWER_ACTIVE) {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(fireValuePowerNorm, 0, 0);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else if (firePwrStatPri == FIRE_POWER_FAULT) {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(fireValuePowerFail, 0, 0);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.fillSprite(0);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_PRIMARY_VAL_Y);
    }
  }

  if ((firePwrStatAlt != firePwrStatAltPrevDisplay) || newPage) {

    firePwrStatAltPrevDisplay = firePwrStatAlt;

    if (firePwrStatAlt == FIRE_POWER_ACTIVE) {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_GREEN, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(fireValuePowerNorm, 0, 0);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
    }
    else if (firePwrStatAlt == FIRE_POWER_FAULT) {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_RED, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(fireValuePowerFail, 0, 0);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    else {
      displayItem.fillSprite(TFT_BLACK);
      displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayItem.setFreeFont(DISPLAY_FONT);
      displayItem.drawString(displayValueDash, 0, 0);
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_POWER_ALTERNATE_VAL_Y);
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
          fireValCol1.fillSprite(0);
          fireValCol1.drawString(displayValueOnline, 0, 0);
          fireValCol1.setBitmapColor(TFT_GREEN, TFT_BLACK);
          fireValCol1.pushSprite(fireCol1X, datum - DISPLAY_SPRITE_DELTA_Y);
        }

        if (fireStationSmokeInstalled[i]) {
          if (fireStationVerify[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_VERIFY) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_VERIFY;
              fireValCol2.fillSprite(0);
              fireValCol2.drawString(fireValueVerify, fireCol2Width / 2, 0);
              fireValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSmokeAlarm[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_ALARM;
              fireValCol2.fillSprite(0);
              fireValCol2.drawString(fireValueAlarm, fireCol2Width / 2, 0);
              fireValCol2.setBitmapColor(TFT_RED, TFT_BLACK);
              fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSmokeFault[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_FAULT) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_FAULT;
              fireValCol2.fillSprite(0);
              fireValCol2.drawString(displayValueFault, fireCol2Width / 2, 0);
              fireValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationSilenced[i]) {
            if ((fireStationSmokePrevDisplay[i] != STATUS_SILENCED) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_SILENCED;
              fireValCol2.fillSprite(0);
              fireValCol2.drawString(fireValueSilenced, fireCol2Width / 2, 0);
              fireValCol2.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationSmokePrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationSmokePrevDisplay[i] = STATUS_INSTALLED;
              fireValCol2.fillSprite(0);
              fireValCol2.drawXBitmap((fireCol2Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              fireValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
              fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
            }

          }
        }
        else {
          if ((fireStationSmokePrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationSmokePrevDisplay[i] = STATUS_NOTINSTALLED;
            fireValCol2.fillSprite(0);
            fireValCol2.drawString(displayValueDash, fireCol2Width / 2, 0);
            fireValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
            fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }

        if (fireStationCoInstalled[i]) {

          if (fireStationCoAlarm[i]) {
            if ((fireStationCoPrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_ALARM;
              fireValCol3.fillSprite(0);
              fireValCol3.drawString(fireValueAlarm, fireCol3Width / 2, 0);
              fireValCol3.setBitmapColor(TFT_RED, TFT_BLACK);
              fireValCol3.pushSprite(fireCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else if (fireStationCoFault[i]) {
            if ((fireStationCoPrevDisplay[i] != STATUS_FAULT) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_FAULT;
              fireValCol3.fillSprite(0);
              fireValCol3.drawString(displayValueFault, fireCol3Width / 2, 0);
              fireValCol3.setBitmapColor(TFT_ORANGE, TFT_BLACK);
              fireValCol3.pushSprite(fireCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationCoPrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationCoPrevDisplay[i] = STATUS_INSTALLED;
              fireValCol3.fillSprite(0);
              fireValCol3.drawXBitmap((fireCol3Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              fireValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
              fireValCol3.pushSprite(fireCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
        }
        else {
          if ((fireStationCoPrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationCoPrevDisplay[i] = STATUS_NOTINSTALLED;
            fireValCol3.fillSprite(0);
            fireValCol3.drawString(displayValueDash, fireCol3Width / 2, 0);
            fireValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
            fireValCol3.pushSprite(fireCol3X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }

        if (fireStationHeatInstalled[i]) {

          if (fireStationHeatAlarm[i]) {
            if ((fireStationHeatPrevDisplay[i] != STATUS_ALARM) || newPage || forceStationUpdate) {
              fireStationHeatPrevDisplay[i] = STATUS_ALARM;
              fireValCol4.fillSprite(TFT_BLACK);
              fireValCol4.setBitmapColor(TFT_RED, TFT_BLACK);
              fireValCol4.drawString(fireValueAlarm, fireCol4Width / 2, 0);
              fireValCol4.pushSprite(fireCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
          else {
            if ((fireStationHeatPrevDisplay[i] != STATUS_INSTALLED) || newPage || forceStationUpdate) {
              fireStationHeatPrevDisplay[i] = STATUS_INSTALLED;
              fireValCol4.fillSprite(TFT_BLACK);
              fireValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
              fireValCol4.drawXBitmap((fireCol4Width / 2) - (DISPLAY_BITMAP_CHECKMARK_WIDTH / 2), 0,
                                         bitmapCheckmark, DISPLAY_BITMAP_CHECKMARK_WIDTH, DISPLAY_BITMAP_CHECKMARK_HEIGHT, 1);
              fireValCol4.pushSprite(fireCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
            }
          }
        }
        else {
          if ((fireStationHeatPrevDisplay[i] != STATUS_NOTINSTALLED) || newPage || forceStationUpdate) {
            fireStationHeatPrevDisplay[i] = STATUS_NOTINSTALLED;
            fireValCol4.fillSprite(TFT_BLACK);
            fireValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
            fireValCol4.drawString(displayValueDash, fireCol4Width / 2, 0);
            fireValCol4.pushSprite(fireCol4X, datum - DISPLAY_SPRITE_DELTA_Y);
          }
        }
      }
      else {

        // Not synced
        if (fireStationSyncedPrevDisplay[i] || newPage || forceStationUpdate) {
          fireStationSyncedPrevDisplay[i] = false;
          fireValCol1.fillSprite(0);
          fireValCol1.setFreeFont(DISPLAY_FONT);
          if (fireControllerStatus) {
            fireValCol1.drawString(displayValueOffline, 0, 0);
            fireValCol1.setBitmapColor(TFT_RED, TFT_BLACK);
          }
          else {
            fireValCol1.drawString(displayValueDash, fireCol1Width / 2, 0);
            fireValCol1.setBitmapColor(TFT_WHITE, TFT_BLACK);
          }
          fireValCol1.pushSprite(fireCol1X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationSmokePrevDisplay[i] = STATUS_NONE;
          fireValCol2.fillSprite(0);
          fireValCol2.drawString(displayValueDash, fireCol2Width / 2, 0);
          fireValCol2.setBitmapColor(TFT_WHITE, TFT_BLACK);
          fireValCol2.pushSprite(fireCol2X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationCoPrevDisplay[i] = STATUS_NONE;
          fireValCol3.fillSprite(0);
          fireValCol3.drawString(displayValueDash, fireCol3Width / 2, 0);
          fireValCol3.setBitmapColor(TFT_WHITE, TFT_BLACK);
          fireValCol3.pushSprite(fireCol3X, datum - DISPLAY_SPRITE_DELTA_Y);

          fireStationHeatPrevDisplay[i] = STATUS_NONE;
          fireValCol4.fillSprite(0);
          fireValCol4.drawString(displayValueDash, fireCol4Width / 2, 0);
          fireValCol4.setBitmapColor(TFT_WHITE, TFT_BLACK);
          fireValCol4.pushSprite(fireCol4X, datum - DISPLAY_SPRITE_DELTA_Y);

        }
      }
      datum += DISPLAY_LINE_INTERVAL;
    }

  }

  // Alarm timer
  if (fireAlarmTimerActive) {
    if ((fireAlarmTimerActive != fireAlarmTimerActivePrevDisplay) || newPage) {
      fireAlarmTimerActivePrevDisplay = fireAlarmTimerActive;
      fireTimer.fillSprite(0);
      fireTimer.drawString(fireAlarmHeader, 0, 0);
      fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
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
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireAlarmTimerActive != fireAlarmTimerActivePrevDisplay) || newPage) {
      fireAlarmTimerActivePrevDisplay = fireAlarmTimerActive;
      if (!fireAutoVerifyTimerActivePrevDisplay && !fireSilenceTimerActivePrevDisplay) {
        fireTimer.fillSprite(0);
        fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }

  // Verify countdown timer (overridden by alarm timer)
  if (fireAutoVerifyTimerActive && !fireAlarmTimerActive) {
    if ((fireAutoVerifyTimerActive != fireAutoVerifyTimerActivePrevDisplay) || newPage) {
      fireAutoVerifyTimerActivePrevDisplay = fireAutoVerifyTimerActive;
      fireTimer.fillSprite(0);
      fireTimer.drawString(fireAutoVerifyHeader, 0, 0);
      fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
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
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireAutoVerifyTimerActive != fireAutoVerifyTimerActivePrevDisplay) || newPage) {
      fireAutoVerifyTimerActivePrevDisplay = fireAutoVerifyTimerActive;
      if (!fireAlarmTimerActivePrevDisplay && !fireSilenceTimerActivePrevDisplay) {
        fireTimer.fillSprite(0);
        fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }

  // Silence countdown timer (overridden by verify countdown timer and alarm timer)
  if (fireSilenceTimerActive && !fireAutoVerifyTimerActive && !fireAlarmTimerActive) {
    if ((fireSilenceTimerActive != fireSilenceTimerActivePrevDisplay) || newPage) {
      fireSilenceTimerActivePrevDisplay = fireSilenceTimerActive;
      fireTimer.fillSprite(0);
      fireTimer.drawString(fireSilenceHeader, 0, 0);
      fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
      fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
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
      displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
    }
  }
  else {
    if ((fireSilenceTimerActive != fireSilenceTimerActivePrevDisplay) || newPage) {
      fireSilenceTimerActivePrevDisplay = fireSilenceTimerActive;
      if (!fireAutoVerifyTimerActivePrevDisplay && !fireAlarmTimerActivePrevDisplay) {
        fireTimer.fillSprite(0);
        fireTimer.setBitmapColor(TFT_WHITE, TFT_BLACK);
        fireTimer.pushSprite(0, PAGE_FIRE_SILENCE_TIMER_Y);
        displayItem.fillSprite(0);
        displayItem.setBitmapColor(TFT_WHITE, TFT_BLACK);
        displayItem.pushSprite(fireControllerStatusWidth, PAGE_FIRE_SILENCE_TIMER_Y - 1);
      }
    }
  }


  // Ack Button
  if (fireButtonFireAckActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(displayButtonAck, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(displayButtonAck, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2);
      displayButton.setBitmapColor(DISPLAY_BUTTON_COLOUR_GREY, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ACK_X, PAGE_FIRE_BUTTON_ACK_Y);
      fireButtonFireAckActive = false;
    }
  }

  // Silence Button
  if (fireButtonFireSilenceActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(fireButtonSilence1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonSilence2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_SILENCE_X, PAGE_FIRE_BUTTON_SILENCE_Y);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(fireButtonSilence1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonSilence2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_SILENCE_X, PAGE_FIRE_BUTTON_SILENCE_Y);
      fireButtonFireSilenceActive = false;
    }
  }

  // Reset Smoke Button
  if (fireButtonFireResetSmokeActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(fireButtonResetSmoke1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonResetSmoke2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_SMOKE_X, PAGE_FIRE_BUTTON_RESET_SMOKE_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(fireButtonResetSmoke1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonResetSmoke2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_SMOKE_X, PAGE_FIRE_BUTTON_RESET_SMOKE_Y);
      fireButtonFireResetSmokeActive = false;
    }
  }

  // Reset CO Button
  if (fireButtonFireResetCoActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(fireButtonResetCo1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonResetCo2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_CO_X, PAGE_FIRE_BUTTON_RESET_CO_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      message_log(INFO, "put co button back");
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(fireButtonResetCo1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonResetCo2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_RESET_CO_X, PAGE_FIRE_BUTTON_RESET_CO_Y);
      fireButtonFireResetCoActive = false;
    }
  }

  // Alarm Test Button
  if (fireButtonFireAlarmTestActive && (deviceMode == DEVICE_MODE_FIRE) && (deviceModeFire == DEVICE_MODE_FIRE_RW)) {
    if (!buttonActiveDisplay) {
      buttonActiveDisplay = true;
      displayButton.fillSprite(1);
      displayButton.fillRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 0);
      displayButton.drawString(fireButtonAlarmTest1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonAlarmTest2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_BLACK, TFT_WHITE);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ALARM_TEST_X, PAGE_FIRE_BUTTON_ALARM_TEST_Y);
    }
    if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS)) {
      displayButton.fillSprite(0);
      displayButton.drawRoundRect(0, 0, DISPLAY_BUTTON_WIDTH, DISPLAY_BUTTON_HEIGHT, DISPLAY_BUTTON_RADIUS, 1);
      displayButton.drawString(fireButtonAlarmTest1, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 - DISPLAY_LINE_INTERVAL / 2);
      displayButton.drawString(fireButtonAlarmTest2, DISPLAY_BUTTON_WIDTH / 2, DISPLAY_BUTTON_HEIGHT / 2 + DISPLAY_LINE_INTERVAL / 2);
      displayButton.setBitmapColor(TFT_WHITE, TFT_BLACK);
      displayButton.pushSprite(PAGE_FIRE_BUTTON_ALARM_TEST_X, PAGE_FIRE_BUTTON_ALARM_TEST_Y);
      fireButtonFireAlarmTestActive = false;
    }
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  fireValCol1.deleteSprite();
  fireValCol2.deleteSprite();
  fireValCol3.deleteSprite();
  fireValCol4.deleteSprite();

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
      fireButtonFireAckActive = true;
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
      fireButtonFireSilenceActive = true;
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
      fireButtonFireResetSmokeActive = true;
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
      fireButtonFireAlarmTestActive = true;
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
      fireButtonFireResetCoActive = true;
      button_pressed_fire_reset_co();
      return;
    }
  }

}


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
