// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <Preferences.h>
#include <NTPClient.h>
#include <RTClib.h>             // https://github.com/adafruit/RTClib
#include "clock.h"
#include "display.h"
#include "pageConfigDisplay.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define NTP_UPDATE_INTERVAL_MS  60 * 60 * 1000 // 60 minutes
#define NTP_SERVER              "pool.ntp.org"
#define TZ_DEFAULT           TZ_EST
#define TZ_EST_ADC_MIN          0
#define TZ_EST_ADC_MAX        350
#define TZ_AST_ADC_MIN        351
#define TZ_AST_ADC_MAX       1120
#define TZ_NST_ADC_MIN       1121
#define TZ_NST_ADC_MAX       1929
#define TZ_GMT_ADC_MIN       1930
#define TZ_GMT_ADC_MAX       3205
#define TZ_NO_SWITCH_MIN     3206
#define TZ_NO_SWITCH_MAX     4095
#define TZ_SW_GPIO             36
#define TZ_SW_LOG_DELAY      5000
#define TZ_SW_DEBOUNCE_DELAY  250
#define DST_SYNC_DEFAULT_MASTER  DST_SYNC_AUTO
#define DST_SYNC_DEFAULT_SLAVE   DST_SYNC_AUTO
#define TZ_SYNC_DEFAULT_SLAVE    TZ_SYNC_MASTER
#define DS3231_IRQ_GPIO  32


// ####################################################################################################
// Constants
// ####################################################################################################


// ####################################################################################################
// Global Variables
// ####################################################################################################

WiFiUDP         ntpUDP;
NTPClient       timeClient(ntpUDP, NTP_SERVER, 0);
bool            ntpConfigured;
RTC_DS3231      rtc;
bool            rtcValid;
bool            rtcAlarmConfigured;
bool            rtcInstalled;
time_t          rtcLastUpdate;
TaskHandle_t rtcUpdateTaskHndl;

TimeChangeRule tzrGMT = {"GMT", Second, Sun, Mar, 1, 0};  // UTC
Timezone       tzGMT(tzrGMT);

TimeChangeRule tzrEDT = {"EDT", Second, Sun, Mar, 2, -240};  // UTC - 4.0 hours
TimeChangeRule tzrEST = {"EST", First,  Sun, Nov, 2, -300};  // UTC - 5.0 hours
Timezone       tzEastern(tzrEDT, tzrEST);
Timezone       tzEasternStd(tzrEST);
Timezone       tzEasternDst(tzrEDT);

TimeChangeRule tzrADT = {"ADT", Second, Sun, Mar, 2, -180};  // UTC - 3.0 hours
TimeChangeRule tzrAST = {"AST", First,  Sun, Nov, 2, -240};  // UTC - 4.0 hours
Timezone       tzAtlantic(tzrADT, tzrAST);
Timezone       tzAtlanticStd(tzrAST);
Timezone       tzAtlanticDst(tzrADT);

TimeChangeRule tzrNDT = {"NDT", Second, Sun, Mar, 2, -150};  // UTC - 2.5 hours
TimeChangeRule tzrNST = {"NST", First,  Sun, Nov, 2, -210};  // UTC - 3.5 hours
Timezone       tzNewfoundland(tzrNDT, tzrNST);
Timezone       tzNewfoundlandStd(tzrNST);
Timezone       tzNewfoundlandDst(tzrNDT);

Timezone*       timezones[]    = {&tzGMT, &tzEastern,    &tzAtlantic,    &tzNewfoundland};
Timezone*       timezonesStd[] = {&tzGMT, &tzEasternStd, &tzAtlanticStd, &tzNewfoundlandStd};
Timezone*       timezonesDst[] = {&tzGMT, &tzEasternDst, &tzAtlanticDst, &tzNewfoundlandDst};
Timezone*       tz;
TimeChangeRule* tcr;

uint32_t          clockSwTzLogMillis;
uint32_t          clockSwTzDebounceMillis;
uint8_t           tzIndex;
tzIdx_t           clockSwTz;
tzIdx_t           clockSwTzLast;
SemaphoreHandle_t ntpSemaphore;
bool              rtcInterrupt;
clockMode_t       clockMode;
clockMode_t       clockModePrev;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void epoch_format        (const time_t t,char* buffer,const int size);
void dst_sync_set_default(void);
void tz_sync_set_default (void);
void rtc_alarm_configure (void);

