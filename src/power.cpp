// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <errno.h>
#include <CRC32.h>               // https://github.com/RobTillaart/CRC
#include "display.h"
#include "power.h"
#include "pageDisplayUtilities.h"
#include "modbusServer.h"
#include "modbusClient.h"
#include "activityLog.h"
#include "pageDisplay.h"
#include "victronScan.h"
#include "secrets.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define POWER_DATA_RECEIVED_TIMEOUT_MS     60000
#define VICTRON_BATTERY_UNIT               245     // Usual value; searched for if the GX does not know it
#define VICTRON_CHARGER_UNIT               0       // 0 = search for it
#define VICTRON_TIMEOUT_MS                 1000
#define VICTRON_SEARCH_INTERVAL_MS         1800000 // Look again for a missing device every 30 minutes
#define VICTRON_MODBUS_TCP_PORT            502
#define TCP_TIMEOUT_MS                     1000


// ####################################################################################################
// Constants
// ####################################################################################################

// Each Victron device has its own Modbus unit ID. The GX lists them under
// Settings > Services > Modbus TCP > Available services.
typedef enum {
   VICTRON_SYSTEM,
   VICTRON_BATTERY,
   VICTRON_CHARGER,
   VICTRON_SOURCES
} victronSource_t;

// Only the registers that are used. SoC from the system service is the fallback for the battery's own.
static const struct {
  victronSource_t source;
  uint16_t        address;
  bool            isSigned;
  float           scale;
}

victronRegisters[] = {
  { VICTRON_SYSTEM,   840, false, 10    },  // Battery voltage
  { VICTRON_SYSTEM,   841, true,  10    },  // Battery current
  { VICTRON_SYSTEM,   843, false, 1     },  // State of charge
  { VICTRON_SYSTEM,   846, false, 0.01f },  // Time to go
  { VICTRON_SYSTEM,   860, true,  1     },  // DC system power
  { VICTRON_BATTERY,  262, true,  10    },  // Temperature (only with a sensor fitted)
  { VICTRON_BATTERY,  266, false, 10    },  // State of charge
  { VICTRON_BATTERY,  268, false, 1     },  // Low voltage alarm
  { VICTRON_BATTERY,  272, false, 1     },  // Low SoC alarm
  { VICTRON_CHARGER, 2308, true,  10    },  // Output 1 current
  { VICTRON_CHARGER, 2314, true,  10    },  // AC current
  { VICTRON_CHARGER, 2316, true,  10    },  // AC current limit
  { VICTRON_CHARGER, 2317, false, 1     },  // Mode
  { VICTRON_CHARGER, 2318, false, 1     },  // State
  { VICTRON_CHARGER, 2319, false, 1     },  // Error code
};

#define VICTRON_REGISTERS  (sizeof(victronRegisters) / sizeof(victronRegisters[0]))

static const char *const victronName[VICTRON_SOURCES]  = { "system", "battery monitor", "charger" };

// Identifies each kind of device
// VICTRON_SYSTEM:  com.victronenergy.systm   = unit 100, Address  840 = Battery Voltage (System)
// VICTRON_BATTERY: com.victronenergy.battery = unit 245, Address  259 = Battery voltage
// VICTRON_CHARGER: com.victronenergy.charger = unit   ?, Address 2308 = Output 1 - current
static const uint16_t    victronProbe[VICTRON_SOURCES] = { 840, 259, 2308 };  


// ####################################################################################################
// Global Variables
// ####################################################################################################

powerCtx_t           powerCtx;
powerCtx_t           powerDisplay;
powerValid_t         powerValid;
TFT_eSprite          displayPower = TFT_eSprite(&tft);

static TimerHandle_t powerDataReceivedTimeoutTimer;
static bool          powerBatteryLowVoltageAlarmPrev;
static bool          powerBatteryLowSoCAlarmPrev;

static uint8_t       victronUnit[VICTRON_SOURCES] = { 100, VICTRON_BATTERY_UNIT, VICTRON_CHARGER_UNIT };
static bool          victronUnsupported[VICTRON_REGISTERS];
static bool          victronSearched[VICTRON_SOURCES];
static uint32_t      victronSearchMillis[VICTRON_SOURCES];


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void power_alarm_set            (void);
void power_alarm_clear          (void);
void power_data_received_timeout(const TimerHandle_t xTimer);
void udp_data_power_send        (void);


