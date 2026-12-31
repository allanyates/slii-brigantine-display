// Peplink data, reply parsing and connection history.
// Uses only ArduinoJson, so it can be tested on a PC against captured replies.
#ifndef DISPLAY_PEPLINK_DATA_H
#define DISPLAY_PEPLINK_DATA_H

#include <ArduinoJson.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define PEPLINK_MAX_CLIENTS   7      // Rows available on the LAN tab

// One connection over time (to the cellular network, or to the router)
typedef struct {
  bool     up;
  uint32_t since;          // GMT this connection started, 0 = not connected
  uint32_t lastSeenUp;     // GMT of the latest poll that saw it connected
  uint32_t lastEnd;        // GMT the previous connection ended, 0 = none seen
} linkHistory_t;

typedef struct {
  char name[24];
  char ip[16];
  bool wireless;
} peplinkClient_t;

typedef struct {
  // WAN tab
  bool    wanValid;
  bool    wanConnected;
  char    wanStatus[48];          // "Connected to Bell Mobility"
  char    wanIp[16];
  char    carrierName[32];
  char    carrierCountry[32];
  char    network[16];            // "LTE"
  int     signalLevel;
  bool    signalValid;
  int     rssi;
  int     rsrp;
  float   sinr;
  float   rsrq;
  // LAN tab
  bool    lanValid;
  char    lanIp[16];
  char    lanMask[16];
  bool    clientsValid;
  uint8_t clientCount;            // Active clients, which may exceed the list
  peplinkClient_t client[PEPLINK_MAX_CLIENTS];
  // System tab
  bool    apiUp;
  char    model[32];
  char    routerName[32];
  char    hardwareRev[8];
  char    serial[20];
  char    firmware[32];
  char    lanMac[18];
  char    wanMac[18];
  uint32_t uptimeSeconds;         // 0 = not reported
  float   cpuPercent;             // -1 = not reported
  char    esimExpiry[16];         // "Oct 13, 2027"
  float   esimLeftGb;             // -1 = not reported
  uint32_t careExpiry;            // GMT, 0 = not reported
  bool    careActive;

  linkHistory_t cellular;
  linkHistory_t router;
} peplinkData_t;


inline void peplink_copy(char *to, size_t size, const char *from) {
  snprintf(to, size, "%s", from ? from : "");
}


inline void peplink_data_clear_system(peplinkData_t &d) {
  d.model[0] = d.routerName[0] = d.hardwareRev[0] = d.serial[0] = 0;
  d.lanMac[0] = d.wanMac[0] = d.esimExpiry[0] = 0;
  d.uptimeSeconds = 0;
  d.cpuPercent    = -1;
  d.esimLeftGb    = -1;
  d.careExpiry    = 0;
  d.careActive    = false;
}


// now = 0 means the clock is not set. uptime = seconds connected, if the router says.
// Returns true when lastEnd changed (worth saving).
inline bool peplink_link_update(linkHistory_t &h, const bool up, const uint32_t now, const uint32_t uptime) {

  const uint32_t before = h.lastEnd;

  if (now) {
    if (up) {
      const uint32_t start = (uptime && (uptime < now)) ? (now - uptime) : ((h.up && h.since) ? h.since : now);
      // A later start than before means it dropped and came back between two polls
      const bool restarted = h.up && h.since && (start > (h.since + 60));
      if (restarted) {
        h.lastEnd = h.lastSeenUp;
      }
      if (!h.up || !h.since || restarted) {
        h.since = start;                  // Otherwise keep it, so it does not jitter
      }
      h.lastSeenUp = now;
    }
    else {
      if (h.up && h.lastSeenUp) {
        h.lastEnd = h.lastSeenUp;
      }
      h.since = 0;
    }
  }
  h.up = up;
  return h.lastEnd != before;

}


// status.wan.connection -> "response"
inline bool peplink_parse_wan(JsonObjectConst response, peplinkData_t &d, uint32_t &uptime) {

  JsonObjectConst chosen;

  for (JsonVariantConst id : response["order"].as<JsonArrayConst>()) {
    char key[12];
    snprintf(key, sizeof(key), "%d", id.as<int>());
    JsonObjectConst wan = response[key];
    if (wan.isNull() || strcmp(wan["type"] | "", "cellular")) {
      continue;
    }
    bool green = !strcmp(wan["statusLed"] | "", "green");
    if (chosen.isNull() || green) {       // Prefer a connected modem if there are two
      chosen = wan;
      if (green) {
        break;
      }
    }
  }

  d.wanValid = !chosen.isNull();
  if (!d.wanValid) {
    return false;
  }

  JsonObjectConst cellular = chosen["cellular"];
  JsonObjectConst signal   = cellular["rat"][0]["band"][0]["signal"];

  uptime         = chosen["uptime"] | 0UL;
  d.wanConnected = !strcmp(chosen["statusLed"] | "", "green");
  peplink_copy(d.wanStatus,      sizeof(d.wanStatus),      chosen["message"] | "");
  peplink_copy(d.wanIp,          sizeof(d.wanIp),          chosen["ip"] | "");
  peplink_copy(d.carrierName,    sizeof(d.carrierName),    cellular["carrier"]["name"] | "");
  peplink_copy(d.carrierCountry, sizeof(d.carrierCountry), cellular["carrier"]["country"] | "");
  peplink_copy(d.network,        sizeof(d.network),        cellular["mobileType"] | "");
  d.signalLevel = cellular["signalLevel"] | 0;
  d.signalValid = !signal.isNull();
  d.rssi        = signal["rssi"] | 0;
  d.rsrp        = signal["rsrp"] | 0;
  d.sinr        = signal["sinr"] | 0.0f;
  d.rsrq        = signal["rsrq"] | 0.0f;
  return true;

}


