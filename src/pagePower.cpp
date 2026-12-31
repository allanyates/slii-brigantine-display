// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pagePower.h"
#include "activityLog.h"
#include "pageDisplay.h"
#include "power.h"
#include "pageDisplayUtilities.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_POWER_LINE_Y             DISPLAY_HEADER_LINE_Y
#define PAGE_POWER_ROW_10_Y           PAGE_POWER_LINE_Y   + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_11_Y           PAGE_POWER_ROW_10_Y + DISPLAY_LINE_INTERVAL + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_12_Y           PAGE_POWER_ROW_11_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_13_Y           PAGE_POWER_ROW_12_Y + DISPLAY_LINE_INTERVAL + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_14_Y           PAGE_POWER_ROW_13_Y + DISPLAY_LINE_INTERVAL + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_15_Y           PAGE_POWER_ROW_14_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_16_Y           PAGE_POWER_ROW_15_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_17_Y           PAGE_POWER_ROW_16_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_18_Y           PAGE_POWER_ROW_17_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_19_Y           PAGE_POWER_ROW_18_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_30_Y           PAGE_POWER_LINE_Y   + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_31_Y           PAGE_POWER_ROW_30_Y + DISPLAY_LINE_INTERVAL + DISPLAY_HEADER_LINE_SPACE_BELOW
#define PAGE_POWER_ROW_32_Y           PAGE_POWER_ROW_31_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_33_Y           PAGE_POWER_ROW_32_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_34_Y           PAGE_POWER_ROW_33_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_35_Y           PAGE_POWER_ROW_34_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_36_Y           PAGE_POWER_ROW_35_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_37_Y           PAGE_POWER_ROW_36_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_38_Y           PAGE_POWER_ROW_37_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_ROW_39_Y           PAGE_POWER_ROW_38_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_COL_1_X            0
#define PAGE_POWER_COL_2_X            150
#define PAGE_POWER_COL_3_X            (DISPLAY_LCD_WIDTH / 2) + 5
#define PAGE_POWER_COL_4_X            PAGE_POWER_COL_3_X + 130
#define PAGE_POWER_LINE_START_X       0
#define PAGE_POWER_LINE_END_X         DISPLAY_LCD_WIDTH
#define PAGE_POWER_LINE_C1A_START_X   0
#define PAGE_POWER_LINE_C1A_START_Y   PAGE_POWER_ROW_10_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_LINE_C1A_END_X     (DISPLAY_LCD_WIDTH/2) - 5
#define PAGE_POWER_LINE_C1A_END_Y     PAGE_POWER_LINE_C1A_START_Y
#define PAGE_POWER_LINE_C1B_START_X   PAGE_POWER_LINE_C1A_START_X
#define PAGE_POWER_LINE_C1B_START_Y   PAGE_POWER_ROW_13_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_LINE_C1B_END_X     PAGE_POWER_LINE_C1A_END_X
#define PAGE_POWER_LINE_C1B_END_Y     PAGE_POWER_LINE_C1B_START_Y
#define PAGE_POWER_LINE_C3A_START_X   (DISPLAY_LCD_WIDTH/2) + 5
#define PAGE_POWER_LINE_C3A_START_Y   PAGE_POWER_ROW_30_Y + DISPLAY_LINE_INTERVAL
#define PAGE_POWER_LINE_C3A_END_X     DISPLAY_LCD_WIDTH
#define PAGE_POWER_LINE_C3A_END_Y     PAGE_POWER_LINE_C3A_START_Y

#define PAGE_POWER_BUTTON_ACK_X       (DISPLAY_BUTTON_MENU_X - DISPLAY_BUTTON_WIDTH - DISPLAY_BUTTON_SPACING)
#define PAGE_POWER_BUTTON_ACK_Y       DISPLAY_BUTTON_MENU_Y

#define PAGE_POWER_SPLIT_LINE_START_X (DISPLAY_LCD_WIDTH/2)
#define PAGE_POWER_SPLIT_LINE_START_Y PAGE_POWER_LINE_Y + 5
#define PAGE_POWER_SPLIT_LINE_END_X   PAGE_POWER_SPLIT_LINE_START_X
#define PAGE_POWER_SPLIT_LINE_END_Y   (DISPLAY_LCD_HEIGHT - DISPLAY_BUTTON_HEIGHT - 5)