// ####################################################################################################
// Flag all power variables as not valid
// ####################################################################################################

void power_invalidate_values (void) {

  powerCtx.systemCcgxRelayValid             = false;
  powerCtx.systemBatteryVoltageValid        = false;
  powerCtx.systemBatteryCurrentValid        = false;
  powerCtx.systemBatterySoCValid            = false;
  powerCtx.systemBatteryTimeToGoValid       = false;
  powerCtx.systemChargerPowerValid          = false;
  powerCtx.systemDcSystemPowerValid         = false;
  powerCtx.batteryBatteryTemperatureValid   = false;
  powerCtx.batteryLowVoltageAlarmValid      = false;
  powerCtx.batteryHighVoltageAlarmValid     = false;
  powerCtx.batteryLowSoCAlarmValid          = false;
  powerCtx.batteryLowTemperatureAlarmValid  = false;
  powerCtx.batteryHighTemperatureAlarmValid = false;
  powerCtx.batteryTimeToGoValid             = false;
  powerCtx.chargerOutput1CurrentValid       = false;
  powerCtx.chargerOutput1TemperatureValid   = false;
  powerCtx.chargerAcCurrentValid            = false;
  powerCtx.chargerAcCurrentLimitValid       = false;
  powerCtx.chargerModeValid                 = false;
  powerCtx.chargerStateValid                = false;
  powerCtx.chargerErrorCodeValid            = false;
  powerCtx.chargerRelayOnChargerValid       = false;
  powerCtx.chargerLowVoltageAlarmValid      = false;
  powerCtx.chargerHighVoltageAlarmValid     = false;
  powerCtx.activeBattery                    = false;
  powerCtx.activeCharger                    = false;

}


// ####################################################################################################
// Create task to read Victron CCGX and broadcast data to other displays
// ####################################################################################################

void power_configure(void) {

  message_log(INFO, "Configuring power...");

  power_invalidate_values();

  powerBatteryLowVoltageAlarmPrev = false;
  powerBatteryLowSoCAlarmPrev     = false;

  powerDataReceivedTimeoutTimer = xTimerCreate(
                              "PowerTimeoutTimer",                            // Timer name
                              pdMS_TO_TICKS(POWER_DATA_RECEIVED_TIMEOUT_MS),  // Period
                              pdFALSE,                                        // Auto-reload (periodic timer)
                              NULL,                                           // Timer ID
                              power_data_received_timeout                     // Callback function
                            );

  displayPower.setColorDepth(1);
  displayPower.createSprite(DISPLAY_POWER_VALUE_WIDTH, DISPLAY_FONT_HEIGHT); // 80
  displayPower.setTextDatum(TL_DATUM);
  displayPower.setFreeFont(DISPLAY_FONT);

  message_log(INFO, "...Successfully configured power");

}


// ####################################################################################################
// No Victron unit found
// ####################################################################################################

static bool victron_no_such_unit(const int error) {

  return (error == EMBXGPATH) || (error == EMBXGTAR);

}


// ####################################################################################################
// Find modbus units
// ####################################################################################################

// The GX rejects unknown units at once, so trying them all takes only a few seconds
static uint8_t victron_find_unit(const victronSource_t source) {

  for (uint16_t unit = 1; unit <= 247; unit++) {
    errno = 0;
    if (modbusTCPClient.holdingRegisterRead(unit, victronProbe[source]) >= 0) {
      return unit;
    }
    if (!victron_no_such_unit(errno) && (errno != EMBXILADD)) {
      modbusTCPClient.stop();                    // Not an answer from the GX: give up
      break;
    }
  }
  return 0;

}


// ####################################################################################################
// Store modbus data
// ####################################################################################################

