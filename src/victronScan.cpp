#include <Arduino.h>
#include <errno.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include "display.h"
#include "modbusClient.h"
#include "pageReport.h"
#include "wifiDisplay.h"
#include "victronScan.h"
#include "victronLocate.h"

#define SCAN_MAX_DEVICES  32
#define SCAN_LAST_UNIT    247                  // Highest Modbus unit ID
#define NONE              0                    // No register

typedef struct {
  uint16_t    address;
  bool        isSigned;
  float       scale;
  const char *suffix;
} scanValue_t;

typedef struct {
  const char *name;
  uint16_t    probe;          // A register that only this kind of device has
  scanValue_t value[2];
  uint16_t    state;          // 0 if none
  const char *states;         // "0=Off;1=..."
} scanType_t;

#define CHARGE_STATES  "0=Off;1=Low power;2=Fault;3=Bulk;4=Absorption;5=Float;6=Storage;7=Equalize;8=Passthru;9=Inverting;10=Assist;11=Supply;252=External;"
#define GEN_STATES     "0=Standby;1=Starting;2=Starting;3=Starting;4=Starting;5=Starting;6=Starting;7=Starting;8=Running;9=Stopping;10=Error;"
#define OK_STATES      "0=OK;1=Open circuit;2=Short circuit;3=Reversed;4=Unknown;5=Error;"
#define DC(v, a)       { { v, false, 100, "V" }, { a, true, 10, "A" } }
#define NOVALUE        { NONE, false, 1, "" }

// Registers from Victron's CCGX Modbus TCP register list. System, battery and charger
// come first: they are always shown
static const scanType_t scanTypes[] = {
  { "System",         840,  { { 840, false, 10, "V" }, { 843, false, 1, "%" } },   844,  "0=Idle;1=Charging;2=Discharging;" },
  { "Battery",        259,  { { 259, false, 100, "V" }, { 266, false, 10, "%" } }, NONE, "" },
  { "Charger",        2307, DC(2307, 2308),                                        2318, CHARGE_STATES },
  { "VE.Bus",         31,   DC(26, 27),                                            31,   CHARGE_STATES },
  { "Multi",          4530, DC(4526, 4527),                                        4530, CHARGE_STATES },
  { "AC system",      4900, { NOVALUE, NOVALUE },                                  4900, CHARGE_STATES },
  { "Inverter",       3128, DC(3105, 3106),                                        3128, "0=Off;1=Search;2=Fault;9=Inverting;" },
  { "Solar charger",  771,  DC(771, 772),                                          775,  CHARGE_STATES },
  { "PV inverter",    1027, { { 1027, false, 10, "V" }, { 1029, false, 1, "W" } }, NONE, "" },
  { "Alternator",     4100, DC(4100, 4101),                                        4112, CHARGE_STATES },
  { "DC-DC",          4804, DC(4804, 4805),                                        4808, CHARGE_STATES },
  { "DC source",      4200, DC(4200, 4201),                                        NONE, "" },
  { "DC load",        4300, DC(4300, 4301),                                        NONE, "" },
  { "DC system",      4400, DC(4400, 4401),                                        NONE, "" },
  { "Fuel cell",      4000, DC(4000, 4001),                                        NONE, "" },
  { "Grid meter",     2600, { { 2600, true, 1, "W" }, NOVALUE },                   NONE, "" },
  { "AC load",        3900, { { 3900, true, 1, "W" }, NOVALUE },                   NONE, "" },
  { "AC genset",      3200, { { 3200, false, 10, "V" }, { 3209, false, 100, "Hz" } }, 3213, GEN_STATES },
  { "DC genset",      5205, DC(5205, 5206),                                        5201, GEN_STATES },
  { "Generator ctrl", 3506, { { 3502, false, 1, "s run" }, NOVALUE },              3506, "0=Stopped;1=Running;2=Warm-up;3=Cool-down;4=Stopping;10=Error;" },
  { "Motor drive",    2050, DC(2050, 2051),                                        NONE, "" },
  { "EV charger",     3824, { { 3821, false, 1, "W" }, NOVALUE },                  3824, "0=Disconnected;1=Connected;2=Charging;3=Charged;" },
  { "Tank",           3004, { { 3004, false, 10, "%" }, NOVALUE },                 3007, OK_STATES },
  { "Temperature",    3304, { { 3304, true, 100, "C" }, NOVALUE },                 3305, OK_STATES },
  { "GPS",            2806, { { 2807, false, 1, " sats" }, NOVALUE },              2806, "0=No fix;1=Fix;" },
  { "Weather",        3600, { { 3600, false, 10, "W/m2" }, NOVALUE },              NONE, "" },
  { "Digital input",  3422, { NOVALUE, NOVALUE },                                  NONE, "" },
  { "Pulse meter",    3402, { NOVALUE, NOVALUE },                                  NONE, "" },
  { "Pump",           4700, { NOVALUE, NOVALUE },                                  4700, "0=Stopped;1=Running;" },
  { "Heat pump",      5501, { NOVALUE, NOVALUE },                                  5501, "0=Off;1=Error;2=Startup;3=Heating;4=Cooling;" },
};

