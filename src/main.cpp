//
// Networked clock
//
// Master
// - If RTC invalid:
//   - Listen to NMEA for GPS time sentances
//   - Listen to GPS?
// - Once RTC valid...
// - Provides soft access point to which slave clocks can connect
// - Periodically broadcast current date/time and timezone over UDP
// - Periodically synchronise RTC from NMEA
// - User selection of timezone
//
// - If RTC invalid:
//   - Attempt known WiFi network connection and NTP
// - Connect to master clock WiFi soft access point
// - Update RTC and timezone from msster UDP broadcast
// - Display date/time on LCD display
//
// Date/time stored on DS3231 in GMT/UTC, and converted to desired
// timezone for display
//
// Clock Mode
// - Master or Slave
// - Obtained from BCD coded rotary switch
// - Bits pulled high by resistors, and pulled low by switch. So low is logic high.
// - 0   = Master
// - 1-7 = Slave
// - Slave number drives unique hostname as follows:
//   - Slave 1 - PO's Mess
//   - Slave 2 - Midship Mess
//   - Slave 3 - Ward Room
//   - Slave 4 - Captain's Cabin
//
// Display
// - Automatic connected display determination at boot
// - Adafruit LCD TFT 3.5", #2050, HXD8357D
//
// Real Time Clock
// - Adafruit DS3231
// - Battery backup CR1231
//
// Timezone
// - Stored in non-volatile storage
// - Defaults to Eastern
// - Supports Eastern, Maritime, and Newfoundland
// - Can only be set on Master
// - Propagated over WiFi to Slaves (UDP packet broadcast)
//
// Daylight Savings
// - Adjustment calculated automatically based on date
//
// Power Supply
// - Adafruit MPM3610 5V switching regulator
// - 12V input
//
// Partition Tool
// https://esp32.jgarrettcorbin.com/

// Instead of
// if (millis() > (buttonMillis + DISPLAY_BUTTON_FEEDBACK_DELAY_MS))
// use
// if ((millis() - buttonMillis) >= DISPLAY_BUTTON_FEEDBACK_DELAY_MS)

// ####################################################################################################
// Library Includes
// ####################################################################################################


#include <Arduino.h>
#include "driver/gpio.h"
#include <esp_netif.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <SPI.h>
#include <WiFiMulti.h>
#include <WiFiUdp.h>
#include <AsyncUDP.h>
#include <Timezone.h>
#include <Adafruit_seesaw.h>
#include <Adafruit_ADS1X15.h>
#include <Adafruit_MCP23X08.h>
#include <Adafruit_TSC2007.h>
#include <Adafruit_PCF8574.h>
#include <ESP32Time.h>           // https://github.com/fbiego/ESP32Time
#include <CRC32.h>               // https://github.com/RobTillaart/CRC
#include <printHelpers.h>        // https://github.com/RobTillaart/printHelpers
#include <TFT_eSPI.h>
#include <RTClib.h>             // https://github.com/adafruit/RTClib
#include "Free_Fonts.h"
#include "display.h"
#include "otaPush.h"
#include "engine.h"
#include "fire.h"
#include "modbusClient.h"
#include "modbusServer.h"
#include "power.h"
#include "activityLog.h"
#include "google.h"
#include "touch.h"
#include "pageDisplay.h"
#include "pageConfigDisplay.h"
#include "pageClock.h"
#include "clock.h"
#include "wifiDisplay.h"
#include "cellular.h"
#include "memory.h"
#include "logStore.h"
#include <esp32Info.h>           // Libraries/Esp32Info
#include "touch.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define DTTM_STR_SIZE      80
#define CLOCK_BATTERY_MONITOR_PERIOD_MS (60 * 60 * 24 * 1000)

#define DEVICE_MODE_DEFAULT      CLOCK_MASTER
#define DEVICE_LOCATION_DEFAULT  0

// Task Priorities
#define NETWORK_TASK_PRIORITY       1
#define POWER_TASK_PRIORITY         1
#define CLOCK_BATTERY_TASK_PRIORITY 1

// Task Intervals
#define LOOP_TASK_INTERVAL_MS    2
#define HOUSE_TASK_INTERVAL_MS   10000  // 10s

// Logging
#define LOG_DTTM_SIZE     20    // 2021-01-16 15:32:46 + null
#define LOG_QUEUE_SIZE    100
#define LOG_SEND_WAIT_MS  1000  // 1s

// Rotary Encoder Dimming
#define ROTENC_IRQ_GPIO    39
#define ROTENC_SS_SWITCH   24  // Pin on Seesaw chip
#define ROTENC_SS_NEOPIX   6   // Pin on Seesaw chip

//#define LCD_BACKLITE_FREQUENCY  20000
#define LCD_BACKLITE_FREQUENCY  5000
#define LCD_BACKLITE_RESOLUTION  8
#define BACKLITE_MINIMUM_DEFAULT  0
#define LCD_RESET_GPIO          13
#define LCD_RESET_DELAY_MS      50
#define LCD_RESET_DELAY_POST_MS 500

// BCD Rotary Switches (MCP23008/PCF8574A)
#define BCD_SWITCH_LOCATION_BIT_0_IO  0
#define BCD_SWITCH_LOCATION_BIT_1_IO  1
#define BCD_SWITCH_LOCATION_BIT_2_IO  2
#define BCD_SWITCH_LOCATION_BIT_3_IO  3

// BCD Rotary Switches (MCP23008/PCF8574)
#define BCD_SWITCH_MODE_BIT_0_IO       4
#define BCD_SWITCH_MODE_BIT_1_IO       5
#define BCD_SWITCH_MODE_BIT_2_IO       6
#define BCD_SWITCH_MODE_BIT_3_IO       7

#define DEVICE_MODE_BCD_CLOCK_MASTER          0
#define DEVICE_MODE_BCD_CLOCK_SLAVE           1
#define DEVICE_MODE_BCD_CLOCK_MASTER_FIRE     2
#define DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE      3
#define DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE_RO   4
#define DEVICE_MODE_BCD_ENGINE                5
#define DEVICE_MODE_BCD_CAPTAIN               6

// I2C Bus
#define I2C_ADDR_MIN         1
#define I2C_ADDR_MAX       127
#define I2C_PIN_SDA         21
#define I2C_PIN_SCL         22
#define ADS1115_ADDR_I2C  0x49
#define INA219_ADDR_I2C   0x40
#define MCP23008_ADDR_I2C 0x20
#define PCF8574A_ADDR_I2C 0x38
#define DS3231_ADDR_I2C   0x68
#define ROTENC_ADDR_I2C   0x36
#define I2C_BUS_SPEED        400000

#define VOLTAGE_5V_ADS_CHANNEL             2
#define VOLTAGE_5VSMPS_ADS_CHANNEL         3
#define VOLTAGE_3V_ADS_CHANNEL             1
#define VOLTAGE_3VBATTERY_ADS_CHANNEL      0

// General Purpose I/O
#define BATMON_ENABLE_GPIO  25
#define BUZZER_GPIO         15

#define BUZZER_MODE_DEFAULT     BUZZER_MODE_SOLID
#define BUZZER_TRIGGER_DEFAULT  (BUZZER_TRIGGER_FIRE | BUZZER_TRIGGER_POWER)
#define RELAY_MODE_DEFAULT      RELAY_MODE_SOLID
#define RELAY_TRIGGER_DEFAULT   (RELAY_TRIGGER_FIRE | RELAY_TRIGGER_POWER)

#define HOSTINFO_MAX       10
#define RELAY_PULSE_INTERVAL_MS  500


// ####################################################################################################
// Constants
// ####################################################################################################


// Log Severity
const char* sevName[] = {
  "Info",
  "Warn",
  "Error"
};

const char *MESSAGE_TYPES[] = {
  "MSG_TYPE_FIRE_STATION_STATUS", "MSG_TYPE_FIRE_COMMAND_ACK",     "MSG_TYPE_FIRE_STATUS_REQUEST",
  "MSG_TYPE_FIRE_STATUS_ACK",     "MSG_TYPE_FIRE_COMMAND_STATION", "MSG_TYPE_DTTM",
  "MSG_TYPE_POWER",               "MSG_TYPE_HOSTINFO",             "MSG_TYPE_ACTIVITY",
  "MSG_TYPE_BUZZER",              "MSG_TYPE_RESET"
};