static void victron_store(const uint16_t address, const float value, const bool valid) {

  switch (address) {
    case 840:  powerCtx.systemBatteryVoltage      = value; powerCtx.systemBatteryVoltageValid      = valid; break;
    case 841:  powerCtx.systemBatteryCurrent      = value; powerCtx.systemBatteryCurrentValid      = valid; break;
    case 843:  powerCtx.systemBatterySoC          = value; powerCtx.systemBatterySoCValid          = valid; break;
    case 846:  powerCtx.systemBatteryTimeToGo     = value; powerCtx.systemBatteryTimeToGoValid     = valid; break;
    case 860:  powerCtx.systemDcSystemPower       = value; powerCtx.systemDcSystemPowerValid       = valid; break;
    case 262:  powerCtx.batteryBatteryTemperature = value; powerCtx.batteryBatteryTemperatureValid = valid; break;
    case 266:  powerCtx.systemBatterySoC          = value; powerCtx.systemBatterySoCValid          = valid; break;
    case 268:  powerCtx.batteryLowVoltageAlarm    = value; powerCtx.batteryLowVoltageAlarmValid    = valid; break;
    case 272:  powerCtx.batteryLowSoCAlarm        = value; powerCtx.batteryLowSoCAlarmValid        = valid; break;
    case 2308: powerCtx.chargerOutput1Current     = value; powerCtx.chargerOutput1CurrentValid     = valid; break;
    case 2314: powerCtx.chargerAcCurrent          = value; powerCtx.chargerAcCurrentValid          = valid; break;
    case 2316: powerCtx.chargerAcCurrentLimit     = value; powerCtx.chargerAcCurrentLimitValid     = valid; break;
    case 2317: powerCtx.chargerMode               = value; powerCtx.chargerModeValid               = valid; break;
    case 2318: powerCtx.chargerState              = value; powerCtx.chargerStateValid              = valid; break;
    case 2319: powerCtx.chargerErrorCode          = value; powerCtx.chargerErrorCodeValid          = valid; break;
  }

}


// ####################################################################################################
// Find Victron CCGX from a list of possible IP addresses
// ####################################################################################################

bool find_victron_ccgx(IPAddress *ccgxIpAddr) {

  char  logBuf[LOG_BUF_LEN];
  bool  connected;

  IPAddress victronIPs[] = {
    IPAddress(SECRET_VICTRON_IP_ADDRESS_DEV),
    IPAddress(SECRET_VICTRON_IP_ADDRESS_PROD)
  };

  for (const IPAddress &ip : victronIPs) {

    WiFiClient client;

    snprintf(logBuf, sizeof(logBuf),"Checking for Victron Modbus port %s:%d...",ip.toString().c_str(),VICTRON_MODBUS_TCP_PORT);
    message_log(INFO, logBuf);

    connected = client.connect(ip,VICTRON_MODBUS_TCP_PORT,TCP_TIMEOUT_MS);

    client.stop();

    if (connected) {
      snprintf(logBuf, sizeof(logBuf),"...Victron CCGX Modbus found at %s",ip.toString().c_str());
      message_log(INFO, logBuf);
      *ccgxIpAddr = ip;
      return true;
    }

    message_log(INFO,"...Victron device not found");

  }

  return false;

}


// ####################################################################################################
// Read from Victron CCGX via Modbux TCP
// ####################################################################################################