#define SCAN_TYPES    (sizeof(scanTypes) / sizeof(scanTypes[0]))
#define TYPE_SYSTEM   0
#define TYPE_BATTERY  1
#define TYPE_CHARGER  2
#define TYPES_ALWAYS  3

typedef struct {
  uint8_t unit;
  uint8_t type;
  bool    online;
  char    status[40];
} scanDevice_t;

typedef struct {
  uint8_t      count;
  time_t       scanned;
  bool         complete;
  scanDevice_t device[SCAN_MAX_DEVICES];
} scanResult_t;

typedef struct {
  bool     connected;
  bool     ever;
  time_t   connectedAt;
  time_t   lostAt;
  uint32_t connectedMillis;
  uint32_t lostMillis;
  char     ip[16];
} scanLink_t;

static scanResult_t  scanShown;                  // Guarded by scanMux
static scanResult_t  scanWork;                   // House task only
static scanLink_t    scanLink;                   // Guarded by scanMux
static portMUX_TYPE  scanMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool scanRequested;
static volatile bool scanRunning;
static volatile uint16_t scanUnit;               // Unit ID being scanned, for progress


void victron_link_update(const bool connected) {

  char ip[16] = "";

  if (connected) {
    extern WiFiClient wifiClientCcgx;
    snprintf(ip, sizeof(ip), "%s", wifiClientCcgx.remoteIP().toString().c_str());
  }
  time_t now = rtcEsp.getEpoch();

  portENTER_CRITICAL(&scanMux);
  if (connected && !scanLink.connected) {
    scanLink.ever            = true;
    scanLink.connectedAt     = now;
    scanLink.connectedMillis = millis();
  }
  else if (!connected && scanLink.connected) {
    scanLink.lostAt     = now;
    scanLink.lostMillis = millis();
  }
  scanLink.connected = connected;
  if (connected) {
    memcpy(scanLink.ip, ip, sizeof(ip));
  }
  portEXIT_CRITICAL(&scanMux);

}


void victron_scan_request(void) {

  scanRequested = true;
  wifi_wake();

}


static bool scan_state_name(const char *states, const long code, char *name, const size_t size) {

  for (const char *p = states; *p; p = strchr(p, ';') + 1) {
    const char *equals = strchr(p, '=');
    const char *end    = strchr(p, ';');
    if (atol(p) == code) {
      snprintf(name, size, "%.*s", (int)(end - equals - 1), equals + 1);
      return true;
    }
  }
  return false;

}


// Read the values shown for one device. false if the connection can no longer be trusted
static bool scan_read_status(scanDevice_t &device) {

  const scanType_t &type = scanTypes[device.type];
  size_t            used = 0;
  char              name[20];

  device.online    = true;
  device.status[0] = 0;

  for (uint8_t i = 0; i < 3; i++) {
    uint16_t address = (i == 0) ? type.state : type.value[i - 1].address;
    if (!address) {
      continue;
    }
    errno = 0;
    long raw = modbusTCPClient.holdingRegisterRead(device.unit, address);
    if (raw < 0) {
      if (errno == EMBXILADD) {
        continue;
      }
      device.online = false;
      return (errno == EMBXGPATH) || (errno == EMBXGTAR);
    }
    if (used >= sizeof(device.status)) {
      continue;
    }
    if (i == 0) {
      if ((raw != 0xFFFF) && scan_state_name(type.states, raw, name, sizeof(name))) {
        used += snprintf(device.status + used, sizeof(device.status) - used, "%s  ", name);
      }
    }
    else {
      const scanValue_t &value = type.value[i - 1];
      if (raw != (value.isSigned ? 0x7FFF : 0xFFFF)) {
        float number = value.isSigned ? (float)(int16_t)raw : (float)(uint16_t)raw;
        used += snprintf(device.status + used, sizeof(device.status) - used, "%.*f%s  ",
                         (value.scale > 1) ? 1 : 0, number / value.scale, value.suffix);
      }
    }
  }
  return true;

}


static void scan_publish(void) {

  portENTER_CRITICAL(&scanMux);
  scanShown = scanWork;
  portEXIT_CRITICAL(&scanMux);

}


