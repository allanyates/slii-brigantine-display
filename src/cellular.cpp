// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "cellular.h"
#include <HTTPClient.h>
#include <Preferences.h>
#include <secrets.h>
#include "memory.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PEPLINK_CONNECT_TIMEOUT_MS  3000
#define PEPLINK_REPLY_TIMEOUT_MS    5000
#define PEPLINK_TOKEN_RETRY_MS     60000   // Do not hammer the router after a refused token
#define PEPLINK_SLOW_POLL_MS      300000   // LAN settings and firmware rarely change
#define PEPLINK_NVS_NAMESPACE     "SLII-Pep"


// ####################################################################################################
// Constants
// ####################################################################################################

// API client credentials (created in router's web UI)
// System > Admin Security > API Access > Add Client
const char *peplinkClientId     = SECRET_PEPLINK_CLIENT_ID;
const char *peplinkClientSecret = SECRET_PEPLINK_CLIENT_SECRET;

// The API is plain HTTP, so the secret is only ever sent on these Wi-Fi networks
static const char *const peplinkSsids[] = { SECRET_PEPLINK_SSIDS };


// ####################################################################################################
// Global Variables
// ####################################################################################################

peplinkCtx_t peplinkCtx;
peplinkCtx_t peplinkDisplay;

static peplinkData_t peplinkWork;          // Being filled by the house task
static peplinkData_t peplinkShared;        // Complete copy for the display task
static portMUX_TYPE  peplinkMux = portMUX_INITIALIZER_UNLOCKED;

static uint32_t peplinkTokenFailedMillis;
static uint32_t peplinkSlowPollMillis;
static bool     peplinkSystemUnsupported;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

bool peplink_request_token(void);


// ####################################################################################################
// Data hand-over and history
// ####################################################################################################

static void peplink_publish(void) {

  portENTER_CRITICAL(&peplinkMux);
  peplinkShared = peplinkWork;
  portEXIT_CRITICAL(&peplinkMux);

}


void peplink_snapshot(peplinkData_t &copy) {

  portENTER_CRITICAL(&peplinkMux);
  copy = peplinkShared;
  portEXIT_CRITICAL(&peplinkMux);

}


// Only the end of the previous connection is stored, and only when it changes
static void peplink_history_save(void) {

  Preferences pref;

  if (pref.begin(PEPLINK_NVS_NAMESPACE, false)) {
    pref.putUInt("cellEnd",   peplinkWork.cellular.lastEnd);
    pref.putUInt("routerEnd", peplinkWork.router.lastEnd);
    pref.end();
  }

}


static void peplink_history_update(linkHistory_t &history, const bool up, const uint32_t uptime) {

  uint32_t now = deviceDttm.dttmValid ? (uint32_t)rtcEsp.getEpoch() : 0;

  if (peplink_link_update(history, up, now, uptime)) {
    peplink_history_save();
  }

}


// ####################################################################################################
// Configure
// ####################################################################################################

void cellular_configure(void) {

  Preferences pref;

  peplinkCtx.tokenValid = false;
  peplinkCtx.active     = false;

  peplink_data_clear_system(peplinkWork);
  if (pref.begin(PEPLINK_NVS_NAMESPACE, true)) {
    peplinkWork.cellular.lastEnd = pref.getUInt("cellEnd", 0);
    peplinkWork.router.lastEnd   = pref.getUInt("routerEnd", 0);
    pref.end();
  }
  peplink_publish();

}


// ####################################################################################################
// Requests
// ####################################################################################################

static bool peplink_on_router_network(void) {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }
  String ssid = WiFi.SSID();
  for (uint8_t i = 0; i < sizeof(peplinkSsids) / sizeof(peplinkSsids[0]); i++) {
    if (ssid == peplinkSsids[i]) {
      return true;
    }
  }
  return false;

}


static String peplink_url(const char *call) {

  return "http://" + WiFi.gatewayIP().toString() + "/api/" + call;

}


typedef enum { PEPLINK_OK, PEPLINK_API_ERROR, PEPLINK_NO_REPLY } peplinkResult_t;