const char *tzNameShort[]    = {"GMT", "EST", "AST", "NST"};
const char *tzNameShortDST[] = {"GMT", "EDT", "ADT", "NDT"};
const char *clockModeName[]  = {"Master","Slave"};
const char *deviceModeName[] = {"Clock", "Clock+Fire"};
const char *DST_SYNC_NAMES[] = {"Auto", "Master", "On", "Off", "None"};
const char *TZ_SYNC_NAMES[]  = {"Local", "Master", "Switch", "None"};

// Device Location Name
const char* locationName[] = {
  "Deck House",      // 0
  "PO's Mess",       // 1
  "Midship Mess",    // 2
  "Captain's Cabin", // 3
  "Wardroom",        // 4
  "Engine Room",     // 5
  "Six",             // 6
  "Seven",           // 7
  "Eight",           // 8
  "Nine"             // 9
};

const char *boolText[]              = {"No", "Yes"};


// ####################################################################################################
// Type Definitions
// ####################################################################################################


// ####################################################################################################
// Global Variables
// ####################################################################################################


TimerHandle_t   displayPageTimeoutTimer;
deviceDttm_t    deviceDttm;
bool            rotEncInstalled;
Adafruit_seesaw rotencSS;
int32_t         rotencPosition;

// Task handles
TaskHandle_t loggerTaskHndl;
TaskHandle_t houseTaskHndl;
TaskHandle_t clockBatteryMonitorTaskHndl;

// Task Created
bool rtcUpdateTaskCreated;
bool loggerTaskCreated;
bool houseTaskCreated;
bool clockBatteryTaskCreated;

// Semaphores
SemaphoreHandle_t i2cMutex;
SemaphoreHandle_t buzzerMutex;

char        deviceLocationName[DEVICE_NAME_MAX_LEN];
uint8_t     displayFunction;
uint8_t     deviceLocation;
bool        displayInstalled;
int16_t     displayBacklite;

TFT_eSPI tft = TFT_eSPI();

// Queues
QueueHandle_t loggerQueue;

// LCD Page
displayPage_t     displayPage;
displayPage_t     displayPagePrev;
displayPageTab_t  displayPageTab;
displayPageTab_t  displayPageTabPrev;
bool              mcpInstalled;
bool              pcfInstalled;
Adafruit_MCP23X08 mcp;
Adafruit_PCF8574  pcf;
bool              adsInstalled;
macAddr_t         deviceMacAddr;
bool              psramInstalled;
Adafruit_ADS1115  ads1115;
deviceMode_t      deviceMode;
deviceModeFire_t  deviceModeFire;
ESP32Time         rtcEsp(0);
uint32_t          buttonMillis;
bool              buttonActiveDisplay;
bool              buttonMenuActive;
bool              buzzerOn;
bool              relayActive;
uint32_t          relayMillis;
uint16_t          clockSwTzAdc;
float             voltage3v;
float             voltage3vBattery;
bool              rotaryEncoderIrq;
hostInfo_t        hostInfo[HOSTINFO_MAX];
int8_t            hostInfoPtr;
bool              internetConnected;
uint32_t          internetConnectTestMillis;
uint32_t          bootEpoch;
uint32_t          loopMinHeap;
bool              clockBatteryLow;
uint32_t          networkUpdateMillis;
bool              tzSwitchInstalled;
uint32_t          clockBatteryMillis;
environment_t     environment;
buzzerMode_t      buzzerMode;
buzzerTrigger_t   buzzerTrigger;
relayMode_t       relayMode;
relayTrigger_t    relayTrigger;
uint8_t           displayBackliteMinimum;
uint16_t          displayTimeout;
bool              lastBootDttmValid;
uint32_t          lastBootDttmGmt;
Preferences       prefDisplay;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

// String
String      mac_address_format(byte ar[]);

// Tasks
void rtc_update_task   (void * parameter);
void logger_task       (void * parameter);
void house_task        (void * parameter);

// Interrupt Handlers
void ARDUINO_ISR_ATTR rotary_encoder_irq(void);

void ads_configure(void);

void device_location_discover(void);
void device_mode_discover(void);
void display_configure(void);
void display_nvs_discover(void);
void display_page_timeout(TimerHandle_t xTimer);
void fire_fault_on(void);
void gpio_configure(void);
void house_task_create(void);
void i2c_configure(void);
void i2c_discover(void);
void logger_configure(void);
void mcp_configure(void);
void network_test(void);
void ntp_configure(void);
void nvs_configure(void);
void pcf_configure(void);
void relay_operation(void);
void rotary_encoder_configure(void);
void rotary_encoder_process(void);
void serial_configure(void);
void spi_configure(void);
void spi_discover(void);
void udp_data_buzzer_packet_process(const msgBuzzer_t msgBuzzer);
void udp_data_dttm_packet_process(const msgDttm_t msgDttm);
void udp_data_hostinfo_packet_process(const msgHostInfo_t msgHostInfo);
void udp_data_hostinfo_send(void);
bool net_message(const msgData_t &msg, IPAddress from);
void net_result(msgType_t type, brignet::SendResult result);
void log_hardware_configuration(void);


// ####################################################################################################
// Setup
// ####################################################################################################

void setup() {

  char               logBuf[LOG_BUF_LEN];
  esp_reset_reason_t espResetReason;

  // Initial states
  displayInstalled           = false;
  deviceDttm.dttmValid       = false;
  rotaryEncoderIrq           = false;
  internetConnectTestMillis  = 0;
  internetConnected          = false;
  hostInfoPtr                = -1;
  lastBootDttmValid          = false;
  rtcUpdateTaskCreated       = false;
  loggerTaskCreated          = false;
  houseTaskCreated           = false;
  networkUpdateMillis        = 0;
  clockBatteryLow            = false;
  clockBatteryMillis         = 0;
  environment                = ENVIRONMENT_PRODUCTION;
  tscInstalled               = false;

  memory_configure();   // PSRAM: must come before queues and TLS
  
  log_store_configure();   // Before the first message_log()
  serial_configure();
  logger_configure();

  message_log(INFO, "Setup starting...");
  clock_configure();

  espResetReason = esp_reset_reason();
  snprintf(logBuf, sizeof(logBuf), "ESP Reset Reason: %s", get_esp_reset_reason(espResetReason));
  message_log(INFO, logBuf);

  delay(200);

  log_hardware_configuration();
  i2c_configure();
  i2c_discover();
  spi_discover();
  mcp_configure();
  pcf_configure();
  ads_configure();
  gpio_configure();
  tsc_configure();
  device_mode_discover();
  device_location_discover();
  display_nvs_discover();
  engine_configure();
  power_configure();
  page_clock_configure();
  fire_configure();
  display_page_configure();
  
  if (clockMode == CLOCK_MASTER) {
    activity_log_configure();
  }

  //snprintf(logBuf, sizeof(logBuf), "Display %s ESP Reset Reason: %s", deviceLocationName, get_esp_reset_reason(espResetReason));
  activity_log(logBuf);

  // Did we find an LCD display on the SPI bus?
  if (displayInstalled) {

    display_configure();

    // Calibrate touch screen if never done before
    if (!touchTsc2013.isCalibrated()) {
      message_log(INFO, "Touch screen never calibrated, calibrating now...");
      while (!touchTsc2013.isCalibrated())   {
        tsc_calibrate();
        if (!touchTsc2013.isCalibrated())   {
          message_log(INFO, "...Touch screen successfully calibrated");
        }
        else {
          message_log(ERROR, "...Touch screen calibration failed, trying again...");
        }
      }
    }

    display_page_task_create();

  }

  timezone_switch_discover();
  dst_sync_configure();
  timezone_configure();

  if (rotEncInstalled) {
    rotary_encoder_configure();
  }

  // Setup DS3231 RTC
  rtc_configure();

  // Setup Wifi
  cellular_configure();   // Peplink: stored connection history
  wifi_configure();
  ntp_configure();

  if (clockMode == CLOCK_MASTER) {
    // Task to update RTC; periodically make NTP request
    rtc_update_task_create();
  }

  // Are we displaying fire controller?  (before the network starts: it creates the link timer)
  if (deviceMode == DEVICE_MODE_FIRE) {
    fire_status_configure();
  }

  // Start sending and receiving shared network messages
  if (!brignet::begin(net_message, net_result)) {
    message_log(ERROR, "Failed to start the network task");
  }

  if (clockMode == CLOCK_SLAVE) {
    ota_listener_start();      // Firmware updates from the Clock Master
  }

  // Housekeeping task
  house_task_create();

  ads_read_clock_battery();

  // Configure Modbus TCP server
  if (clockMode == CLOCK_MASTER) {
    modbus_server_configure();
  }
  
  message_log(INFO, "...Setup complete");

}