static void victron_poll(void) {

  char      logBuf[LOG_BUF_LEN];
  IPAddress serverCcgx;
  uint8_t   systemReads  = 0;
  uint8_t   batteryReads = 0;
  uint8_t   chargerReads = 0;
  float     values[VICTRON_REGISTERS];
  bool      have[VICTRON_REGISTERS] = {};
  bool      firstSearch;

  // No use trying if Wi-Fi not up
  if (WiFi.status() != WL_CONNECTED) {
    powerCtx.active = false;
    power_invalidate_values();
    return;
  }

  if (!modbusTCPClient.connected()) {

    modbusTCPClient.setTimeout(VICTRON_TIMEOUT_MS);

    // Check if an expected server is listening on the Modbus port
    if (!find_victron_ccgx(&serverCcgx)) {
      message_log(WARN, "No Victron server found listening on 502/TCP");
      return;
    }
    if (!modbusTCPClient.begin(serverCcgx)) {
      snprintf(logBuf, sizeof(logBuf),"Failed to connect Victron Modbus TCP Client to %s:502. Reason: %s",
                serverCcgx.toString().c_str(),
                modbusTCPClient.lastError());
      message_log(WARN, logBuf);
      powerCtx.active = false;
      power_invalidate_values();
      return;
    }
    message_log(INFO, "Victron Modbus TCP Client connected");
    memset(victronUnsupported, 0, sizeof(victronUnsupported));
  }

  // Find devices whose unit ID is not known
  for (uint8_t s = VICTRON_BATTERY; s < VICTRON_SOURCES; s++) {
    if (!victronUnit[s] && modbusTCPClient.connected() &&
        (!victronSearched[s] || ((millis() - victronSearchMillis[s]) >= VICTRON_SEARCH_INTERVAL_MS))) {
      firstSearch            = !victronSearched[s];
      victronSearched[s]     = true;
      victronSearchMillis[s] = millis();
      victronUnit[s]         = victron_find_unit((victronSource_t)s);
      if (victronUnit[s]) {
        snprintf(logBuf, sizeof(logBuf), "Victron %s found at unit %u", victronName[s], victronUnit[s]);
        message_log(INFO, logBuf);
      }
      else if (firstSearch) {
        snprintf(logBuf, sizeof(logBuf), "No Victron %s on the CCGX", victronName[s]);
        message_log(INFO, logBuf);
      }
    }
    else {
      snprintf(logBuf, sizeof(logBuf), "Skipping Unit search for %s, %d, %d", victronName[s],victronUnit[s],victronSearched[s]);
      message_log(INFO, logBuf);
    }
  }
  
  if (!modbusTCPClient.connected()) {
    powerCtx.active = false;
    power_invalidate_values();
    message_log(WARN, "Victron Modbus TCP Client not connected; exiting power_read");
    return;
  }

  for (uint8_t i = 0; i < VICTRON_REGISTERS; i++) {
    victronSource_t source = victronRegisters[i].source;

    if (!victronUnit[source] || victronUnsupported[i]) {
      continue;
    }

        snprintf(logBuf, sizeof(logBuf), "Reading register %d %d", victronUnit[source], victronRegisters[i].address);
        message_log(INFO, logBuf);

    errno = 0;
    long raw = modbusTCPClient.holdingRegisterRead(victronUnit[source], victronRegisters[i].address);

    if (raw >= 0) {
      // Victron reports "no value" as the largest number the type can hold
      if (raw != (victronRegisters[i].isSigned ? 0x7FFF : 0xFFFF)) {
        float value = victronRegisters[i].isSigned ? (float)(int16_t)raw : (float)(uint16_t)raw;
        values[i] = value / victronRegisters[i].scale;
        have[i]   = true;
      }
      switch (source) {
        case VICTRON_SYSTEM:
          systemReads++;
          powerCtx.active = true;
          break;
        case VICTRON_BATTERY:
          batteryReads++;
          break;
        case VICTRON_CHARGER:
          chargerReads++;
          break;
        case VICTRON_SOURCES:
          break;
      }
      continue;
    }

    int error = errno;
    snprintf(logBuf, sizeof(logBuf), "Victron %s unit %u register %u: %s", victronName[source],
             victronUnit[source], victronRegisters[i].address, modbus_strerror(error));
    message_log(WARN, logBuf);

    if (error == EMBXILADD) {
      victronUnsupported[i] = true;              // This device does not have it: stop asking
    }
    else if (victron_no_such_unit(error)) {
      if (source != VICTRON_SYSTEM) {
        victronUnit[source]     = 0;             // Unit ID has changed: search for it
        victronSearched[source] = false;
      }
    }
    else {
      // Timeout or garbled reply. A late reply would be taken as the answer to the next
      // request, so every later read would fail: start again with a new connection
      modbusTCPClient.stop();
      return;                                    // Keep the last complete set of readings
    }
  }

  // Clear what could not be read first, so that where two registers feed one value
  // (state of charge) the one that was read still wins
  for (uint8_t i = 0; i < VICTRON_REGISTERS; i++) {
    if (!have[i]) {
      victron_store(victronRegisters[i].address, 0, false);
    }
  }
  for (uint8_t i = 0; i < VICTRON_REGISTERS; i++) {
    if (have[i]) {
      victron_store(victronRegisters[i].address, values[i], true);
    }
  }

  powerCtx.activeBattery = (batteryReads > 0);
  powerCtx.activeCharger = (chargerReads > 0);
  powerCtx.active = (systemReads > 0);

  if (powerCtx.active) {
    udp_data_power_send();
  }

}


// ####################################################################################################
// Poll the CCGX, then track the link and serve the Victron configuration page
// ####################################################################################################

void power_read(void) {

  victron_poll();
  victron_link_update(modbusTCPClient.connected());
  victron_scan_service();

}