// GET one API call into doc
static peplinkResult_t peplink_get(const char *call, JsonDocument &doc) {

  char       logBuf[LOG_BUF_LEN];
  WiFiClient client;            // Declared first, so it is destroyed after http
  HTTPClient http;

  if (!peplinkCtx.tokenValid) {
    return PEPLINK_NO_REPLY;
  }

  http.setConnectTimeout(PEPLINK_CONNECT_TIMEOUT_MS);
  http.setTimeout(PEPLINK_REPLY_TIMEOUT_MS);

  // Do not log this URL: it carries the token
  if (!http.begin(client, peplink_url(call) + "?accessToken=" + peplinkCtx.token)) {
    return PEPLINK_NO_REPLY;
  }

  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    if ((httpCode == HTTP_CODE_UNAUTHORIZED) || (httpCode == HTTP_CODE_FORBIDDEN)) {
      peplinkCtx.tokenValid = false;
    }
    snprintf(logBuf, sizeof(logBuf), "Peplink %s failed: %d (%s)", call, httpCode, http.errorToString(httpCode).c_str());
    message_log(WARN, logBuf);
    http.end();
    return (httpCode < 0) ? PEPLINK_NO_REPLY : PEPLINK_API_ERROR;
  }

  DeserializationError error = deserializeJson(doc, http.getString());
  http.end();

  if (error) {
    snprintf(logBuf, sizeof(logBuf), "Peplink %s JSON parse failed: %s", call, error.c_str());
    message_log(WARN, logBuf);
    return PEPLINK_API_ERROR;
  }

  if (!strcmp(doc["stat"] | "ok", "fail")) {
    int code = doc["code"] | 0;
    if (code == 401) {
      peplinkCtx.tokenValid = false;   // Get a new one next time
    }
    snprintf(logBuf, sizeof(logBuf), "Peplink %s error %d: %s", call, code, doc["message"] | "unknown");
    message_log(WARN, logBuf);
    return PEPLINK_API_ERROR;
  }

  return PEPLINK_OK;

}


// ####################################################################################################
// Each group of data
// ####################################################################################################

static bool peplink_read_wan(void) {

  JsonDocument doc(&psramJsonAllocator);
  uint32_t     uptime = 0;

  peplinkResult_t result = peplink_get("status.wan.connection", doc);

  if (result != PEPLINK_OK) {
    peplinkWork.wanValid = false;
    return result != PEPLINK_NO_REPLY;
  }

  if (peplink_parse_wan(doc["response"], peplinkWork, uptime)) {
    peplink_history_update(peplinkWork.cellular, peplinkWork.wanConnected, uptime);
  }
  return true;

}


static void peplink_read_clients(void) {

  JsonDocument doc(&psramJsonAllocator);

  if (peplink_get("status.client", doc) == PEPLINK_OK) {
    peplink_parse_clients(doc["response"], peplinkWork);
  }
  else {
    peplinkWork.clientsValid = false;
  }

}


static void peplink_read_system(void) {

  JsonDocument doc(&psramJsonAllocator);

  peplinkResult_t result = peplink_get("status.system.info", doc);

  if (result == PEPLINK_OK) {
    peplink_parse_system(doc["response"], peplinkWork);
  }
  else if ((result == PEPLINK_API_ERROR) && peplinkCtx.tokenValid) {
    peplinkSystemUnsupported = true;      // Undocumented call: stop asking if this router refuses it
    peplink_data_clear_system(peplinkWork);
  }

}


static void peplink_read_lan_and_firmware(void) {

  {
    JsonDocument doc(&psramJsonAllocator);
    if (peplink_get("status.lan.profile", doc) == PEPLINK_OK) {
      peplink_parse_lan(doc["response"], peplinkWork);
    }
  }
  {
    JsonDocument doc(&psramJsonAllocator);
    if (peplink_get("info.firmware", doc) == PEPLINK_OK) {
      peplink_parse_firmware(doc["response"], peplinkWork);
    }
  }

}


// ####################################################################################################
// Get Peplink status. Runs in the house task on the clock master.
// ####################################################################################################

static void peplink_router_down(void) {

  peplinkCtx.active        = false;
  peplinkWork.apiUp        = false;
  peplinkWork.wanValid     = false;
  peplinkWork.lanValid     = false;
  peplinkWork.clientsValid = false;
  peplink_history_update(peplinkWork.router, false, 0);
  peplink_publish();

}