// ####################################################################################################
// Main loop
// ####################################################################################################

void loop() {

  // Did RTC every minute interrupt fire?
  if (rtcInterrupt) {
    ds3231_dttm_get();
    rtcInterrupt = false;
  }

  if (rotaryEncoderIrq) {
    message_log(INFO, "Rotary encoder turned");
    rotary_encoder_process();
  }

  if (tzSwitchInstalled && (deviceDttm.tzSync == TZ_SYNC_SWITCH)) {
    timezone_switch_read(false);  // Dynamic read with debounce
  }

  // Blink LED if needed
  relay_operation();

  if (millis() > (clockBatteryMillis + CLOCK_BATTERY_MONITOR_PERIOD_MS)) {
    clockBatteryMillis = millis();
    ads_read_clock_battery();
  }
  
  if (clockMode == CLOCK_MASTER) {
    
    modbus_server_respond();
    
    if (internetConnected) {
      google_connect();
    }
  }

  if (tscTaskCreated) {
      touchTsc2013.update();
  }
  
  // loopMinHeap = uxTaskGetStackHighWaterMark(activityLogTaskHndl);

  //vTaskDelay(pdMS_TO_TICKS(LOOP_TASK_INTERVAL_MS));

}


// ####################################################################################################
// Relay operation
// ####################################################################################################

void relay_operation(void) {

  uint32_t currentMillis;

  if (relayMode == RELAY_MODE_OFF) {
    if (relayActive) {
      digitalWrite(RELAY_GPIO, LOW);
      relayActive = false;
    }
    return;
  }
  
  if (((relayTrigger & RELAY_TRIGGER_FIRE)  & (fireFault || fireAlarm || fireSilenceTimerActive)) ||
      ((relayTrigger & RELAY_TRIGGER_POWER) & (powerCtx.batteryLowSoCAlarm || powerCtx.batteryLowVoltageAlarm))) {

    if (relayMode == RELAY_MODE_SOLID) {
      if (!relayActive) {
        digitalWrite(RELAY_GPIO, HIGH);
        relayActive = true;
      }
      return;
    }
    
    // Blinking logic
    currentMillis = millis();
    if ((currentMillis - relayMillis) > RELAY_PULSE_INTERVAL_MS) {
      relayMillis = currentMillis;
      if (relayActive) {
        digitalWrite(RELAY_GPIO, LOW);
        relayActive = false;
      }
      else {
        digitalWrite(RELAY_GPIO, HIGH);
        relayActive = true;
      }
    }
    return;
    
  }

  if (relayActive) {
    digitalWrite(RELAY_GPIO, LOW);
    relayActive = false;
  }

}


// ####################################################################################################
// House task
// ####################################################################################################

void house_task(void * parameter) {

#ifdef MEMORY_REPORT
  uint32_t memoryReportMillis = 0;
#endif

  for (;;) {

#ifdef MEMORY_REPORT
    if ((millis() - memoryReportMillis) >= MEMORY_REPORT_INTERVAL_MS) {
      memoryReportMillis = millis();
      memory_report();
    }
#endif

    network_test();

    if (clockMode == CLOCK_MASTER) {
      power_read();
      peplink_read();
    }
    
    wifi_connect();
    
    wifi_wait(HOUSE_TASK_INTERVAL_MS);   // returns early for a touch screen request

  }

}


// ####################################################################################################
// House task
// ####################################################################################################

void network_test(void) {

  if (clockMode == CLOCK_MASTER) {
    internet_connect_test();
  }
  else {
    udp_data_hostinfo_send();
  }

}


// ####################################################################################################
// Timeout display
// ####################################################################################################

void display_page_timeout(const TimerHandle_t xTimer) {
  
  if (deviceMode == DEVICE_MODE_ENGINE) {
    message_log(INFO,"Display timed out; back to engine");
    displayPage = DISPLAY_PAGE_ENGINE;
  }
  else {
    message_log(INFO,"Display timed out; back to clock");
    displayPage = DISPLAY_PAGE_CLOCK;
  }

}


// ####################################################################################################
// Process any rotary encoder change
// ####################################################################################################

void rotary_encoder_process(void) {

  int32_t rotencNewPosition;
  char    logBuf[LOG_BUF_LEN]; 

  rotaryEncoderIrq = false;

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    rotencNewPosition = rotencSS.getEncoderPosition();
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(WARN, "...rotary_encoder_process i2c mutex timeout");
    return;
  }

  // Did we move around?
  if (rotencPosition != rotencNewPosition) {

    if (rotencNewPosition > rotencPosition) {
      rotary_encoder_increment();
    }
    else {
      rotary_encoder_decrement();
    }

    snprintf(logBuf, sizeof(logBuf), "Rotary encoder new position %ld, LCD PWM new level %d", rotencPosition, displayBacklite);
    message_log(INFO, logBuf);

    rotencPosition = rotencNewPosition;

  }

}


// ####################################################################################################
// Display backlite increase
// ####################################################################################################

void rotary_encoder_increment(void) {

    if (displayBacklite > LCD_BACKLITE_KNEE) {
    if ((displayBacklite + LCD_BACKLITE_INCR_LARGE) > LCD_BACKLITE_MAXIMUM) {
      displayBacklite = LCD_BACKLITE_MAXIMUM;
    }
    else {
      displayBacklite = displayBacklite + LCD_BACKLITE_INCR_LARGE;
    }
  }
  else {
    if ((displayBacklite + LCD_BACKLITE_INCR_SMALL) > LCD_BACKLITE_MAXIMUM) {
      displayBacklite = LCD_BACKLITE_MAXIMUM;
    }
    else {
      displayBacklite = displayBacklite + LCD_BACKLITE_INCR_SMALL;
    }
  }

  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

}


// ####################################################################################################
// Display backlite decrease
// ####################################################################################################

void rotary_encoder_decrement(void) {

    if (displayBacklite > LCD_BACKLITE_KNEE) {
    if ((displayBacklite - LCD_BACKLITE_INCR_LARGE) < displayBackliteMinimumConfig) {
      displayBacklite = displayBackliteMinimumConfig;
    }
    else {
      displayBacklite = displayBacklite - LCD_BACKLITE_INCR_LARGE;
    }
  }
  else {
    if ((displayBacklite - LCD_BACKLITE_INCR_SMALL) < displayBackliteMinimumConfig) {
      displayBacklite = displayBackliteMinimumConfig;
    }
    else {
      displayBacklite = displayBacklite - LCD_BACKLITE_INCR_SMALL;
    }
  }


  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

}


// ####################################################################################################
// Configure GPIO
// ####################################################################################################

void gpio_configure(void) {

  pinMode(BATMON_ENABLE_GPIO, OUTPUT);
  digitalWrite(BATMON_ENABLE_GPIO, LOW);

  pinMode(BUZZER_GPIO, OUTPUT);
  digitalWrite(BUZZER_GPIO, LOW);
  buzzerOn = false;

  buzzerMutex = xSemaphoreCreateMutex();
  if (buzzerMutex == NULL) {
    message_log(WARN, "Failed to create buzzer mutex!");
  }

  pinMode(RELAY_GPIO, OUTPUT);
  digitalWrite(RELAY_GPIO, LOW);
  relayActive = false;
}


// ####################################################################################################
// Read ADS1115 current sensor
// ####################################################################################################

void ads_read_bus_voltages(void) {

  if (adsInstalled) {
    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

      // 3.3V voltage
      voltage3v = ads1115.readADC_SingleEnded(VOLTAGE_3V_ADS_CHANNEL) * 4.096 / 65536 * 2;

      xSemaphoreGive(i2cMutex);

    }
    else {
      message_log(INFO, "ADS read bus voltages failed to get mutex");
    }
  }
}