#define PAGE_POWER_STATE_Y            (DISPLAY_BUTTON_MENU_Y + 20)
#define PAGE_POWER_VALUE_WIDTH        80


// ####################################################################################################
// Constants
// ####################################################################################################

const char pagePowerHeader[]             = "Electrical Power System";
const char pagePowerUnknownText[]        = "--";
const char pagePowerCcgxActiveText[]     = "Victron CCGX Connected";
const char pagePowerCcgxNotActiveText[]  = "Victron CCGX Not Connected";
const char pagePowerBattChargInactText[] = "Battery Monitor/Charger Absent";
const char pagePowerBattInactText[]      = "Battery Monitor Absent";
const char pagePowerChargInactText[]     = "Battery Charger Absent";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static bool buttonPowerAckActive;
static bool powerBuzzerOnPrevDisplay;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void   button_pressed_power_ack(void);
String power_charger_mode_format(const uint8_t chargerMode);
String power_charger_state_format(const uint8_t chargerState);
String power_charger_error_format(const uint8_t chargerError);


// ####################################################################################################
// Display Page Power
// ####################################################################################################

void display_page_power(const bool newPage) {

  char valueFormatted[FORMATTED_VALUE_LEN];
  bool redraw;

  if (newPage) {

    display_draw_header(pagePowerHeader);
    display_draw_button_menu_inactive();
    display_draw_button(displayButtonAck,PAGE_POWER_BUTTON_ACK_X,PAGE_POWER_BUTTON_ACK_Y,BUTTON_STATE_INACTIVE);

    tft.setFreeFont(DISPLAY_FONT);

    tft.drawString("Main Bus", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_10_Y);
    tft.drawLine(PAGE_POWER_LINE_C1A_START_X, PAGE_POWER_LINE_C1A_START_Y,
                 PAGE_POWER_LINE_C1A_END_X,  PAGE_POWER_LINE_C1A_END_Y  , TFT_WHITE);
    tft.drawString("Voltage:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_11_Y);
    tft.drawString("Power:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_12_Y);


    tft.drawString("Main Battery", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_13_Y);
    tft.drawLine(PAGE_POWER_LINE_C1B_START_X, PAGE_POWER_LINE_C1B_START_Y,
                 PAGE_POWER_LINE_C1B_END_X,  PAGE_POWER_LINE_C1B_END_Y  , TFT_WHITE);
    tft.drawString("State-of-Charge:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_14_Y);
    tft.drawString("Current:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_15_Y);
    tft.drawString("Temperature:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_16_Y);
    tft.drawString("Time-to-Go:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_17_Y);
    tft.drawString("Low Volt Alarm:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_18_Y);
    tft.drawString("Low SoC Alarm:", PAGE_POWER_COL_1_X, PAGE_POWER_ROW_19_Y);

    tft.drawString("Charger (A+B)", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_30_Y);
    tft.drawLine(PAGE_POWER_LINE_C3A_START_X, PAGE_POWER_LINE_C3A_START_Y,
                 PAGE_POWER_LINE_C3A_END_X,  PAGE_POWER_LINE_C3A_END_Y  , TFT_WHITE);
    tft.drawString("Mode:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_31_Y);
    tft.drawString("State:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_32_Y);
    tft.drawString("DC Current:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_33_Y);
    tft.drawString("AC Current:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_34_Y);
    tft.drawString("AC Curr Limit:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_35_Y);
    tft.drawString("Error:", PAGE_POWER_COL_3_X, PAGE_POWER_ROW_36_Y);

    // Vertical line for two columns of data
    tft.drawLine(PAGE_POWER_SPLIT_LINE_START_X, PAGE_POWER_SPLIT_LINE_START_Y,
                 PAGE_POWER_SPLIT_LINE_END_X,   PAGE_POWER_SPLIT_LINE_END_Y, TFT_WHITE);

  }

  // Redraw everything when what is available changes, not just when a value does
  redraw = ((newPage)                                              ||
            (powerCtx.active        != powerDisplay.active)        ||
            (powerCtx.activeBattery != powerDisplay.activeBattery) ||
            (powerCtx.activeCharger != powerDisplay.activeCharger));

  powerDisplay.active        = powerCtx.active;
  powerDisplay.activeBattery = powerCtx.activeBattery;
  powerDisplay.activeCharger = powerCtx.activeCharger;

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    if (buzzerOn != powerBuzzerOnPrevDisplay) {
      powerBuzzerOnPrevDisplay = buzzerOn;
      if (buzzerOn) {
        display_draw_button(displayButtonAck,PAGE_POWER_BUTTON_ACK_X, PAGE_POWER_BUTTON_ACK_Y,BUTTON_STATE_ACTIVE);
        message_log(INFO, "Power ack button enabled");
      }
      else {
        display_draw_button(displayButtonAck,PAGE_POWER_BUTTON_ACK_X, PAGE_POWER_BUTTON_ACK_Y,BUTTON_STATE_GREY);
        message_log(INFO, "Power ack button disabled");
      }
    }
    xSemaphoreGive(buzzerMutex);
  }

  if ((powerCtx.systemBatteryVoltage != powerDisplay.systemBatteryVoltage) || redraw) {
    powerDisplay.systemBatteryVoltage = powerCtx.systemBatteryVoltage;
    if (powerCtx.systemBatteryVoltageValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fV", powerDisplay.systemBatteryVoltage);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_11_Y);
  }

  if ((powerCtx.systemDcSystemPower != powerDisplay.systemDcSystemPower) || redraw) {
    powerDisplay.systemDcSystemPower = powerCtx.systemDcSystemPower;
    if (powerCtx.systemDcSystemPowerValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5dW", powerDisplay.systemDcSystemPower);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_12_Y);
    if (powerCtx.systemBatteryVoltage != 0) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fA", powerDisplay.systemDcSystemPower / powerCtx.systemBatteryVoltage);
    }
    else {
      strncpy(valueFormatted, "N/A", sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X - PAGE_POWER_VALUE_WIDTH, PAGE_POWER_ROW_12_Y);
  }

  if ((powerCtx.systemBatterySoC != powerDisplay.systemBatterySoC) || redraw) {
    powerDisplay.systemBatterySoC = powerCtx.systemBatterySoC;
    if (powerCtx.systemBatterySoCValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1f%%", powerDisplay.systemBatterySoC);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_14_Y);
  }

  if ((powerCtx.systemBatteryCurrent != powerDisplay.systemBatteryCurrent) || redraw) {
    powerDisplay.systemBatteryCurrent = powerCtx.systemBatteryCurrent;
    if (powerCtx.systemBatteryCurrentValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fA", powerDisplay.systemBatteryCurrent);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_15_Y);
  }

  if ((powerCtx.batteryBatteryTemperature != powerDisplay.batteryBatteryTemperature) || redraw) {
    powerDisplay.batteryBatteryTemperature = powerCtx.batteryBatteryTemperature;
    if (powerCtx.batteryBatteryTemperatureValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fC", powerDisplay.batteryBatteryTemperature);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_16_Y);
  }

  if ((powerCtx.systemBatteryTimeToGo != powerDisplay.systemBatteryTimeToGo) || redraw) {
    powerDisplay.systemBatteryTimeToGo = powerCtx.systemBatteryTimeToGo;
    displayPower.fillSprite(0);
    if (powerCtx.systemBatteryTimeToGoValid) {
      if (powerDisplay.systemBatteryTimeToGo == 0) {
        displayPower.drawString("-", 0, 0);
      }
      else {
        snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fh", (float)powerDisplay.systemBatteryTimeToGo / 60 / 60);
        displayPower.drawString(valueFormatted, 0, 0);
      }
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
      displayPower.drawString(valueFormatted, 0, 0);
    }
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_17_Y);
  }

  if ((powerCtx.batteryLowVoltageAlarm != powerDisplay.batteryLowVoltageAlarm) || redraw) {
    powerDisplay.batteryLowVoltageAlarm = powerCtx.batteryLowVoltageAlarm;
    if (powerCtx.batteryLowVoltageAlarmValid) {
      if (powerDisplay.batteryLowVoltageAlarm) {
        strncpy(valueFormatted, displayValueFault, sizeof(valueFormatted));
      }
      else {
        strncpy(valueFormatted, displayValueNone, sizeof(valueFormatted));
      }
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_18_Y);
  }

  if ((powerCtx.batteryLowSoCAlarm != powerDisplay.batteryLowSoCAlarm) || redraw) {
    powerDisplay.batteryLowSoCAlarm = powerCtx.batteryLowSoCAlarm;
    if (powerCtx.batteryLowSoCAlarmValid) {
      if (powerDisplay.batteryLowSoCAlarm) {
        strncpy(valueFormatted, displayValueFault, sizeof(valueFormatted));
      }
      else {
        strncpy(valueFormatted, displayValueNone, sizeof(valueFormatted));
      }
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_2_X, PAGE_POWER_ROW_19_Y);
  }

  if ((powerCtx.chargerMode != powerDisplay.chargerMode) || redraw) {
    powerDisplay.chargerMode = powerCtx.chargerMode;
    if (powerCtx.chargerModeValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", power_charger_mode_format(powerDisplay.chargerMode).c_str());
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_31_Y);
  }

  if ((powerCtx.chargerState != powerDisplay.chargerState) || redraw) {
    powerDisplay.chargerState = powerCtx.chargerState;
    if (powerCtx.chargerStateValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", power_charger_state_format(powerDisplay.chargerState).c_str());
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_32_Y);
  }

  if ((powerCtx.chargerOutput1Current != powerDisplay.chargerOutput1Current) || redraw) {
    powerDisplay.chargerOutput1Current = powerCtx.chargerOutput1Current;
    if (powerCtx.chargerOutput1CurrentValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fA", powerDisplay.chargerOutput1Current);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_33_Y);
  }

  if ((powerCtx.chargerAcCurrent != powerDisplay.chargerAcCurrent) || redraw) {
    powerDisplay.chargerAcCurrent = powerCtx.chargerAcCurrent;
    if (powerCtx.chargerAcCurrentValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fA", powerDisplay.chargerAcCurrent);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_34_Y);
  }

  if ((powerCtx.chargerAcCurrentLimit != powerDisplay.chargerAcCurrentLimit) || redraw) {
    powerDisplay.chargerAcCurrentLimit = powerCtx.chargerAcCurrentLimit;
    if (powerCtx.chargerAcCurrentLimitValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%5.1fA", powerDisplay.chargerAcCurrentLimit);
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_35_Y);
  }

  if ((powerCtx.chargerErrorCode != powerDisplay.chargerErrorCode) || redraw) {
    powerDisplay.chargerErrorCode = powerCtx.chargerErrorCode;
    if (powerCtx.chargerErrorCodeValid) {
      snprintf(valueFormatted, sizeof(valueFormatted), "%s", power_charger_error_format(powerDisplay.chargerErrorCode).c_str());
    }
    else {
      strncpy(valueFormatted, pagePowerUnknownText, sizeof(valueFormatted));
    }
    displayPower.fillSprite(0);
    displayPower.drawString(valueFormatted, 0, 0);
    displayPower.setBitmapColor(TFT_WHITE, TFT_BLACK);
    displayPower.pushSprite(PAGE_POWER_COL_4_X, PAGE_POWER_ROW_36_Y);
  }

  // What is connected
  if (redraw) {
    tft.fillRect(0, PAGE_POWER_STATE_Y, PAGE_POWER_BUTTON_ACK_X - DISPLAY_BUTTON_SPACING, DISPLAY_LCD_HEIGHT-PAGE_POWER_STATE_Y, TFT_BLACK);
    tft.setFreeFont(DISPLAY_FONT);

    if (!powerCtx.active) {
      tft.drawString(pagePowerCcgxNotActiveText, 0, PAGE_POWER_STATE_Y);
    }
    else {
      tft.drawString(pagePowerCcgxActiveText, 0, PAGE_POWER_STATE_Y);
      if (!powerCtx.activeBattery && !powerCtx.activeBattery) {
        tft.drawString(pagePowerBattChargInactText, 0, PAGE_POWER_STATE_Y + DISPLAY_FONT_HEIGHT);
      }
      else if (!powerCtx.activeBattery) {
        tft.drawString(pagePowerBattInactText, 0, PAGE_POWER_STATE_Y + DISPLAY_FONT_HEIGHT);
      }
      else if (!powerCtx.activeBattery) {
        tft.drawString(pagePowerChargInactText, 0, PAGE_POWER_STATE_Y + DISPLAY_FONT_HEIGHT);
      }
    }
  }
       
}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_POWER
// ####################################################################################################

void touch_page_power(const uint32_t xS,const uint32_t yS) {

  char logBuf[LOG_BUF_LEN];

  if ((xS > PAGE_POWER_BUTTON_ACK_X) && (xS < (PAGE_POWER_BUTTON_ACK_X + DISPLAY_BUTTON_WIDTH)) &&
      (yS > PAGE_POWER_BUTTON_ACK_Y) && (yS < (PAGE_POWER_BUTTON_ACK_Y + DISPLAY_BUTTON_HEIGHT))) {
    message_log(INFO, "...Power ack button touched");
    snprintf(logBuf, sizeof(logBuf), "%s display power ack button pressed", deviceLocationName);
    activity_log(logBuf);
    buttonMillis         = millis();
    buttonActiveDisplay  = false;
    buttonPowerAckActive = true;
    button_pressed_power_ack();
    return;
  }

}


// ####################################################################################################
// Power Ack button pressed
// ####################################################################################################

void button_pressed_power_ack(void) {

  msgData_t msgData = {};
  char         logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Display %s Power Ack pressed", deviceLocationName);
  activity_log(logBuf);

  // Deactivate buzzer
  buzzer_off();

  // Send message to deactivate buzzer on other displays
  msgData.msgType               = MSG_TYPE_BUZZER;
  msgData.msgBuzzer.buzzerState = BUZZER_OFF;

  brignet::send(msgData);

}


// ####################################################################################################
// Format Charger Mode
// ####################################################################################################

String power_charger_mode_format(const uint8_t chargerMode) {

  static char buffer[FORMATTED_VALUE_LEN];
  char        logBuf[LOG_BUF_LEN];

  switch (chargerMode) {
    case (0):
      return "Off";
    case (1):
      return "On";
    case (2):
      return "Unavailable";
    default:
      snprintf(buffer, sizeof(buffer), "Unk %u", chargerMode);
      snprintf(logBuf, sizeof(logBuf), "Charger mode unknown - %u", chargerMode);
      message_log(WARN, logBuf);
      activity_log(logBuf);
      return buffer;
  }

}


// ####################################################################################################
// Format Charger State
// ####################################################################################################

String power_charger_state_format(const uint8_t chargerState) {

  static char buffer[FORMATTED_VALUE_LEN];
  char        logBuf[LOG_BUF_LEN];

  switch (chargerState) {
    case (0):
      return "Off";
    case (1):
      return "Low Power";
    case (2):
      return "Fault";
    case (3):
      return "Bulk";
    case (4):
      return "Absorption";
    case (5):
      return "Float";
    case (6):
      return "Storage";
    case (7):
      return "Equalise";
    case (8):
      return "Passthru";
    case (9):
      return "Inverting";
    case (10):
      return "Power Assist";
    case (11):
      return "Power Supply";
    case (246):
      return "Rep Absorp";
    case (247):
      return "Auto Equal";
    case (248):
      return "Battery Safe";
    case (250):
      return "Blocked";
    case (252):
      return "External";
    case (255):
      return "Unavailable";
    default:
      snprintf(buffer, sizeof(buffer), "Unk %u", chargerState);
      snprintf(logBuf, sizeof(logBuf), "Charger state unknown - %u", chargerState);
      message_log(WARN, logBuf);
      activity_log(logBuf);
      return buffer;
  }

}


// ####################################################################################################
// Format Charger Error
// ####################################################################################################

String power_charger_error_format(const uint8_t chargerError) {

  static char buffer[FORMATTED_VALUE_LEN];
  char        logBuf[LOG_BUF_LEN];

  switch (chargerError) {
    case (0):
      return "None";
    case (1):
      return "Batt Temp High";
    case (2):
      return "Batt Volt High";
    case (3):
      return "Batt Temp Miswire +";
    case (4):
      return "Batt Temp Miswire -";
    case (5):
      return "Batt Temp Disconnect";
    case (6):
      return "Batt Volt Sense Miswire +";
    case (7):
      return "Batt Volt Sense Miswire -";
    case (8):
      return "Batt Volt Sense Disconnect";
    case (9):
      return "Batt Wire Loss High";
    case (17):
      return "Charger Temp High";
    case (18):
      return "Charger Over Current";
    case (19):
      return "Charger Pol Rev";
    case (20):
      return "Bulk Time Limit Exc";
    case (22):
      return "Charger Temp Sense Miswire";
    case (23):
      return "Charger Temp Sens Disconnect";
    case (34):
      return "Input Current Too High";
    default:
      snprintf(buffer, sizeof(buffer), "Unk %u", chargerError);
      snprintf(logBuf, sizeof(logBuf), "Charger error unknown - %u", chargerError);
      message_log(WARN, logBuf);
      activity_log(logBuf);
      return buffer;
  }

}