void ARDUINO_ISR_ATTR ds3231_irq(void);


// ####################################################################################################
// Clock configure
// ####################################################################################################

void clock_configure(void) {

  rtcValid                   = false;
  rtcInterrupt               = false;
  rtcLastUpdate              = 0;
  ntpConfigured              = false;
  clockSwTzLogMillis         = 0;
  clockSwTzDebounceMillis    = 0;
  clockSwTzLast              = TZ_NONE;

}


// ####################################################################################################
// Setup DST sync
// ####################################################################################################

void dst_sync_configure(void) {

  char        logBuf[LOG_BUF_LEN];
  dstSync_t   dstSync;

  message_log(INFO, "Configuring DST sync...");

  // Open NVS
  if (!prefDisplay.begin(NVS_APP_NAME, false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
  }

  // Check if DST previously set
  if (!prefDisplay.isKey(NVS_CLOCK_DST_SYNC)) {
    message_log(INFO, "...DST sync not currently set in NVS, defaulting DST sync");
    dst_sync_set_default();
  }
  else {

    // Get DST sync from non-volatile storage
    dstSync = (dstSync_t)prefDisplay.getUChar(NVS_CLOCK_DST_SYNC, DST_SYNC_NONE);

    if (dstSync == DST_SYNC_NONE) {
      message_log(INFO, "...DST sync missing from NVS, defaulting DST sync");
      dst_sync_set_default();
    }
    else {

      snprintf(logBuf, sizeof(logBuf), "...DST sync retrieved from NVS as %s", DST_SYNC_NAMES[dstSync]);
      message_log(INFO, logBuf);

      if (clockModePrev != clockMode) {

        // Clock mode changed, so change to default sync source
        snprintf(logBuf, sizeof(logBuf), "...Clock mode changed from %s to %s, defaulting DST sync",
                 clockModeName[clockModePrev], clockModeName[clockMode]);
        message_log(INFO, logBuf);
        dst_sync_set_default();
      }
      else {
        if ((clockMode == CLOCK_MASTER) && (dstSync == DST_SYNC_MASTER)) {
          message_log(INFO, "...Invalid combination of DST sync master and clock master, defaulting DST sync");
          dst_sync_set_default();
        }
        else {
          deviceDttm.dstSync = dstSync;
        }
      }
    }
  }

  // Close NVS
  prefDisplay.end();

}


// ####################################################################################################
// Set default DST sync source
// ####################################################################################################

void dst_sync_set_default(void) {

  char logBuf[LOG_BUF_LEN];
  
  if (clockMode == CLOCK_MASTER) {
    deviceDttm.dstSync = DST_SYNC_DEFAULT_MASTER;
  }
  else {
    deviceDttm.dstSync = DST_SYNC_DEFAULT_SLAVE;
  }

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
    return;
  }

  if (!prefDisplay.putUChar(NVS_CLOCK_DST_SYNC, deviceDttm.dstSync)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST_SYNC,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

  snprintf(logBuf, sizeof(logBuf), "...DST sync set to default %s", DST_SYNC_NAMES[deviceDttm.dstSync]);
  message_log(INFO, logBuf);

  prefDisplay.end();

}


// ####################################################################################################
// Timzone configure
// ####################################################################################################

void timezone_configure(void) {

  char     logBuf[LOG_BUF_LEN];
  tzIdx_t  tzIdx;
  tzSync_t tzSync;

  message_log(INFO, "Configuring Timezone...");

  tz                         = timezones[TZ_DEFAULT];
  tzIndex                    = TZ_DEFAULT;
  
  message_log(INFO, "...Retrieving timezone sync from NVS");

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
    return;
  }

  // Check if TZ sync previously set
  if (!prefDisplay.isKey(NVS_CLOCK_TZ_SYNC)) {
    message_log(INFO, "...Timezone sync not currently set in NVS, defaulting timezone sync");
    tz_sync_set_default();
  }
  else {

    // Get DST sync from non-volatile storage
    tzSync = (tzSync_t)prefDisplay.getUChar(NVS_CLOCK_TZ_SYNC, TZ_SYNC_NONE);

    if (tzSync == TZ_SYNC_NONE) {
      message_log(INFO, "...Timezone sync missing from NVS, defaulting timzone sync");
      tz_sync_set_default();
    }
    else {

      snprintf(logBuf, sizeof(logBuf), "...Timezone sync retrieved from NVS as %s", TZ_SYNC_NAMES[tzSync]);
      message_log(INFO, logBuf);

      if (clockModePrev != clockMode) {
        // Clock mode changed, so change to default sync source
        snprintf(logBuf, sizeof(logBuf), "...Clock mode changed from %s to %s, defaulting timezone sync",
                 clockModeName[clockModePrev], clockModeName[clockMode]);
        tz_sync_set_default();
      }
      else {
        deviceDttm.tzSync = tzSync;
      }
    }
  }

  // Check for invalid combinations just in case
  if ((deviceDttm.tzSync == TZ_SYNC_MASTER) && (clockMode == CLOCK_MASTER)) {
    message_log(INFO, "...Invalid combination of timezone sync master and clock master, defaulting timezone sync");
    tz_sync_set_default();
  }
  else if ((deviceDttm.tzSync == TZ_SYNC_SWITCH) && !tzSwitchInstalled) {
    message_log(INFO, "...Invalid combination of timezone sync switch and no switch installed, defaulting timezone sync");
    tz_sync_set_default();
  }

  if (tzSwitchInstalled && (deviceDttm.tzSync == TZ_SYNC_SWITCH)) {
    message_log(INFO, "...Reading timezone switch");
    timezone_switch_read(true); // Static read of switch
  }
  else {

    // Check if timezone previously set
    if (!prefDisplay.isKey(NVS_CLOCK_TZ)) {
      snprintf(logBuf, sizeof(logBuf), "...Timezone not currently set in NVS, defaulting to %s", tzNameShort[TZ_DEFAULT]);
      message_log(INFO, logBuf);
      deviceDttm.tzIdx = TZ_DEFAULT;
      if (!prefDisplay.putUChar(NVS_CLOCK_TZ, deviceDttm.tzIdx)) {
        snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_TZ,NVS_APP_NAME);
        message_log(ERROR, logBuf);    
      }
    }
    else {
      // Get timezone from non-volatile storage
      tzIdx = (tzIdx_t)prefDisplay.getUChar(NVS_CLOCK_TZ, TZ_NONE);
      if (tzIdx == TZ_NONE) {
        message_log(INFO, "...Timezone not found in NVS, defaulting");
        deviceDttm.tzIdx = TZ_DEFAULT;
      }
      else {
        deviceDttm.tzIdx = tzIdx;
        snprintf(logBuf, sizeof(logBuf), "...Timezone retrieved from NVS as %s", tzNameShort[deviceDttm.tzIdx]);
        message_log(INFO, logBuf);
      }
    }
  }

  prefDisplay.end();

}