// A completed scan knows the current unit IDs: use them if the polled ones have gone
void victron_units_found(const uint8_t *batteries, const uint8_t nBatteries,
                         const uint8_t *chargers,  const uint8_t nChargers) {

  const uint8_t *found[VICTRON_SOURCES] = { NULL, batteries,  chargers  };
  const uint8_t  count[VICTRON_SOURCES] = { 0,    nBatteries, nChargers };

  for (uint8_t s = VICTRON_BATTERY; s < VICTRON_SOURCES; s++) {
    if (count[s] && !memchr(found[s], victronUnit[s], count[s])) {
      victronUnit[s] = found[s][0];
    }
  }

}


// ####################################################################################################
// Send Data Power Message
// ####################################################################################################

void udp_data_power_send(void) {

  msgData_t msgData = {};

  if (WiFi.status() == WL_CONNECTED) {

    msgData.msgType                               = MSG_TYPE_POWER;

    msgData.msgPower.systemCcgxRelay              = powerCtx.systemCcgxRelay;
    msgData.msgPower.systemBatteryVoltage         = powerCtx.systemBatteryVoltage;
    msgData.msgPower.systemBatteryCurrent         = powerCtx.systemBatteryCurrent;
    msgData.msgPower.systemBatterySoC             = powerCtx.systemBatterySoC;
    msgData.msgPower.systemBatteryTimeToGo        = powerCtx.systemBatteryTimeToGo;
    msgData.msgPower.systemChargerPower           = powerCtx.systemChargerPower;
    msgData.msgPower.systemDcSystemPower          = powerCtx.systemDcSystemPower;

    msgData.msgPower.batteryBatteryTemperature    = powerCtx.batteryBatteryTemperature;
    msgData.msgPower.batteryLowVoltageAlarm       = powerCtx.batteryLowVoltageAlarm;
    msgData.msgPower.batteryHighVoltageAlarm      = powerCtx.batteryHighVoltageAlarm;
    msgData.msgPower.batteryLowSoCAlarm           = powerCtx.batteryLowSoCAlarm;
    msgData.msgPower.batteryLowTemperatureAlarm   = powerCtx.batteryLowTemperatureAlarm;
    msgData.msgPower.batteryHighTemperatureAlarm  = powerCtx.batteryHighTemperatureAlarm;
    msgData.msgPower.batteryTimeToGo              = powerCtx.batteryTimeToGo;

    msgData.msgPower.chargerOutput1Current        = powerCtx.chargerOutput1Current;
    msgData.msgPower.chargerOutput1Temperature    = powerCtx.chargerOutput1Temperature;
    msgData.msgPower.chargerAcCurrent             = powerCtx.chargerAcCurrent;
    msgData.msgPower.chargerAcCurrentLimit        = powerCtx.chargerAcCurrentLimit;
    msgData.msgPower.chargerMode                  = powerCtx.chargerMode;
    msgData.msgPower.chargerState                 = powerCtx.chargerState;
    msgData.msgPower.chargerErrorCode             = powerCtx.chargerErrorCode;
    msgData.msgPower.chargerRelayOnCharger        = powerCtx.chargerRelayOnCharger;
    msgData.msgPower.chargerLowVoltageAlarm       = powerCtx.chargerLowVoltageAlarm;
    msgData.msgPower.chargerHighVoltageAlarm      = powerCtx.chargerHighVoltageAlarm;

    msgData.msgPower.systemCcgxRelayValid              = powerCtx.systemCcgxRelayValid;
    msgData.msgPower.systemBatteryVoltageValid         = powerCtx.systemBatteryVoltageValid;
    msgData.msgPower.systemBatteryCurrentValid         = powerCtx.systemBatteryCurrentValid;
    msgData.msgPower.systemBatterySoCValid             = powerCtx.systemBatterySoCValid;
    msgData.msgPower.systemBatteryTimeToGoValid        = powerCtx.systemBatteryTimeToGoValid;
    msgData.msgPower.systemChargerPowerValid           = powerCtx.systemChargerPowerValid;
    msgData.msgPower.systemDcSystemPowerValid          = powerCtx.systemDcSystemPowerValid;

    msgData.msgPower.batteryBatteryTemperatureValid    = powerCtx.batteryBatteryTemperatureValid;
    msgData.msgPower.batteryLowVoltageAlarmValid       = powerCtx.batteryLowVoltageAlarmValid;
    msgData.msgPower.batteryHighVoltageAlarmValid      = powerCtx.batteryHighVoltageAlarmValid;
    msgData.msgPower.batteryLowSoCAlarmValid           = powerCtx.batteryLowSoCAlarmValid;
    msgData.msgPower.batteryLowTemperatureAlarmValid   = powerCtx.batteryLowTemperatureAlarmValid;
    msgData.msgPower.batteryHighTemperatureAlarmValid  = powerCtx.batteryHighTemperatureAlarmValid;
    msgData.msgPower.batteryTimeToGoValid              = powerCtx.batteryTimeToGoValid;

    msgData.msgPower.chargerOutput1CurrentValid        = powerCtx.chargerOutput1CurrentValid;
    msgData.msgPower.chargerOutput1TemperatureValid    = powerCtx.chargerOutput1TemperatureValid;
    msgData.msgPower.chargerAcCurrentValid             = powerCtx.chargerAcCurrentValid;
    msgData.msgPower.chargerAcCurrentLimitValid        = powerCtx.chargerAcCurrentLimitValid;
    msgData.msgPower.chargerModeValid                  = powerCtx.chargerModeValid;
    msgData.msgPower.chargerStateValid                 = powerCtx.chargerStateValid;
    msgData.msgPower.chargerErrorCodeValid             = powerCtx.chargerErrorCodeValid;
    msgData.msgPower.chargerRelayOnChargerValid        = powerCtx.chargerRelayOnChargerValid;
    msgData.msgPower.chargerLowVoltageAlarmValid       = powerCtx.chargerLowVoltageAlarmValid;
    msgData.msgPower.chargerHighVoltageAlarmValid      = powerCtx.chargerHighVoltageAlarmValid;

    msgData.msgPower.active                            = powerCtx.active;
    msgData.msgPower.activeBattery                     = powerCtx.activeBattery;
    msgData.msgPower.activeCharger                     = powerCtx.activeCharger;

    brignet::send(msgData);

  }
}