void peplink_read(void) {

  char logBuf[LOG_BUF_LEN];

  if (!peplink_on_router_network()) {
    peplinkCtx.tokenValid = false;
    peplink_router_down();
    return;
  }

  // First time or expired token
  if (!peplinkCtx.tokenValid || ((int32_t)(millis() - peplinkCtx.tokenExpiresMillis) >= 0)) {
    if (peplinkTokenFailedMillis && ((millis() - peplinkTokenFailedMillis) < PEPLINK_TOKEN_RETRY_MS)) {
      return;
    }
    if (!peplink_request_token()) {
      peplinkTokenFailedMillis = millis() | 1;
      snprintf(logBuf, sizeof(logBuf), "Peplink failed to fetch a token, next attempt in %ds", PEPLINK_TOKEN_RETRY_MS / 1000);
      message_log(WARN, logBuf);
      peplink_router_down();
      return;
    }
    peplinkTokenFailedMillis = 0;
    message_log(INFO, "Peplink token successfully obtained");
    peplinkSlowPollMillis    = 0;          // Refresh everything on a new session
  }

  if (!peplink_read_wan()) {               // No reply: do not wait on every other call
    peplink_router_down();
    return;
  }

  peplink_read_clients();
  peplink_read_system();

  if (!peplinkSlowPollMillis || ((millis() - peplinkSlowPollMillis) >= PEPLINK_SLOW_POLL_MS)) {
    peplinkSlowPollMillis = millis() | 1;
    peplink_read_lan_and_firmware();
  }

  peplinkCtx.active = true;
  peplinkWork.apiUp = true;
  peplink_history_update(peplinkWork.router, true, 0);
  peplink_publish();

}


// ####################################################################################################
// Get Peplink Token
// ####################################################################################################

bool peplink_request_token(void) {

  char                 logBuf[LOG_BUF_LEN];
  String               url = peplink_url("auth.token.grant");
  String               postData;
  int                  httpCode;
  bool                 success = false;
  JsonDocument         doc(&psramJsonAllocator);
  DeserializationError error;
  uint32_t             expiresIn;
  WiFiClient           client;   // Declared first, so it is destroyed after http
  HTTPClient           http;


  http.setConnectTimeout(PEPLINK_CONNECT_TIMEOUT_MS);
  http.setTimeout(PEPLINK_REPLY_TIMEOUT_MS);

  if (!http.begin(client, url)) {
    message_log(WARN, "Peplink failed to initialise token request");
    return false;
  }

  snprintf(logBuf, sizeof(logBuf), "Peplink token request URL: %s", url.c_str());
  message_log(INFO, logBuf);

  http.setReuse(false);
  http.addHeader("Content-Type", "application/json");

  postData = String("{\"clientId\":\"") + peplinkClientId + "\",\"clientSecret\":\"" + peplinkClientSecret + "\"}";

  httpCode = http.POST(postData);

  if (httpCode == HTTP_CODE_OK) {

    error = deserializeJson(doc, http.getString());

    if (!error && (doc["stat"] == "ok")) {
      peplinkCtx.token      = doc["response"]["accessToken"] | "";
      // expiresIn is in seconds; refresh 60s early for safety
      expiresIn             = doc["response"]["expiresIn"] | 7200;
      peplinkCtx.tokenExpiresMillis = millis() + (expiresIn - 60) * 1000UL;
      peplinkCtx.tokenValid = true;
      success = true;
    }
    else {
      snprintf(logBuf, sizeof(logBuf), "Peplink token refused: %d %s",
               doc["code"] | 0, doc["message"] | "unreadable reply");
      message_log(WARN, logBuf);
    }

  }
  else {
    snprintf(logBuf, sizeof(logBuf), "Peplink token request failed: %d (%s)",
             httpCode, http.errorToString(httpCode).c_str());
    message_log(WARN, logBuf);
  }

  if (!success) {
    peplinkCtx.tokenValid = false;
  }

  http.end();
  return success;

}


// ####################################################################################################
// Peplink API Response - /api/auth.client
// ####################################################################################################

/*

C:\Users\ayates>curl -k -b cookies.txt -H "Content-Type: application/json" -X POST -d "{\"action\":\"add\",\"name\":\"clock\",\"scope\":\"api.read-only\"}"  https://192.168.50.1/api/auth.client
{
  "stat": "ok",
  "response": {
    "name": "clock",
    "clientId": "xxx",
    "clientSecret": "xxx",
    "confidential": false,
    "createTimestamp": 1777651561,
    "scope": "api.read-only"
  }
}

*/


// ####################################################################################################
// Peplink API Response - /api/auth.token.grant
// ####################################################################################################

/*
curl -k -b cookies.txt -H "Content-Type: application/json" -X POST -d "{\"clientId\":\"xxx\�,\"clientSecret\":\"xxx\�}"  https://192.168.50.1/api/auth.token.grant

curl -k -H "Content-Type: application/json" -X POST -d "{\"clientId\":\"xxx\",\"clientSecret\":\"xxx\"}"  https://192.168.50.1/api/auth.token.grant
{
  "stat": "ok",
  "response": {
    "accessToken": "xxx",
    "authorizationType": 3,
    "scope": "api.read-only",
    "expiresIn": 172800
  }
}

*/