// ####################################################################################################
// Read ADS1115 current sensor for clock backup battery
// ####################################################################################################

void ads_read_clock_battery(void) {

  if (adsInstalled) {
    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
      digitalWrite(BATMON_ENABLE_GPIO, HIGH);
      voltage3vBattery = ads1115.readADC_SingleEnded(VOLTAGE_3VBATTERY_ADS_CHANNEL) * 4.096 / 65536 * 2;
      digitalWrite(BATMON_ENABLE_GPIO, LOW);
      xSemaphoreGive(i2cMutex);

      if (voltage3vBattery < CLOCK_BATTERY_VOLTAGE_LOW) {
        clockBatteryLow = true;
      }
      else {
        clockBatteryLow = false;
      }
    }
    else {
      message_log(INFO, "ADS read bus voltages failed to get mutex");
    }
  }

}


// ####################################################################################################
// Configure ADS1115 analogue to digital converter
// ####################################################################################################

void ads_configure() {

  message_log(INFO, "Configuring ADS1115...");

  if (!adsInstalled) {
    message_log(INFO, "...ADS1115 not installed");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    ads1115.begin(ADS1115_ADDR_I2C);
    ads1115.setGain(GAIN_ONE);         // 1x gain   +/- 4.096V
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "... ads mutex timeout");
  }

  message_log(INFO, "...ADS1115 configuration complete");

}


// ####################################################################################################
// Setup I2C bus
// ####################################################################################################

void i2c_configure(void) {

  message_log(INFO, "I2C bus configuration...");

  // Pins for I2C bus
  Wire.setPins(I2C_PIN_SDA, I2C_PIN_SCL);
  Wire.begin();
  Wire.setClock(I2C_BUS_SPEED);

  // Control access to I2C bus
  i2cMutex = xSemaphoreCreateMutex();
  if (i2cMutex == NULL) {
    message_log(INFO, "...Failed to create I2C mutex semaphore!");
  }

  message_log(INFO, "...I2C bus configuration complete");

}


// ####################################################################################################
// Configure Rotary Encoder Dimmer
// ####################################################################################################

void rotary_encoder_configure(void) {

  char     logBuf[LOG_BUF_LEN];
  uint32_t version;
  bool     rotencFound;

  message_log(INFO, "Rotary encoder configure...");

  if (!rotEncInstalled) {
    message_log(INFO, "...Rotary encoder not installed");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

    rotencFound = rotencSS.begin(ROTENC_ADDR_I2C);
    xSemaphoreGive(i2cMutex);

    if (!rotencFound) {
      message_log(ERROR, "...Rotary encoder not found");
      rotEncInstalled = false;
      return;
    }

  }
  else {
    message_log(INFO, "...rotary encoder configure mutex timeout");
  }

  message_log(INFO, "...Rotary encoder found");

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    version = ((rotencSS.getVersion() >> 16) & 0xFFFF);
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...rotary encoder version mutex timeout");
    return;
  }

  if (version  != 4991) {
    message_log(ERROR, "...Wrong firmware loaded; need 4991");
    rotEncInstalled = false;
    return;
  }

  // Get starting position
  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    rotencPosition = rotencSS.getEncoderPosition();
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...rotary encoder get position mutex timeout");
  }

  // Seesaw chip configuration
  message_log(INFO, "...Enabling rotary encoder interrupts");
  rotencSS.pinMode(ROTENC_SS_SWITCH, INPUT_PULLUP);
  delay(10);
  rotencSS.setGPIOInterrupts((uint32_t)1 << ROTENC_SS_SWITCH, 1);
  rotencSS.enableEncoderInterrupt();

  snprintf(logBuf, sizeof(logBuf), "...Initial position %ld", rotencPosition);
  message_log(INFO, logBuf);

  pinMode(ROTENC_IRQ_GPIO, INPUT);
  attachInterrupt(digitalPinToInterrupt(ROTENC_IRQ_GPIO), rotary_encoder_irq, FALLING);

}


// ####################################################################################################
// Interrupt routine from rotary encoder
// ####################################################################################################

void ARDUINO_ISR_ATTR rotary_encoder_irq(void) {

  rotaryEncoderIrq = true;

}


// ####################################################################################################
// Create task to manage stuff
// ####################################################################################################

void house_task_create(void) {

  char       logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  message_log(INFO, "Creating task house...");
  
  // Task to periodically attempt a WiFi connection
  xRc = xTaskCreatePinnedToCore(
          house_task,      // Task function
          "House",         // Task name
          8192,         // Stack size in bytes: TLS to the router runs in this task
          NULL,            // Parameters to task
          1,               // Priority
          &houseTaskHndl,
          1); // Task handle ed

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "...Failed to create task house: %d", xRc);
    message_log(INFO, logBuf);
    return;
  }

  houseTaskCreated = true;
  
  message_log(INFO, "...Successfully created house task");

}





// ####################################################################################################
// Setup serial port
// ####################################################################################################

void serial_configure(void) {

  Serial.begin(115200);
  Serial.println("");
  Serial.println("Serial port configured at 115200 baud");

}


// ####################################################################################################
// Setup logging
// ####################################################################################################

void logger_configure(void) {

  char       logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  Serial.println("Creating logging queue");

  loggerQueue = psram_queue_create(LOG_QUEUE_SIZE, sizeof(msgLog_t));

  if (loggerQueue == NULL)  {
    Serial.println("Failed to create logging queue");
    Serial.println("Not creating logging task");
    return;
  }

  Serial.println("Logging queue created successfully");

  Serial.println("Creating logging task");

  xRc = xTaskCreatePinnedToCore(
          logger_task,
          "Logger",
          3500,
          NULL,
          1,
          &loggerTaskHndl,
          1);

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "Failed to create logging task: %d", xRc);
    Serial.println(logBuf);
    return;
  }

  loggerTaskCreated = true;

  Serial.println("Logging task created successfully");

}


// ####################################################################################################
// Configure MCP23008
// ####################################################################################################

void mcp_configure(void) {

  message_log(INFO, "Configuring MCP23008...");

  if (!mcpInstalled) {
    message_log(INFO, "...MCP23008 not installed");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    if (!mcp.begin_I2C()) {
      message_log(INFO, "...Error initialising MCP23008");
      mcpInstalled = false;
      xSemaphoreGive(i2cMutex);
      return;
    }
    xSemaphoreGive(i2cMutex);
    message_log(INFO, "...Initialised MCP23008");

  }
  else {
    message_log(WARN, "...mcp configure mutex timeout");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    mcp.pinMode(0, INPUT_PULLUP);
    mcp.pinMode(1, INPUT_PULLUP);
    mcp.pinMode(2, INPUT_PULLUP);
    mcp.pinMode(3, INPUT_PULLUP);
    mcp.pinMode(4, INPUT_PULLUP);
    mcp.pinMode(5, INPUT_PULLUP);
    mcp.pinMode(6, INPUT_PULLUP);
    mcp.pinMode(7, INPUT_PULLUP);
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...mcp pinmode mutex timeout");
    return;
  }

  message_log(INFO, "...MCP23008 configured");

}


// ####################################################################################################
// Configure PCF8574A
// ####################################################################################################

void pcf_configure(void) {

  message_log(INFO, "Configuring PCF8574A...");

  if (!pcfInstalled) {
    message_log(INFO, "...PCF8574A not installed");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    if (!pcf.begin(PCF8574A_ADDR_I2C,&Wire)) {
      message_log(INFO, "...Error initialising PCF8574A");
      pcfInstalled = false;
      xSemaphoreGive(i2cMutex);
      return;
    }
    xSemaphoreGive(i2cMutex);
    message_log(INFO, "...PCF8574A initialised ");

  }
  else {
    message_log(WARN, "...pcf configure mutex timeout");
    return;
  }

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    pcf.pinMode(0, INPUT_PULLUP);
    pcf.pinMode(1, INPUT_PULLUP);
    pcf.pinMode(2, INPUT_PULLUP);
    pcf.pinMode(3, INPUT_PULLUP);
    pcf.pinMode(4, INPUT_PULLUP);
    pcf.pinMode(5, INPUT_PULLUP);
    pcf.pinMode(6, INPUT_PULLUP);
    pcf.pinMode(7, INPUT_PULLUP);
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...pcf pinmode mutex timeout");
    return;
  }

  message_log(INFO, "...PCF8574A configured");

}