// Try every unit ID. The GX answers "target failed to respond" for a unit that does not
// exist, and "path unavailable" for a register belonging to another kind of device
static void scan_units(void) {

  scanWork.count    = 0;
  scanWork.complete = false;

  for (uint16_t unit = 1; unit <= SCAN_LAST_UNIT; unit++) {
    scanUnit = unit;
    for (uint8_t t = 0; t < SCAN_TYPES; t++) {
      errno = 0;
      if (modbusTCPClient.holdingRegisterRead(unit, scanTypes[t].probe) >= 0) {
        if (scanWork.count < SCAN_MAX_DEVICES) {
          scanDevice_t &device = scanWork.device[scanWork.count++];
          device.unit = unit;
          device.type = t;
          if (!scan_read_status(device)) {
            modbusTCPClient.stop();
            return;
          }
        }
        if (unit != 100) {
          break;                              // Only unit 100 hosts several services
        }
      }
      else if (errno == EMBXGTAR) {
        break;                                // No such unit
      }
      else if ((errno != EMBXGPATH) && (errno != EMBXILADD)) {
        message_log(WARN, "Victron scan stopped: no reply from the CCGX");
        modbusTCPClient.stop();               // A late reply would upset later reads
        return;
      }
    }
    vTaskDelay(1);
  }

  scanWork.complete = true;

  uint8_t batteries[SCAN_MAX_DEVICES], chargers[SCAN_MAX_DEVICES];
  uint8_t nBatteries = 0, nChargers = 0;
  for (uint8_t i = 0; i < scanWork.count; i++) {
    if (scanWork.device[i].type == TYPE_BATTERY) {
      batteries[nBatteries++] = scanWork.device[i].unit;
    }
    if (scanWork.device[i].type == TYPE_CHARGER) {
      chargers[nChargers++] = scanWork.device[i].unit;
    }
  }
  victron_units_found(batteries, nBatteries, chargers, nChargers);

}


void victron_scan_service(void) {

  if (!modbusTCPClient.connected()) {
    return;                                   // A requested scan waits for the connection
  }

  if (scanRequested) {
    scanRequested = false;
    scanUnit      = 0;
    scanRunning   = true;
    scan_units();
    scanWork.scanned = rtcEsp.getEpoch();
    scan_publish();
    scanRunning = false;
  }
  else if (displayPage == DISPLAY_PAGE_VICTRON) {
    for (uint8_t i = 0; i < scanWork.count; i++) {      // Keep the status current
      if (!scan_read_status(scanWork.device[i])) {
        modbusTCPClient.stop();
        break;
      }
    }
    scan_publish();
  }

  victron_link_update(modbusTCPClient.connected());

}


void victron_scan_report(void) {

  static scanResult_t result;                 // Display task only
  scanLink_t          link;
  char                when[24], span[20];

  portENTER_CRITICAL(&scanMux);
  result = scanShown;
  link   = scanLink;
  portEXIT_CRITICAL(&scanMux);

  if (link.connected) {
    report_line(TFT_GREEN, "CCGX: connected to %s:502", link.ip);
    report_time(link.connectedAt, when, sizeof(when));
    report_duration((millis() - link.connectedMillis) / 1000, span, sizeof(span));
    report_line(TFT_WHITE, "Connected at %s, for %s", when, span);
  }
  else {
    report_line(TFT_RED, "CCGX: not connected%s", (WiFi.status() == WL_CONNECTED) ? "" : " (no station Wi-Fi)");
    uint8_t host = victron_locate_progress();
    if (host) {
      report_line(TFT_YELLOW, "Searching network for CCGX... %u of 254", host);
    }
    if (link.ever) {
      report_time(link.connectedAt, when, sizeof(when));
      report_line(TFT_WHITE, "Last connected at %s", when);
      report_duration((millis() - link.lostMillis) / 1000, span, sizeof(span));
      report_line(TFT_YELLOW, "Time since connection lost: %s", span);
    }
    else {
      report_line(TFT_YELLOW, "Never connected since restart");
    }
  }

  if (scanRunning) {
    report_line(TFT_YELLOW, "Scanning unit IDs... %u of %u", (unsigned)scanUnit, (unsigned)SCAN_LAST_UNIT);
  }
  else if (scanRequested) {
    report_line(TFT_YELLOW, "Scan waiting for the CCGX...");
  }
  if (result.scanned) {
    report_time(result.scanned, when, sizeof(when));
    report_line(result.complete ? TFT_LIGHTGREY : TFT_YELLOW, "Scanned %s%s", when,
                result.complete ? "" : " (incomplete)");
  }

  // Grouped by kind, in table order
  for (uint8_t t = 0; t < SCAN_TYPES; t++) {
    bool found = false;
    for (uint8_t i = 0; i < result.count; i++) {
      const scanDevice_t &device = result.device[i];
      if (device.type != t) {
        continue;
      }
      found = true;
      bool online = link.connected && device.online;
      report_line(online ? TFT_GREEN : TFT_RED, "%s  [%u]  %s", scanTypes[t].name, device.unit,
                  online ? (device.status[0] ? device.status : "online") : "offline");
    }
    if (!found && (t < TYPES_ALWAYS)) {
      report_line(TFT_DARKGREY, "%s  %s", scanTypes[t].name, result.scanned ? "not available" : "not scanned yet");
    }
  }

}