// ####################################################################################################
// Peplink API Response - /api/status.wan.connection
// ####################################################################################################

/*

curl -k -H "Content-Type: application/json" -X GET https://192.168.50.1/api/status.wan.connection?accessToken=xxx


C:\Users\ayates>curl -k -H "Content-Type: application/json" -X GET https://192.168.50.1/api/status.wan.connection?accessToken=xxx
{
  "stat": "ok",
  "response": {
    "1": {
      "name": "WAN",
      "enable": false,
      "asLan": true,
      "locked": false,
      "managementOnly": false,
      "statusLed": "gray",
      "message": "Disabled",
      "uptime": 0,
      "type": "ethernet",
      "virtualType": "ethernet",
      "virtual": false,
      "portId": 1
    },
    "2": {
      "name": "Cellular",
      "enable": true,
      "locked": false,
      "managementOnly": false,
      "ip": "100.82.176.223",
      "statusLed": "green",
      "message": "Connected to Bell Mobility",
      "uptime": 99369,
      "type": "cellular",
      "virtualType": "cellular",
      "virtual": false,
      "priority": 1,
      "cellular": {
        "network": "LTE",
        "mobileType": "LTE",
        "modulePowerOn": true,
        "sim": {
          "1": {
            "active": true,
            "simCardDetected": true,
            "imsi": "xxx",
            "iccid": "xxx",
            "mtn": "xxx",
            "autoApn": false,
            "apn": "connect",
            "bandwidthAllowanceMonitor": {
              "enable": false,
              "hasSmtp": false
            }
          },
          "2": {
            "active": false,
            "simCardDetected": false,
            "autoApn": true,
            "bandwidthAllowanceMonitor": {
              "enable": false,
              "hasSmtp": false
            }
          },
          "order": [
            1,
            2
          ]
        },
        "speedfusionConnect5gLte": {
          "active": false,
          "iccid": "xxx"
        },
        "roamingStatus": {
          "code": 1,
          "message": "home"
        },
        "carrier": {
          "name": "Bell Mobility",
          "country": "Canada"
        },
        "carrierAggregation": false,
        "signalLevel": 5,
        "rat": [
          {
            "name": "",
            "band": [
              {
                "name": "LTE Band 2 (1900 MHz)",
                "channel": 900,
                "pci": 0,
                "signal": {
                  "rssi": -64,
                  "sinr": 6.0,
                  "rsrp": -94,
                  "rsrq": -12.0
                }
              }
            ]
          }
        ],
        "imei": "xxx",
        "meid": {
          "hex": "",
          "dec": ""
        },
        "esn": "",
        "eid": "xxx",
        "networkMode": "Auto (T-Mobile)",
        "dataTechnology": "LTE",
        "mcc": "302",
        "mnc": "610",
        "cellTower": {
          "cellId": xxx,
          "cellPlmn": 302610,
          "cellUtranId": xxx,
          "tac": 56009
        },
        "manufacturer": "Telit",
        "model": "LE910C4-NF",
        "firmware": "M0F.660010",
        "hardwareRevision": "1.30"
      },
      "portId": 2,
      "dns": [
        "161.216.147.1",
        "161.216.139.9"
      ],
      "mask": 31,
      "gateway": "100.82.176.222",
      "bandwidthAllowanceMonitor": {
        "enable": false,
        "hasSmtp": false
      },
      "method": "dhcp",
      "routingMode": "NAT",
      "mtu": 1428
    },
    "3": {
      "name": "Wi-Fi WAN on 2.4 GHz",
      "enable": false,
      "locked": false,
      "managementOnly": false,
      "statusLed": "gray",
      "message": "Disabled",
      "uptime": 0,
      "type": "wifi",
      "virtualType": "wifi",
      "virtual": false,
      "portId": 3,
      "bandwidthAllowanceMonitor": {
        "enable": false,
        "hasSmtp": false
      },
      "method": "unknown",
      "routingMode": "NAT",
      "mtu": 1500
    },
    "4": {
      "name": "Wi-Fi WAN on 5 GHz",
      "enable": false,
      "locked": false,
      "managementOnly": false,
      "statusLed": "gray",
      "message": "Disabled",
      "uptime": 0,
      "type": "wifi",
      "virtualType": "wifi",
      "virtual": false,
      "portId": 4,
      "bandwidthAllowanceMonitor": {
        "enable": false,
        "hasSmtp": false
      },
      "method": "unknown",
      "routingMode": "NAT",
      "mtu": 1500
    },
    "5": {
      "name": "VLAN WAN 1",
      "enable": false,
      "locked": false,
      "managementOnly": false,
      "statusLed": "gray",
      "message": "Disabled",
      "uptime": 0,
      "type": "wovlan",
      "virtualType": "wovlan",
      "virtual": false,
      "portId": 5,
      "bandwidthAllowanceMonitor": {
        "enable": false,
        "hasSmtp": false
      },
      "method": "dhcp",
      "routingMode": "NAT"
    },
    "order": [
      1,
      2,
      3,
      4,
      5
    ],
    "timestamp": 1777652192,
    "reportTimestamp": 1777652192,
    "supportGatewayProxy": true
  }
}

*/