// ####################################################################################################
// Set default timezone sync
// ####################################################################################################

void tz_sync_set_default(void) {

  char logBuf[LOG_BUF_LEN];

  if (clockMode == CLOCK_MASTER) {
    if (tzSwitchInstalled) {
      deviceDttm.tzSync = TZ_SYNC_SWITCH;
    }
    else {
      deviceDttm.tzSync = TZ_SYNC_LOCAL;
    }
  }
  else {
    deviceDttm.tzSync = TZ_SYNC_DEFAULT_SLAVE;
  }

  snprintf(logBuf, sizeof(logBuf), "...Timezone sync defaulted to %s", TZ_SYNC_NAMES[deviceDttm.tzSync]);
  message_log(INFO, logBuf);

  // Write timezone sync to NVS
  snprintf(logBuf, sizeof(logBuf), "...Writing timezone sync of %s to NVS", TZ_SYNC_NAMES[deviceDttm.tzSync]);
  message_log(INFO, logBuf);
  if (!prefDisplay.putUChar(NVS_CLOCK_TZ_SYNC, (uint8_t)deviceDttm.tzSync)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_TZ_SYNC,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

}


// ####################################################################################################
// Setup DS3231 RTC
// ####################################################################################################

void rtc_configure(void) {

  DateTime dateTimeGmt;
  time_t   timeGmt;            // Epoch; # of seconds since 1970
  char     dttmBuf[DTTM_STR_SIZE];
  char     logBuf[LOG_BUF_LEN];

  message_log(INFO, "Configuring DS3231 RTC...");

  rtcValid            = false;
  rtcAlarmConfigured  = false;

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    if (!rtc.begin(&Wire)) {
      xSemaphoreGive(i2cMutex);
      message_log(ERROR, "...Could not find DS3231 RTC");
      rtcInstalled = false;
      return;
    }
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...DS3231 configure 3 failed to get mutex");
  }

  rtcInstalled = true;

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

    // Does the DS3231 RTC have a valid date/time?
    if (!rtc.lostPower()) {

      // Read date/time from RTC
      dateTimeGmt = rtc.now();
      xSemaphoreGive(i2cMutex);

      // Convert date/time format
      timeGmt = dateTimeGmt.unixtime();

      // Set ESP32 RTC
      rtcEsp.setTime(timeGmt);

      message_log(INFO, "...DS3231 RTC reporting a good date/time");

      // Log RTC date/time
      epoch_format(timeGmt, dttmBuf, sizeof(dttmBuf));
      snprintf(logBuf, sizeof(logBuf), "...DS3231 RTC date/time is %s GMT", dttmBuf);
      message_log(INFO, logBuf);

      deviceDttm.dttmGmt   = timeGmt;
      deviceDttm.dttmValid = true;
      rtcValid             = true;

      lastBootDttmValid = true;
      lastBootDttmGmt   = timeGmt;
    }
    else {
      xSemaphoreGive(i2cMutex);
      message_log(WARN, "...DS3231 RTC reporting power lost");
    }
  }
  else {
    message_log(INFO, "...DS3231 configure 1 failed to get mutex");
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

    // We don't need the 32K Pin, so disable it
    rtc.disable32K();

    // Stop oscillating signals at SQW Pin otherwise setAlarm will fail
    rtc.writeSqwPinMode(DS3231_OFF);

    rtc.clearAlarm(1);
    rtc.clearAlarm(2);

    // Turn off alarm 2 as it is not used
    rtc.disableAlarm(2);
    xSemaphoreGive(i2cMutex);

    rtc_alarm_configure();

  }
  else {
    message_log(INFO, "...DS3231 configure 2 failed to get mutex");
  }

  message_log(INFO, "...DS3231 RTC configuration complete");

}