// status.lan.profile -> "response"
inline void peplink_parse_lan(JsonObjectConst response, peplinkData_t &d) {

  char key[12];
  snprintf(key, sizeof(key), "%d", response["order"][0] | 0);
  JsonObjectConst lan = response[key];

  d.lanValid = !lan.isNull();
  if (!d.lanValid) {
    return;
  }

  peplink_copy(d.lanIp, sizeof(d.lanIp), lan["ip"] | "");
  int      bits = lan["mask"] | 0;                       // Prefix length
  uint32_t mask = ((bits > 0) && (bits <= 32)) ? (0xFFFFFFFFu << (32 - bits)) : 0;
  snprintf(d.lanMask, sizeof(d.lanMask), "%u.%u.%u.%u", (unsigned)(mask >> 24), (unsigned)((mask >> 16) & 255),
           (unsigned)((mask >> 8) & 255), (unsigned)(mask & 255));

}


// status.client -> "response". Only active clients are listed, ordered by IP address.
inline void peplink_parse_clients(JsonObjectConst response, peplinkData_t &d) {

  d.clientCount  = 0;
  d.clientsValid = response["list"].is<JsonArrayConst>();
  memset(d.client, 0, sizeof(d.client));

  uint32_t order[PEPLINK_MAX_CLIENTS];
  uint8_t  stored = 0;

  for (JsonObjectConst c : response["list"].as<JsonArrayConst>()) {
    if (!(c["active"] | true)) {
      continue;
    }
    d.clientCount++;

    unsigned a = 0, b = 0, e = 0, f = 0;
    sscanf(c["ip"] | "", "%u.%u.%u.%u", &a, &b, &e, &f);
    uint32_t value = (a << 24) | (b << 16) | (e << 8) | f;

    uint8_t at = 0;
    while ((at < stored) && (order[at] <= value)) {
      at++;
    }
    if (at >= PEPLINK_MAX_CLIENTS) {
      continue;
    }
    if (stored == PEPLINK_MAX_CLIENTS) {
      stored--;
    }
    memmove(&order[at + 1],    &order[at],    (stored - at) * sizeof(order[0]));
    memmove(&d.client[at + 1], &d.client[at], (stored - at) * sizeof(d.client[0]));
    order[at] = value;
    peplink_copy(d.client[at].name, sizeof(d.client[at].name), c["name"] | (c["mac"] | "unknown"));
    peplink_copy(d.client[at].ip,   sizeof(d.client[at].ip),   c["ip"] | "");
    d.client[at].wireless = !strcmp(c["connectionType"] | "", "wireless");
    stored++;
  }

}


// status.system.info -> "response" (undocumented by Peplink; matches firmware 8.6.1)
inline void peplink_parse_system(JsonObjectConst response, peplinkData_t &d) {

  JsonObjectConst device = response["device"];
  const char     *model  = device["model"] | "";

  peplink_data_clear_system(d);
  if (!strncmp(model, "Peplink ", 8)) {
    model += 8;                                        // The page is already about a Peplink
  }
  peplink_copy(d.model,       sizeof(d.model),       model);
  peplink_copy(d.routerName,  sizeof(d.routerName),  device["name"] | "");
  peplink_copy(d.hardwareRev, sizeof(d.hardwareRev), device["hardwareRevision"] | "");
  peplink_copy(d.serial,      sizeof(d.serial),      device["serialNumber"] | "");
  if (device["firmwareVersion"].is<const char *>()) {
    peplink_copy(d.firmware, sizeof(d.firmware), device["firmwareVersion"]);
  }

  for (JsonObjectConst mac : response["macInfo"].as<JsonArrayConst>()) {
    const char *type = mac["interfaceType"] | "";
    if (!strcmp(type, "lan") && !d.lanMac[0]) {
      peplink_copy(d.lanMac, sizeof(d.lanMac), mac["mac"] | "");
    }
    else if (!strcmp(type, "wan") && !d.wanMac[0]) {
      peplink_copy(d.wanMac, sizeof(d.wanMac), mac["mac"] | "");
    }
  }

  d.uptimeSeconds = response["uptime"]["second"] | 0UL;
  d.cpuPercent    = response["cpuLoad"]["percentage"] | -1.0f;

  JsonObjectConst subscription = response["subscription"];
  peplink_copy(d.esimExpiry, sizeof(d.esimExpiry), subscription["speedfusionConnect5gLte"]["expiryDate"] | "");
  // "quota" is the data remaining, in KB (matches the router's own "used ... out of" figure)
  JsonVariantConst quota = subscription["speedfusionConnect5gLte"]["quota"];
  if (quota.is<float>()) {
    d.esimLeftGb = quota.as<float>() / (1024.0f * 1024.0f);
  }
  d.careExpiry = subscription["carePlan"]["expiry"] | 0UL;
  d.careActive = subscription["carePlan"]["active"] | false;

}


// info.firmware -> "response": the entry in use
inline void peplink_parse_firmware(JsonObjectConst response, peplinkData_t &d) {

  for (JsonPairConst entry : response) {
    JsonObjectConst image = entry.value().as<JsonObjectConst>();
    if (image["inUse"] | false) {
      peplink_copy(d.firmware, sizeof(d.firmware), image["version"] | "");
    }
  }

}

#endif