// ####################################################################################################
// Read device location
// ####################################################################################################

void device_location_discover(void) {

  uint8_t bcdValue;
  bool    bcdD0;
  bool    bcdD1;
  bool    bcdD2;
  bool    bcdD3;
  char    logBuf[LOG_BUF_LEN];

  message_log(INFO, "Device location discovery from BCD rotary switch...");

  if (!mcpInstalled && !pcfInstalled) {
    message_log(INFO, "...Neither MCP23008 nor  installed");
    deviceLocation = DEVICE_LOCATION_DEFAULT;
    return;
  }

  bcdValue = 0;

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    if (mcpInstalled) {
      message_log(INFO, "...Reading MCP23008...");
      bcdD0 = mcp.digitalRead(BCD_SWITCH_LOCATION_BIT_0_IO);
      bcdD1 = mcp.digitalRead(BCD_SWITCH_LOCATION_BIT_1_IO);
      bcdD2 = mcp.digitalRead(BCD_SWITCH_LOCATION_BIT_2_IO);
      bcdD3 = mcp.digitalRead(BCD_SWITCH_LOCATION_BIT_3_IO);
    }
    else {
      message_log(INFO, "...Reading PCF8574A...");
      bcdD0 = pcf.digitalRead(BCD_SWITCH_LOCATION_BIT_0_IO);
      bcdD1 = pcf.digitalRead(BCD_SWITCH_LOCATION_BIT_1_IO);
      bcdD2 = pcf.digitalRead(BCD_SWITCH_LOCATION_BIT_2_IO);
      bcdD3 = pcf.digitalRead(BCD_SWITCH_LOCATION_BIT_3_IO);
    }
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(INFO, "...device location discover mutex timeout");
    return;
  }

  if (!bcdD0) {
    bcdValue = bcdValue + 1;
  }
  if (!bcdD1) {
    bcdValue = bcdValue + 2;
  }
  if (!bcdD2) {
    bcdValue = bcdValue + 4;
  }
  if (!bcdD3) {
    bcdValue = bcdValue + 8;
  }

  snprintf(logBuf, sizeof(logBuf), "...Location value is %d", bcdValue);
  message_log(INFO, logBuf);

  deviceLocation = bcdValue;

  if (deviceLocation <= 9) {
    strncpy(deviceLocationName, locationName[deviceLocation], sizeof(deviceLocationName));
    snprintf(logBuf, sizeof(logBuf), "...Device name is %s", deviceLocationName);
    message_log(INFO, logBuf);
  }
  else {
     deviceLocation = 0;
     message_log(INFO, "...Device name not set");
  }

}


// ####################################################################################################
// Read device mode
// ####################################################################################################

void device_mode_discover(void) {

  uint8_t bcdValue;
  bool    bcdD0;
  bool    bcdD1;
  bool    bcdD2;
  bool    bcdD3;
  char    logBuf[LOG_BUF_LEN];

  message_log(INFO, "Device mode discovery from BCD rotary switch...");

  if (!mcpInstalled && !pcfInstalled) {
    message_log(INFO, "...Neither MCP23008 nor PCF8574A installed");
    clockMode = DEVICE_MODE_DEFAULT;
    return;
  }

  bcdValue = 0;

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {
    if (mcpInstalled) {
      bcdD0 = mcp.digitalRead(BCD_SWITCH_MODE_BIT_0_IO);
      bcdD1 = mcp.digitalRead(BCD_SWITCH_MODE_BIT_1_IO);
      bcdD2 = mcp.digitalRead(BCD_SWITCH_MODE_BIT_2_IO);
      bcdD3 = mcp.digitalRead(BCD_SWITCH_MODE_BIT_3_IO);
    }
    else {
      bcdD0 = pcf.digitalRead(BCD_SWITCH_MODE_BIT_0_IO);
      bcdD1 = pcf.digitalRead(BCD_SWITCH_MODE_BIT_1_IO);
      bcdD2 = pcf.digitalRead(BCD_SWITCH_MODE_BIT_2_IO);
      bcdD3 = pcf.digitalRead(BCD_SWITCH_MODE_BIT_3_IO);      
    }
    xSemaphoreGive(i2cMutex);
  }
  else {
    message_log(WARN, "...device mode discover mutex timeout");
    return;
  }

  if (!bcdD0) {
    bcdValue = bcdValue + 1;
  }
  if (!bcdD1) {
    bcdValue = bcdValue + 2;
  }
  if (!bcdD2) {
    bcdValue = bcdValue + 4;
  }
  if (!bcdD3) {
    bcdValue = bcdValue + 8;
  }

  snprintf(logBuf, sizeof(logBuf), "...Mode value is %d", bcdValue);
  message_log(INFO, logBuf);

  // #define DEVICE_MODE_BCD_CLOCK_MASTER          0
  // #define DEVICE_MODE_BCD_CLOCK_SLAVE           1
  // #define DEVICE_MODE_BCD_CLOCK_MASTER_FIRE     2
  // #define DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE      3
  // #define DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE_RO   4
  // #define DEVICE_MODE_BCD_ENGINE                5
  // #define DEVICE_MODE_BCD_CAPTAIN               6

  switch (bcdValue) {
    case DEVICE_MODE_BCD_CLOCK_MASTER:
      clockMode  = CLOCK_MASTER;
      deviceMode = DEVICE_MODE_CLOCK;
      break;

    case DEVICE_MODE_BCD_CLOCK_SLAVE:
      clockMode  = CLOCK_SLAVE;
      deviceMode = DEVICE_MODE_CLOCK;
      break;

    case DEVICE_MODE_BCD_CLOCK_MASTER_FIRE:
      clockMode      = CLOCK_MASTER;
      deviceMode     = DEVICE_MODE_FIRE;
      deviceModeFire = DEVICE_MODE_FIRE_RW;
      break;

    case DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE:
    case DEVICE_MODE_BCD_CAPTAIN:
      clockMode      = CLOCK_SLAVE;
      deviceMode     = DEVICE_MODE_FIRE;
      deviceModeFire = DEVICE_MODE_FIRE_RW;
      break;

    case DEVICE_MODE_BCD_CLOCK_SLAVE_FIRE_RO:
      clockMode      = CLOCK_SLAVE;
      deviceMode     = DEVICE_MODE_FIRE;
      deviceModeFire = DEVICE_MODE_FIRE_RO;
      break;

    case DEVICE_MODE_BCD_ENGINE:
      clockMode      = CLOCK_SLAVE;
      deviceMode     = DEVICE_MODE_ENGINE;
      break;

    default:
      clockMode  = CLOCK_SLAVE;
      deviceMode = DEVICE_MODE_CLOCK;
      break;
  }

  snprintf(logBuf, sizeof(logBuf), "...Clock mode is %s", clockModeName[clockMode]);
  message_log(INFO, logBuf);
  snprintf(logBuf, sizeof(logBuf), "...Device mode is %s", deviceModeName[deviceMode]);
  message_log(INFO, logBuf);

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
  }

  // Get previous clock mode from NVS
  clockModePrev = (clockMode_t)prefDisplay.getUChar(NVS_CLOCK_MODE_PREV, CLOCK_NONE);

  if (clockModePrev == CLOCK_NONE) {
    message_log(INFO, "...Previous clock mode not in NVS");
  }
  else {
    snprintf(logBuf, sizeof(logBuf), "...Previous clock mode was %s", clockModeName[clockModePrev]);
    message_log(INFO, logBuf);
  }

  // Write current clock mode to NVS
  if (!prefDisplay.putUChar(NVS_CLOCK_MODE_PREV, (uint8_t)clockMode)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_CLOCK_MODE_PREV,NVS_APP_NAME);
    message_log(ERROR, logBuf);    
  }

  prefDisplay.end();

}


// ####################################################################################################
// Scan I2C bus
// ####################################################################################################