// ####################################################################################################
// Setup NTP
// ####################################################################################################

void ntp_configure(void) {

  message_log(INFO, "Configuring NTP...");

  if (ntpConfigured) {
    message_log(INFO, "...NTP already configured");
    return;
  }

  timeClient.begin();
  ntpConfigured = true;

  message_log(INFO, "...NTP configuration complete");

}



// ####################################################################################################
// Task: Update date/time via NTP
// Runs once an hour
// ####################################################################################################

void rtc_update_task(void * parameter) {

  time_t timeGmt;
  char   dttmBuf[DTTM_STR_SIZE];
  char   logBuf[LOG_BUF_LEN];

  ntpSemaphore = xSemaphoreCreateBinary();

  for (;;) {

    xSemaphoreTake(ntpSemaphore, pdMS_TO_TICKS(NTP_UPDATE_INTERVAL_MS));

    if (WiFi.status() != WL_CONNECTED) {
      message_log(INFO, "Attempting to update RTC; WiFi not connected, not attempting NTP");
    }
    else if (!internetConnected) {
       message_log(INFO, "Attempting to update RTC; internet not connected, not attempting NTP");
    }
    else {
      message_log(INFO, "Attempting to update RTC; retrieving current date/time via NTP");

      if (timeClient.forceUpdate()) {

        timeGmt = timeClient.getEpochTime();

        epoch_format(timeGmt, dttmBuf, sizeof(dttmBuf));
        snprintf(logBuf, sizeof(logBuf), "...Time from NTP is %s GMT", dttmBuf);
        message_log(INFO, logBuf);

        deviceDttm.dttmGmt     = timeGmt;
        deviceDttm.dttmLastUpd = timeGmt;
        deviceDttm.dttmValid   = true;

        ds3231_update(timeGmt);

        if (!lastBootDttmValid) {
          lastBootDttmGmt   = deviceDttm.dttmGmt - (millis() / 1000);
          lastBootDttmValid = true;
        }

      }
      else {
        message_log(ERROR, "...NTP update failed");
      }

    }

    // Broadcast to slave clocks and the fire controller, with or without NTP
    udp_data_dttm_send();

  }

}