// ####################################################################################################
// Peplink API Response - /api/info.firmware
// ####################################################################################################

/*

> curl -b cookies.txt http://192.168.1.1/api/info.firmware
{
 "stat": "ok",
 "response": {
   "1": {
     "version": "7.0.3 build 2765",
     "bootable": true,
     "inUse": false
   },
   "2": {
     "version": "7.1.0 build 2860",
     "bootable": true,
     "inUse": true
   },
   "order": [
   1,
   2
   ]
 }
}

*/


// ####################################################################################################
// Peplink API Response - /api/status.system.info
// ####################################################################################################

/*

curl http://192.168.50.1/api/status.system.info?accessToken=xxx   (abridged)
{
  "stat": "ok",
  "response": {
    "device": {
      "serialNumber": "xxxx-xxxx-xxxx",
      "name": "St-Lawrence-II",
      "model": "Peplink MAX BR1 Mini",
      "productCode": "MAX-BR1-MINI-LTE-US-T-PRM",
      "hardwareRevision": "3",
      "firmwareVersion": "8.6.1 build 5517",
      "company": "Peplink"
    },
    "cpuLoad": {
      "string": "5.94%",
      "percentage": 5.9375
    },
    "uptime": {
      "string": "0 day 19 hour 21 minute",
      "second": 69693
    },
    "macInfo": [
      {
        "interfaceType": "lan",
        "name": "LAN",
        "mac": "00:00:00:00:00:00"
      },
      {
        "interfaceType": "wan",
        "name": "WAN",
        "mac": "00:00:00:00:00:01",
        "connId": 1
      },
      {
        "interfaceType": "pepvpn",
        "mac": "00:00:00:00:00:02"
      }
    ],
    "subscription": {
      "mode": "",
      "speedfusionConnect5gLte": {
        "expiryDate": "Oct 13, 2027",
        "quota": 20714708
      },
      "carePlan": {
        "name": "PrimeCare",
        "active": true,
        "expiry": 1856131200
      }
    }
  }
}

*/


// ####################################################################################################
// Peplink API Response - /api/status.system.info
// ####################################################################################################

/*

C:\Users\ayates>curl -H "Content-Type: application/json" -X GET http://192.168.50.1/api/status.lan.profile?accessToken=xxx
{
  "stat": "ok",
  "response": {
    "0": {
      "ip": "192.168.50.1",
      "mask": 24
    },
    "order": [
      0
    ]
  }
}

*/


// ####################################################################################################
// Peplink API Response - /api/status.system.info
// ####################################################################################################

/*

C:\Users\ayates>curl -H "Content-Type: application/json" -X GET http://192.168.50.1/api/status.client?accessToken=xxx
{
  "stat": "ok",
  "response": {
    "list": [
      {
        "ip": "192.168.50.10",
        "connectionType": "ethernet",
        "lease": {
          "expiresIn": 85550,
          "type": "dhcp"
        },
        "clientType": "11",
        "name": "GL3XJG3",
        "mac": "B4:45:06:25:AC:19",
        "active": true
      },
      {
        "ip": "192.168.50.236",
        "connectionType": "wireless",
        "lease": {
          "expiresIn": 75035,
          "type": "dhcp"
        },
        "clientType": "20",
        "name": "display-engine-room",
        "mac": "D8:BC:38:D4:2A:94",
        "active": true,
        "bssid": "10:56:CA:A6:0A:A8",
        "essid": "St Lawrence II Private"
      },
      {
        "ip": "192.168.50.238",
        "connectionType": "ethernet",
        "lease": {
          "expiresIn": 82858,
          "type": "dhcp"
        },
        "clientType": "20",
        "name": "ccgx",
        "mac": "0C:B2:B7:82:3A:3D",
        "active": true
      }
    ]
  }
}

*/