void i2c_discover(void) {

  byte     error;
  byte     address;
  char     logBuf[LOG_BUF_LEN];
  uint8_t  nDevices;

  nDevices        = 0;
  adsInstalled    = false;
  mcpInstalled    = false;
  pcfInstalled    = false;
  rtcInstalled    = false;
  rotEncInstalled = false;

  // Scan I2C bus for connected devices
  message_log(INFO, "Scanning I2C bus...");

  if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE) {

    Wire.begin(I2C_PIN_SDA, I2C_PIN_SCL);

    for (address = I2C_ADDR_MIN; address < I2C_ADDR_MAX; address++ ) {

      // The I2C scanner uses the  value of
      // the Write.endTransmisstion to see if
      // a device did acknowledge to the address.

      Wire.beginTransmission(address);
      error = Wire.endTransmission();

      if (error == 0) {

        nDevices++;

        if (address == DS3231_ADDR_I2C) {
          rtcInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...DS3231", address);
          message_log(INFO, logBuf);
        }
        else if (address == ROTENC_ADDR_I2C) {
          rotEncInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...Rotary Encoder", address);
          message_log(INFO, logBuf);
        }
        else if (address == MCP23008_ADDR_I2C) {
          mcpInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...MCP23008", address);
          message_log(INFO, logBuf);
        }
        else if (address == ADS1115_ADDR_I2C) {
          adsInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...ADS1115", address);
          message_log(INFO, logBuf);
        }
        else if (address == INA219_ADDR_I2C) {
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...INA219", address);
          message_log(INFO, logBuf);
        }
        else if (address == TSC_ADDR_I2C) {
          tscInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...TSC2007/2013", address);
          message_log(INFO, logBuf);
        }
        else if (address == PCF8574A_ADDR_I2C) {
          pcfInstalled = true;
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...PCF8574A", address);
          message_log(INFO, logBuf);
        }
        else {
          snprintf(logBuf, sizeof(logBuf), "...device found at address 0x%02X...Unknown", address);
          message_log(ERROR, logBuf);
        }
      }
      else if (error == 4) {
        snprintf(logBuf, sizeof(logBuf), "I2C Scan: Unknown error at address 0x%02X", address);
        message_log(ERROR, logBuf);
      }
    }

    Wire.end();
    xSemaphoreGive(i2cMutex);

  }
  else {
    message_log(INFO, "...I2C scan mutex timeout");
  }

  message_log(INFO, "...I2C bus scan complete");
  
  if (nDevices == 0) {
    message_log(INFO,"...I2C bus scan no devices found");
  }

  if (!tscInstalled) {
     message_log(WARN,"...Manadatory TSC2013 touch screen controller not found");
  }
  if (!mcpInstalled) {
     message_log(WARN,"...Possible MCP23008 I/O expander not found");
  }
  if (!pcfInstalled) {
     message_log(WARN,"...Possible PCF8574A I/O expander not found");
  }
  if (!mcpInstalled && !pcfInstalled) {
     message_log(WARN,"...Mandatory one of MCP23008 or PCF8574A I/O expander not found");  
  }
  if (!adsInstalled) {
     message_log(WARN,"...Expected ADS1115 ADC not found");
  }
  if (!rotEncInstalled) {
     message_log(INFO,"...Rotary encoder for display dimming not found");
  }

}


// ####################################################################################################
// Scan SPI bus
// ####################################################################################################

void spi_discover(void) {

  char    logBuf[LOG_BUF_LEN];
  uint8_t x;

  // Query SPI for connected devices
  message_log(INFO, "SPI bus scan starting...");

  // Disable LCD backlite
  pinMode(LCD_BACKLITE_GPIO, OUTPUT_OPEN_DRAIN);
  digitalWrite(LCD_BACKLITE_GPIO, LOW);

  // Reset LCD display just in case
  pinMode(LCD_RESET_GPIO, OUTPUT);
  digitalWrite(LCD_RESET_GPIO, HIGH);
  vTaskDelay(pdMS_TO_TICKS(LCD_RESET_DELAY_POST_MS));  // 100ms
  digitalWrite(LCD_RESET_GPIO, LOW);
  vTaskDelay(pdMS_TO_TICKS(LCD_RESET_DELAY_MS));       // 10ms
  digitalWrite(LCD_RESET_GPIO, HIGH);
  vTaskDelay(pdMS_TO_TICKS(LCD_RESET_DELAY_POST_MS));  // 100ms

  tft.begin();

  // Read self diagnostics to check presence of display
  x = tft.readcommand8(HX8357_RDDSDR);

  if (x != 0) {

    displayInstalled = true;

    snprintf(logBuf, sizeof(logBuf), "...Display Self Diagnostic 0x%02X", x);
    message_log(INFO, logBuf);

    x = tft.readcommand8(HX8357_RDPOWMODE);
    snprintf(logBuf, sizeof(logBuf), "...Display Power Mode 0x%02X", x);
    message_log(INFO, logBuf);

    x = tft.readcommand8(HX8357_RDMADCTL);
    snprintf(logBuf, sizeof(logBuf), "...Display MADCTL Mode 0x%02X", x);
    message_log(INFO, logBuf);

    x = tft.readcommand8(HX8357_RDCOLMOD);
    snprintf(logBuf, sizeof(logBuf), "...Display Pixel Format 0x%02X", x);
    message_log(INFO, logBuf);

    x = tft.readcommand8(HX8357_RDDIM);
    snprintf(logBuf, sizeof(logBuf), "...Display Image Format 0x%02X", x);
    message_log(INFO, logBuf);

    x = tft.readcommand8(HX8357_RDDID );
    snprintf(logBuf, sizeof(logBuf), "...Display Id 0x%02X", x);
    message_log(INFO, logBuf);

  }
  else {
    message_log(INFO, "SPI Scan: LCD display not found; self diagnostic is 0");
  }
  displayInstalled = true;

  message_log(INFO, "...SPI bus scan complete");

}


// ####################################################################################################
// Configure LCD display
// ####################################################################################################

void display_configure(void) {

  char logBuf[LOG_BUF_LEN];

  message_log(INFO, "Configuring display...");

  if (deviceMode == DEVICE_MODE_ENGINE) {
    displayPage = DISPLAY_PAGE_ENGINE;
  }
  else {
    displayPage = DISPLAY_PAGE_CLOCK;
  }
  displayPagePrev = DISPLAY_PAGE_NONE;

  // Display backlite
  displayBacklite = LCD_BACKLITE_MAXIMUM;
  pinMode(LCD_BACKLITE_GPIO, OUTPUT_OPEN_DRAIN);

  // Configure LCD PWM functionalitites
  ledcAttach(LCD_BACKLITE_GPIO, LCD_BACKLITE_FREQUENCY, LCD_BACKLITE_RESOLUTION);
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);
  tft.setSwapBytes(false);

  displayPageTimeoutTimer = xTimerCreate(
                              "DisplayTimeoutTimer",              // Timer name
                              pdMS_TO_TICKS(DISPLAY_TIMEOUT_DEFAULT_S*1000),  // Period
                              pdFALSE,                            // Auto-reload (periodic timer)
                              NULL,                               // Timer ID
                              display_page_timeout                // Callback function
                            );

  if (displayPageTimeoutTimer == NULL) {
    message_log(WARN, "Failed to create display timeout timer");
  }

  tft.setFreeFont(FSS9);
  snprintf(logBuf, sizeof(logBuf), "...Font FSS9 height in pixels %d", tft.fontHeight());
  message_log(INFO, logBuf);

  tft.setFreeFont(FSS12);
  snprintf(logBuf, sizeof(logBuf), "...Font FSS12 height in pixels %d", tft.fontHeight());
  message_log(INFO, logBuf);

  tft.setTextFont(7);
  snprintf(logBuf, sizeof(logBuf), "...Font 7 height in pixels %d", tft.fontHeight());
  message_log(INFO, logBuf);

  message_log(INFO, "...Display configuration complete");

}


// ####################################################################################################
// Get current display settings from NVS
// ####################################################################################################