// ####################################################################################################
// Update DS3231
// ####################################################################################################

void ds3231_update(const time_t t) {

  tm *timeinfo;

  timeinfo = gmtime(&t);

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

    rtc.adjust(DateTime(timeinfo->tm_year + 1900,
                        timeinfo->tm_mon  + 1,
                        timeinfo->tm_mday,
                        timeinfo->tm_hour,
                        timeinfo->tm_min,
                        timeinfo->tm_sec));

    xSemaphoreGive(i2cMutex);

  }

  rtcLastUpdate = t;
  rtcValid      = true;

}


// ####################################################################################################
// Configure DS3231 RTC Alarm
// ####################################################################################################

void rtc_alarm_configure(void) {

  message_log(INFO, "Configuring DS3231 RTC alarm");

  pinMode(DS3231_IRQ_GPIO, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(DS3231_IRQ_GPIO), ds3231_irq, FALLING);

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    rtc.setAlarm1(DateTime(2020, 6, 25, 15, 34, 0), DS3231_A1_Second);
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(WARN, "...rtc alarm mutex timeout");
  }

  rtcAlarmConfigured = true;

  message_log(INFO, "...DS3231 RTC alarm configured to interrupt every minute");

}


// ####################################################################################################
// ISR: DS3231 interrupt each minute
// ####################################################################################################

void ARDUINO_ISR_ATTR ds3231_irq(void) {

  // Update ESP32 date/time from DS3231 RTC
  rtcInterrupt = true;

}


// ####################################################################################################
// getLatestTimeFromDS3231
// Triggered by interrupt every minute from DS3231 RTC
// ####################################################################################################

void ds3231_dttm_get(void) {

  DateTime  dateTimeGmt;
  time_t    timeGmt;
  Timezone* timeZonePtr;

  if (!rtcValid) {
    message_log(WARN, "RTC not valid, not updating local DTTM from DS3231");
    return;
  }

  // Get date/time from DS3231 RTC; this is in GMT
  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    dateTimeGmt = rtc.now();
    rtc.clearAlarm(1);
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(WARN, "...ds3231_dttm_get mutex timeout");
    return;
  }

  timeGmt = dateTimeGmt.unixtime();

  // Set ESP32 RTC
  rtcEsp.setTime(timeGmt);

  deviceDttm.dttmValid = true;
  deviceDttm.dttmGmt   = timeGmt;

  if (deviceDttm.dstSync == DST_SYNC_ON) {
    timeZonePtr = timezonesDst[deviceDttm.tzIdx];
  }
  else if (deviceDttm.dstSync == DST_SYNC_OFF) {
    timeZonePtr = timezonesStd[deviceDttm.tzIdx];
  }
  else {
    timeZonePtr = timezones[deviceDttm.tzIdx];
  }

  // Check if daylight savings time is in effect
  if ((*timeZonePtr).utcIsDST(timeGmt)) {
    deviceDttm.dst = true;
  }
  else {
    deviceDttm.dst = false;
  }

  // Update slave clocks
  if (clockMode == CLOCK_MASTER) {
    udp_data_dttm_send();
  }

}


// ####################################################################################################
// Broadcast DTTM
// ####################################################################################################

void udp_data_dttm_send(void) {

  DateTime     dateTimeGmt;
  time_t       timeGmt;
  msgData_t msgData = {};

  // Sent on the access point, so no shore network is needed; only the time must be good
  if (deviceDttm.dttmValid) {

    dateTimeGmt = rtcEsp.getEpoch();
    timeGmt     = dateTimeGmt.unixtime();

    msgData.msgType                = MSG_TYPE_DTTM;
    msgData.msgDttm.dttmValid      = true;
    msgData.msgDttm.dttmGmt        = timeGmt;
    msgData.msgDttm.tzIdx          = deviceDttm.tzIdx;
    msgData.msgDttm.dst            = deviceDttm.dst;
    msgData.msgDttm.dttmSource     = DTTM_SOURCE_CLOCK_MASTER;

    brignet::send(msgData);

  }

}