// ####################################################################################################
// Power data received timeout
// ####################################################################################################

void power_data_received_timeout(const TimerHandle_t xTimer) {

  powerCtx.active    = false;
  power_invalidate_values();

  if (displayPage == DISPLAY_PAGE_POWER) {
    displayPage = DISPLAY_PAGE_MENU;
  }

  message_log(WARN, "Power data received timeout");

}


// ####################################################################################################
// Process received power UDP packet
// ####################################################################################################

void udp_data_power_packet_process(msgPower_t msgPower) {

  if (clockMode == CLOCK_MASTER) {
    return;
  }

  if (!powerCtx.active) {
    message_log(INFO, "Power data newly received");
    powerCtx.active = true;
  }

  xTimerReset(powerDataReceivedTimeoutTimer, 0);

  powerCtx.systemCcgxRelay              = msgPower.systemCcgxRelay;
  powerCtx.systemBatteryVoltage         = msgPower.systemBatteryVoltage;
  powerCtx.systemBatteryCurrent         = msgPower.systemBatteryCurrent;
  powerCtx.systemBatterySoC             = msgPower.systemBatterySoC;
  powerCtx.systemBatteryTimeToGo        = msgPower.systemBatteryTimeToGo;
  powerCtx.systemChargerPower           = msgPower.systemChargerPower;
  powerCtx.systemDcSystemPower          = msgPower.systemDcSystemPower;

  powerCtx.batteryBatteryTemperature    = msgPower.batteryBatteryTemperature;
  powerCtx.batteryLowVoltageAlarm       = msgPower.batteryLowVoltageAlarm;
  powerCtx.batteryHighVoltageAlarm      = msgPower.batteryHighVoltageAlarm;
  powerCtx.batteryLowSoCAlarm           = msgPower.batteryLowSoCAlarm;
  powerCtx.batteryLowTemperatureAlarm   = msgPower.batteryLowTemperatureAlarm;
  powerCtx.batteryHighTemperatureAlarm  = msgPower.batteryHighTemperatureAlarm;
  powerCtx.batteryTimeToGo              = msgPower.batteryTimeToGo;

  powerCtx.chargerOutput1Current        = msgPower.chargerOutput1Current;
  powerCtx.chargerOutput1Temperature    = msgPower.chargerOutput1Temperature;
  powerCtx.chargerAcCurrent             = msgPower.chargerAcCurrent;
  powerCtx.chargerAcCurrentLimit        = msgPower.chargerAcCurrentLimit;
  powerCtx.chargerMode                  = msgPower.chargerMode;
  powerCtx.chargerState                 = msgPower.chargerState;
  powerCtx.chargerErrorCode             = msgPower.chargerErrorCode;
  powerCtx.chargerRelayOnCharger        = msgPower.chargerRelayOnCharger;
  powerCtx.chargerLowVoltageAlarm       = msgPower.chargerLowVoltageAlarm;
  powerCtx.chargerHighVoltageAlarm      = msgPower.chargerHighVoltageAlarm;

  powerCtx.systemCcgxRelayValid              = msgPower.systemCcgxRelayValid;
  powerCtx.systemBatteryVoltageValid         = msgPower.systemBatteryVoltageValid;
  powerCtx.systemBatteryCurrentValid         = msgPower.systemBatteryCurrentValid;
  powerCtx.systemBatterySoCValid             = msgPower.systemBatterySoCValid;
  powerCtx.systemBatteryTimeToGoValid        = msgPower.systemBatteryTimeToGoValid;
  powerCtx.systemChargerPowerValid           = msgPower.systemChargerPowerValid;
  powerCtx.systemDcSystemPowerValid          = msgPower.systemDcSystemPowerValid;

  powerCtx.batteryBatteryTemperatureValid    = msgPower.batteryBatteryTemperatureValid;
  powerCtx.batteryLowVoltageAlarmValid       = msgPower.batteryLowVoltageAlarmValid;
  powerCtx.batteryHighVoltageAlarmValid      = msgPower.batteryHighVoltageAlarmValid;
  powerCtx.batteryLowSoCAlarmValid           = msgPower.batteryLowSoCAlarmValid;
  powerCtx.batteryLowTemperatureAlarmValid   = msgPower.batteryLowTemperatureAlarmValid;
  powerCtx.batteryHighTemperatureAlarmValid  = msgPower.batteryHighTemperatureAlarmValid;
  powerCtx.batteryTimeToGoValid              = msgPower.batteryTimeToGoValid;

  powerCtx.chargerOutput1CurrentValid        = msgPower.chargerOutput1CurrentValid;
  powerCtx.chargerOutput1TemperatureValid    = msgPower.chargerOutput1TemperatureValid;
  powerCtx.chargerAcCurrentValid             = msgPower.chargerAcCurrentValid;
  powerCtx.chargerAcCurrentLimitValid        = msgPower.chargerAcCurrentLimitValid;
  powerCtx.chargerModeValid                  = msgPower.chargerModeValid;
  powerCtx.chargerStateValid                 = msgPower.chargerStateValid;
  powerCtx.chargerErrorCodeValid             = msgPower.chargerErrorCodeValid;
  powerCtx.chargerRelayOnChargerValid        = msgPower.chargerRelayOnChargerValid;
  powerCtx.chargerLowVoltageAlarmValid       = msgPower.chargerLowVoltageAlarmValid;
  powerCtx.chargerHighVoltageAlarmValid      = msgPower.chargerHighVoltageAlarmValid;

  powerCtx.active                            = msgPower.active;
  powerCtx.activeBattery                     = msgPower.activeBattery;
  powerCtx.activeCharger                     = msgPower.activeCharger;

  if (powerCtx.batteryLowVoltageAlarm) {
    if (!powerBatteryLowVoltageAlarmPrev) {
      powerBatteryLowVoltageAlarmPrev = true;
      power_alarm_set();
    }
  }
  else {
    if (powerBatteryLowVoltageAlarmPrev) {
      powerBatteryLowVoltageAlarmPrev = false;
      power_alarm_clear();
    }
  }

  if (powerCtx.batteryLowSoCAlarm) {
    if (!powerBatteryLowSoCAlarmPrev) {
      powerBatteryLowSoCAlarmPrev = true;
      power_alarm_set();
    }
  }
  else {
    if (powerBatteryLowSoCAlarmPrev) {
      powerBatteryLowSoCAlarmPrev = false;
      power_alarm_clear();
    }
  }

}


// ####################################################################################################
// Power Alarm Set
// ####################################################################################################

void power_alarm_set(void) {

  // Display to full brightness
  displayBacklite = LCD_BACKLITE_MAXIMUM;
  ledcWrite(LCD_BACKLITE_GPIO, displayBacklite);

  // Display fire page
  displayPage = DISPLAY_PAGE_POWER;

  buzzer_on();

  xTimerReset(displayPageTimeoutTimer, 0);

}


// ####################################################################################################
// Power Alarm Clear
// ####################################################################################################

void power_alarm_clear(void) {

  buzzer_off();

}