void display_nvs_discover(void) {
  
  char logBuf[LOG_BUF_LEN];

  message_log(INFO, "Discover display NVS settings...");

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
      message_log(ERROR, logBuf);
      return;  
  }

  // Check if buzzer previously set
  if (!prefDisplay.isKey(NVS_DISPLAY_BUZZER_MODE) || !prefDisplay.isKey(NVS_DISPLAY_BUZZER_TRIGGER)) {
    message_log(INFO, "...Buzzer mode or trigger not set in NVS; defaulting both");
    buzzerMode    = BUZZER_MODE_DEFAULT;
    buzzerTrigger = (buzzerTrigger_t)BUZZER_TRIGGER_DEFAULT;
    if (!prefDisplay.putUChar(NVS_DISPLAY_BUZZER_MODE, buzzerMode)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_BUZZER_MODE,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
    if (!prefDisplay.putUChar(NVS_DISPLAY_BUZZER_TRIGGER, buzzerTrigger)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_BUZZER_TRIGGER,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
  }
  else {
    buzzerMode    =    (buzzerMode_t)prefDisplay.getUChar(NVS_DISPLAY_BUZZER_MODE,    BUZZER_MODE_DEFAULT);  
    buzzerTrigger = (buzzerTrigger_t)prefDisplay.getUChar(NVS_DISPLAY_BUZZER_TRIGGER, BUZZER_TRIGGER_DEFAULT);
    message_log(INFO, "...Buzzer mode & trigger retrieved from NVS");
  }

  // Check if relay previously set
  if (!prefDisplay.isKey(NVS_DISPLAY_RELAY_MODE) || !prefDisplay.isKey(NVS_DISPLAY_RELAY_TRIGGER)) {
    message_log(INFO, "...Relay mode or trigger not set in NVS; defaulting both");
    relayMode    = RELAY_MODE_DEFAULT;
    relayTrigger = (relayTrigger_t)RELAY_TRIGGER_DEFAULT;
    if (!prefDisplay.putUChar(NVS_DISPLAY_RELAY_MODE,    relayMode)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_RELAY_MODE,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
    if (!prefDisplay.putUChar(NVS_DISPLAY_RELAY_TRIGGER, relayTrigger)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_RELAY_TRIGGER,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
  }
  else {
    relayMode    =    (relayMode_t)prefDisplay.getUChar(NVS_DISPLAY_RELAY_MODE,    RELAY_MODE_DEFAULT);  
    relayTrigger = (relayTrigger_t)prefDisplay.getUChar(NVS_DISPLAY_RELAY_TRIGGER, RELAY_TRIGGER_DEFAULT);
    message_log(INFO, "...Relay mode & trigger retrieved from NVS");
  }

  // Check if backlite minimum previously set
  if (!prefDisplay.isKey(NVS_DISPLAY_BACKLITE_MINIMUM)) {
    message_log(INFO, "...Backlite minimum not set in NVS; defaulting");
    displayBackliteMinimum = BACKLITE_MINIMUM_DEFAULT;
    if (!prefDisplay.putUChar(NVS_DISPLAY_BACKLITE_MINIMUM, displayBackliteMinimum)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_BACKLITE_MINIMUM,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
  }
  else {
    displayBackliteMinimum = prefDisplay.getUChar(NVS_DISPLAY_BACKLITE_MINIMUM, BACKLITE_MINIMUM_DEFAULT);  
    message_log(INFO, "...Backlite minimum retrieved from NVS");
  }

  // Check if display timeout previously set
  if (!prefDisplay.isKey(NVS_DISPLAY_TIMEOUT)) {
    message_log(INFO, "...Display timeout not set in NVS; defaulting");
    displayTimeout = DISPLAY_TIMEOUT_DEFAULT_S;
    if (!prefDisplay.putUShort(NVS_DISPLAY_TIMEOUT, displayTimeout)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to write NVS %s to %s",NVS_DISPLAY_TIMEOUT,NVS_APP_NAME);
      message_log(ERROR, logBuf);    
    }
  }
  else {
    displayTimeout = prefDisplay.getUShort(NVS_DISPLAY_TIMEOUT, DISPLAY_TIMEOUT_DEFAULT_S);  
    message_log(INFO, "...Display timeout retrieved from NVS");
  }

  // Ensure display timeout is a valid value
  if ((displayTimeout != DISPLAY_TIMEOUT_OFF) && (displayTimeout != DISPLAY_TIMEOUT_60S) &&
      (displayTimeout != DISPLAY_TIMEOUT_5M)  && (displayTimeout != DISPLAY_TIMEOUT_10M)) {
    snprintf(logBuf, sizeof(logBuf), "...Invalid display timeout of %u; defaulting", displayTimeout);
    displayTimeout = DISPLAY_TIMEOUT_DEFAULT_S;
    message_log(INFO, logBuf);
  }
  
  //engineStore.msg.engineHourMeter = 123.5;
  prefDisplay.end();

}


// ####################################################################################################
// Enable buzzer
// ####################################################################################################

void buzzer_on(void) {

  if (buzzerMode == BUZZER_MODE_OFF) {
    return;
  }
  
  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    if (buzzerMode == BUZZER_MODE_SOLID) {
      // Activate buzzer
      if (!buzzerOn) {
        digitalWrite(BUZZER_GPIO, HIGH);
        buzzerOn = true;
        message_log(INFO, "Buzzer on");
      }
      xSemaphoreGive(buzzerMutex);
    }
  }
}


// ####################################################################################################
// Disable buzzer
// ####################################################################################################

void buzzer_off(void) {

  if (xSemaphoreTake(buzzerMutex, portMAX_DELAY)) {
    // Deactivate buzzer
    if (buzzerOn) {
      digitalWrite(BUZZER_GPIO, LOW);
      buzzerOn = false;
      message_log(INFO, "Buzzer off");
    }
    xSemaphoreGive(buzzerMutex);
  }

}


// ####################################################################################################
// Network messages. Both functions run in the network task.
// ####################################################################################################

bool net_message(const msgData_t &msg, IPAddress from) {

  switch (msg.msgType) {

    case MSG_TYPE_HOSTINFO:
      udp_data_hostinfo_packet_process(msg.msgHostInfo);
      return true;

    case MSG_TYPE_DTTM:
      // Save IP of the clock master (the soft access point)
      if (msg.msgDttm.dttmSource == DTTM_SOURCE_CLOCK_MASTER) {
        snprintf(softAccessPointIP, sizeof(softAccessPointIP), "%s", from.toString().c_str());
      }
      udp_data_dttm_packet_process(msg.msgDttm);
      return true;

    case MSG_TYPE_POWER:
      udp_data_power_packet_process(msg.msgPower);
      return true;

    case MSG_TYPE_ACTIVITY:
      udp_data_activity_packet_process(msg.msgActivity);
      return true;

    case MSG_TYPE_BUZZER:
      udp_data_buzzer_packet_process(msg.msgBuzzer);
      return true;

    case MSG_TYPE_FIRE_DISPLAY_STATUS:
      if (deviceMode == DEVICE_MODE_FIRE) {
        fire_status_process(msg.msgCtrlToDisp);
      }
      return true;

    case MSG_TYPE_ENGINE_UPDATE:
      // Only an engine display acknowledges this
      if (deviceMode != DEVICE_MODE_ENGINE) {
        return false;
      }
      engine_hour_meter_set(msg.msgEngineUpd);
      return true;

    default:
      return false;
  }

}


// Outcome of a command sent from this display
void net_result(msgType_t type, brignet::SendResult result) {

  char        logBuf[LOG_BUF_LEN];
  const char *what = (type == MSG_TYPE_RESET)         ? "Controller reset" :
                     (type == MSG_TYPE_ENGINE_UPDATE) ? "Engine update"    : "Fire command";

  if (result == brignet::DELIVERED) {
    snprintf(logBuf, sizeof(logBuf), "%s confirmed", what);
    message_log(INFO, logBuf);
    return;
  }

  snprintf(logBuf, sizeof(logBuf), "Display %s: %s NOT confirmed", deviceLocationName, what);
  message_log(WARN, logBuf);
  activity_log(logBuf);

}


// ####################################################################################################
// Process received buzzer UDP packet
// ####################################################################################################

void udp_data_buzzer_packet_process(const msgBuzzer_t msgBuzzer) {

  switch (msgBuzzer.buzzerState) {

    case BUZZER_ON:
      buzzer_on();
      break;

    case BUZZER_OFF:
      buzzer_off();
      break;
  }

}


// ####################################################################################################
// Process received hostinfo UDP packet
// ####################################################################################################

void udp_data_hostinfo_packet_process(const msgHostInfo_t msgHostInfo) {

  uint8_t i;
  bool    foundIp;

  foundIp = false;
  if (hostInfoPtr != -1) {

    for (i = 0; i <= hostInfoPtr; i++) {
      if (strcmp(hostInfo[i].ipStr, msgHostInfo.ipStr) == 0) {
        hostInfo[i].rssi = msgHostInfo.rssi;
        strncpy(hostInfo[i].hostName, msgHostInfo.hostName, sizeof(hostInfo[i].hostName));
        //Serial.printf("Updated hostinfo %d %s %s %d",hostInfoPtr,
        //             msgHostInfo.ipStr, msgHostInfo.hostName,msgHostInfo.rssi);
        foundIp = true;
        break;
      }
    }
  }

  if (!foundIp) {
    if (hostInfoPtr < HOSTINFO_MAX - 1) {
      hostInfoPtr++;
      hostInfo[hostInfoPtr].rssi = msgHostInfo.rssi;
      strncpy(hostInfo[hostInfoPtr].ipStr, msgHostInfo.ipStr, sizeof(hostInfo[hostInfoPtr].ipStr));
      strncpy(hostInfo[hostInfoPtr].hostName, msgHostInfo.hostName, sizeof(hostInfo[hostInfoPtr].hostName));
      hostInfo[hostInfoPtr].rssi = msgHostInfo.rssi;
      //Serial.printf("Added hostinfo %d %s %s %d",hostInfoPtr,
      //               msgHostInfo.ipStr, msgHostInfo.hostName,msgHostInfo.rssi);
    }
    else {
      message_log(ERROR, "Maximum number of hostinfo records reached");
    }
  }

}


// ####################################################################################################
// Process received DTTM UDP packet
// ####################################################################################################

void udp_data_dttm_packet_process(const msgDttm_t msgDttm) {

  char logBuf[LOG_BUF_LEN];

  //message_log(INFO,"Processing data dttm packet...");

  // Ignore if we are the clock master, as we will by syncing via NTP
  if (clockMode == CLOCK_MASTER) {
    return;
  }

  // Is DTTM in message valid?
  if ((msgDttm.dttmGmt == 0) || !msgDttm.dttmValid) {
    message_log(WARN, "...Data dttm not valid");
    return;
  }

  // Copy message to local date/time structure
  deviceDttm.dttmGmt     = msgDttm.dttmGmt;
  deviceDttm.dttmLastUpd = msgDttm.dttmGmt;
  deviceDttm.dttmSource  = msgDttm.dttmSource;

  if (msgDttm.dttmSource == DTTM_SOURCE_CLOCK_MASTER) {
    deviceDttm.tzIdxMaster = msgDttm.tzIdx;
    deviceDttm.dstMaster   = msgDttm.dst;
  }

  // Update internal RTC
  rtcEsp.setTime(deviceDttm.dttmGmt);

  if (!deviceDttm.dttmValid) {
    message_log(INFO, "Initial set of date/time from incoming DTTM message");
    deviceDttm.dttmValid = true;
  }

  // Update external RTC
  if (rtcInstalled) {
    ds3231_update(deviceDttm.dttmGmt);
  }

  // Set the last boot DTTM for the system display page
  if (!lastBootDttmValid) {
    lastBootDttmGmt   = deviceDttm.dttmGmt - (millis() / 1000);
    lastBootDttmValid = true;
  }

  if (!prefDisplay.begin(NVS_APP_NAME,false)) {
    snprintf(logBuf, sizeof(logBuf),"Failed to open NVS %s",NVS_APP_NAME);
    message_log(ERROR, logBuf);
  }

  if (deviceDttm.tzSync == TZ_SYNC_MASTER) {

    if (deviceDttm.tzIdx != msgDttm.tzIdx) {

      snprintf(logBuf, sizeof(logBuf), "Incoming message timezone changed from %s to %s",
               tzNameShort[deviceDttm.tzIdx], tzNameShort[msgDttm.tzIdx]);
      message_log(INFO, logBuf);

      deviceDttm.tzIdx = msgDttm.tzIdx;

      if (!prefDisplay.putUChar(NVS_CLOCK_TZ, msgDttm.tzIdx)) {
        snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_TZ,NVS_APP_NAME);
        message_log(ERROR, logBuf);    
      }

    }
  }

  if (deviceDttm.dstSync == DST_SYNC_MASTER) {

    if (deviceDttm.dst != msgDttm.dst) {

      snprintf(logBuf, sizeof(logBuf), "Incoming message DST changed from %s to %s",
               boolText[deviceDttm.dst], boolText[msgDttm.dst]);
      message_log(INFO, logBuf);

      deviceDttm.dst = msgDttm.dst;

      if (!prefDisplay.putUChar(NVS_CLOCK_DST, msgDttm.dst)) {
        snprintf(logBuf, sizeof(logBuf),"Failed to write %s to %s",NVS_CLOCK_DST,NVS_APP_NAME);
        message_log(ERROR, logBuf);    
      }

    }
  }

  prefDisplay.end();

}


// ####################################################################################################
// Log Message
// ####################################################################################################

void message_log(const sev_t sev, const char* msg) {

  DateTime dateTimeGmt;
  time_t   timeGmt;
  msgLog_t msgLog;
  char     logBuf[255];

  dateTimeGmt = rtcEsp.getEpoch();
  timeGmt     = dateTimeGmt.unixtime();

  msgLog.millis = millis();
  msgLog.t      = timeGmt;
  msgLog.sev    = sev;
  strncpy(msgLog.msg, msg, sizeof(msgLog.msg));
  msgLog.msg[sizeof(msgLog.msg) - 1] = 0;

  log_store_add(LOG_STORE_SYSTEM, (uint32_t)timeGmt, (uint8_t)sev, msgLog.msg);   // For the Logs page

  if (loggerTaskCreated) {
    if (!xQueueSend(loggerQueue, (void *)&msgLog, pdMS_TO_TICKS(LOG_SEND_WAIT_MS))) {
      snprintf(logBuf, sizeof(logBuf), "Failed to send log message to queue: %s", msg);
      Serial.println(logBuf);
    }
  }
  else {
    Serial.println(msg);
  }

}


// ####################################################################################################
// Task Logger
// ####################################################################################################

void logger_task(void * parameter) {

  msgLog_t msgLog;
  char     logFmt[LOG_MSG_SIZE];
  tm       *timeinfo;
  char     tBuff[LOG_DTTM_SIZE];

  for (;;) {

    if (xQueueReceive(loggerQueue, &(msgLog), portMAX_DELAY)) {
      timeinfo = gmtime(&msgLog.t);
      strftime(tBuff, LOG_DTTM_SIZE, "%Y-%m-%d %H:%M:%S", timeinfo);
      snprintf(logFmt, sizeof(logFmt), "%lu %s %-5s %s", msgLog.millis, tBuff, sevName[msgLog.sev], msgLog.msg);
      Serial.println(logFmt);
    }
  }
}


// ####################################################################################################
// Broadcast UDP with IP address, RSSI, and hostname, and internet connectivity flag
// ####################################################################################################

void udp_data_hostinfo_send (void) {

  msgData_t msgData = {};

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  msgData.msgType          = MSG_TYPE_HOSTINFO;
  msgData.msgHostInfo.rssi = WiFi.RSSI();

  strncpy(msgData.msgHostInfo.hostName, wifiHostname, sizeof(msgData.msgHostInfo.hostName));
  snprintf(msgData.msgHostInfo.ipStr, sizeof(msgData.msgHostInfo.ipStr), "%s", WiFi.localIP().toString().c_str());

  brignet::send(msgData);

}


// ####################################################################################################
// Log the ESP32 hardware configuration (Libraries/Esp32Info)
// ####################################################################################################

void log_hardware_configuration(void) {

  const esp32Info_t *info = esp32_info_discover();

  if (!info) {
    message_log(WARN,"ESP32 hardware discovery failed: out of memory");
    return;
  }

  for (size_t i = 0; i < info->count; i++) {
    message_log(INFO,info->line[i]);
  }
  memcpy(deviceMacAddr,info->mac,sizeof(deviceMacAddr));
  psramInstalled = info->psramInstalled;

  esp32_info_free();

}


#ifndef LOAD_GFXFF
ERROR_Please_enable_LOAD_GFXFF_in_User_Setup!
#endif