// ####################################################################################################
// Create task to update RTC
// ####################################################################################################

void rtc_update_task_create(void) {

  char     logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  // Task to periodically update date/time via NTP
  message_log(INFO, "Creating task UpdateRTC");
  xRc = xTaskCreatePinnedToCore(
          rtc_update_task,
          "UpdateRTC",
          3500,
          NULL,
          1,
          &rtcUpdateTaskHndl,
          1);

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "Failed to create task UpdateRTC: %d", xRc);
    message_log(INFO, logBuf);
    return;
  }

  rtcUpdateTaskCreated = true;

  message_log(INFO, "...Successfully created RTC update task");

}


// ####################################################################################################
// Check timezone switch
// ####################################################################################################

void timezone_switch_read(const bool staticRead) {

  tzIdx_t  clockSwTzNew = TZ_EST;  // Default to prevent compiler warning
  char     logBuf[LOG_BUF_LEN];

  // Safety catch of no switch connected
  if (!tzSwitchInstalled) {
    return;
  }

  clockSwTzAdc = analogRead(TZ_SW_GPIO);

  // TZ_GMT_ADC_MIN is zero, so don't check to prevent a compiler warning
  if (clockSwTzAdc <= TZ_GMT_ADC_MAX) {
    clockSwTzNew = TZ_GMT;
  }
  else if ((clockSwTzAdc >= TZ_EST_ADC_MIN) && (clockSwTzAdc <= TZ_EST_ADC_MAX)) {
    clockSwTzNew = TZ_EST;
  }
  else if ((clockSwTzAdc >= TZ_AST_ADC_MIN) && (clockSwTzAdc <= TZ_AST_ADC_MAX)) {
    clockSwTzNew = TZ_AST;
  }
  else if ((clockSwTzAdc >= TZ_NST_ADC_MIN) && (clockSwTzAdc <= TZ_NST_ADC_MAX)) {
    clockSwTzNew = TZ_NST;
  }

  if (staticRead) {
    clockSwTzLast    = clockSwTzNew;
    deviceDttm.tzIdx = clockSwTzNew;
    clockSwTz        = clockSwTzNew;
    snprintf(logBuf, sizeof(logBuf), "...Timezone switch static read as %s", tzNameShort[clockSwTzNew]);
    if (!prefDisplay.putUChar(NVS_CLOCK_TZ, clockSwTzNew)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_TZ,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
    return;
  }

  // Is the switch showing a different position than during the last loop?
  if (clockSwTzNew != clockSwTzLast) {
    clockSwTzDebounceMillis = millis();
  }

  // Has switch been in current position long enough?
  // Specifically need to ignore transient break-before-make switch indication
  if (millis() > (clockSwTzDebounceMillis + TZ_SW_DEBOUNCE_DELAY)) {
    // Has the time zone switch changed position
    if (clockSwTzNew != clockSwTz) {
      save_tz(deviceDttm.tzSync, clockSwTzNew);
    }
  }

  clockSwTzLast = clockSwTzNew;

}


// ####################################################################################################
// Get time zone switch on boot
// ####################################################################################################

void timezone_switch_discover(void) {

  message_log(INFO, "Timezone switch discover...");

  tzSwitchInstalled = false;

  analogReadResolution(12);
  clockSwTzAdc = analogRead(TZ_SW_GPIO);

  if (clockSwTzAdc >= TZ_NO_SWITCH_MIN) {
    message_log(INFO, "...No timezone switch detected");
  }
  else {
    message_log(INFO, "...Timezone switch detected");
    tzSwitchInstalled = true;
  }

}


// ####################################################################################################
// Format and print a time_t value
// ####################################################################################################

void epoch_format(const time_t t,char* buffer,const int size) {

  tm *timeinfo;

  timeinfo = gmtime(&t);
  strftime(buffer, size, "%c", timeinfo);

}