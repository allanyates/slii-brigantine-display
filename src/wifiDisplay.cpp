// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <secrets.h>
#include <Arduino.h>
#include <Preferences.h>
#include <ESPping.h>             // https://github.com/marian-craciunescu/ESP32Ping
#include "wifiDisplay.h"
#include "display.h"
#include "clock.h"
#include "google.h"
#include "wifiStore.h"
#include <brignet_ota.h>

#define WIFI_NVS_NAMESPACE  "SLII-WiFi"
#define WIFI_NVS_KEY        "saved"
#define WIFI_LINK_CHECK_FAILURES  3          // Failed pings before a slave rejoins


// ####################################################################################################
// Constants
// ####################################################################################################

// Credentials come from PlatformIO/Secrets/secrets.h
static const struct { const char *ssid; const char *pass; } wifiNetworks[] = { SECRET_WIFI_NETWORKS };

const char *softAP_SSID = SECRET_SOFTAP_SSID;
const char *softAP_Pass = SECRET_SOFTAP_PASS;

// Device Location Name
const char* locationHostname[] = {
  "deck-house",      // 0
  "pos-mess",        // 1
  "midship-mess",    // 2
  "captains-cabin",  // 3
  "wardwoom",        // 4
  "engine-room",     // 5
  "six",             // 6
  "seven",           // 7
  "eight",           // 8
  "nine"             // 9
};


// ####################################################################################################
// Global Variables
// ####################################################################################################

char       wifiStaConnectedSsid[WIFI_SSID_MAX_LEN];
char       softAccessPointIP[ACCESS_POINT_IP_MAX_LEN] = "";
char       wifiHostname[DEVICE_NAME_MAX_LEN];
static WiFiMulti        *wifiMulti;                 // Rebuilt whenever the saved list changes
static wifiStore_t       wifiStore;                 // Saved networks (NVS)
static portMUX_TYPE      wifiMux = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t wifiRequestSemaphore;

// Request from the touch screen, carried out by the house task
static struct {
  bool pending;
  bool forget;
  bool useKnownPassword;
  char ssid[WIFI_STORE_SSID_LEN];
  char pass[WIFI_STORE_PASS_LEN];
} wifiRequest;

static volatile wifiJoinState_t wifiJoinStateNow = WIFI_JOIN_IDLE;
static volatile uint8_t         wifiDisconnectReason;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void wifi_event_process(const WiFiEvent_t event,const WiFiEventInfo_t info);

String get_wifi_disconnect_reason(const uint8_t reason);


// ####################################################################################################
// Saved networks
// ####################################################################################################

static const char *wifi_secret_password(const char *ssid) {

  for (uint8_t i = 0; i < sizeof(wifiNetworks) / sizeof(wifiNetworks[0]); i++) {
    if (!strcmp(wifiNetworks[i].ssid, ssid)) {
      return wifiNetworks[i].pass;
    }
  }
  return NULL;

}


static void wifi_store_load(void) {

  Preferences pref;

  wifi_store_clear(wifiStore);
  if (pref.begin(WIFI_NVS_NAMESPACE, true)) {
    if ((pref.getBytesLength(WIFI_NVS_KEY) != sizeof(wifiStore)) ||
        (pref.getBytes(WIFI_NVS_KEY, &wifiStore, sizeof(wifiStore)) != sizeof(wifiStore)) ||
        !wifi_store_valid(wifiStore)) {
      wifi_store_clear(wifiStore);
    }
    pref.end();
  }

}


static void wifi_store_save(void) {

  Preferences pref;

  if (!pref.begin(WIFI_NVS_NAMESPACE, false) ||
      (pref.putBytes(WIFI_NVS_KEY, &wifiStore, sizeof(wifiStore)) != sizeof(wifiStore))) {
    message_log(ERROR, "Failed to save Wi-Fi networks to NVS");
  }
  pref.end();

}


wifiKnown_t wifi_network_known(const char *ssid) {

  portENTER_CRITICAL(&wifiMux);
  bool saved = (wifi_store_find(wifiStore, ssid) >= 0);
  portEXIT_CRITICAL(&wifiMux);

  if (saved) {
    return WIFI_KNOWN_SAVED;
  }
  return wifi_secret_password(ssid) ? WIFI_KNOWN_SECRET : WIFI_KNOWN_NONE;

}


// Candidates for "connect to the strongest". A saved password overrides the one in secrets.h
static void wifi_multi_build(void) {

  delete wifiMulti;
  wifiMulti = new WiFiMulti();

  for (uint8_t i = 0; i < wifiStore.count; i++) {
    wifiMulti->addAP(wifiStore.net[i].ssid, wifiStore.net[i].pass);
  }
  for (uint8_t i = 0; i < sizeof(wifiNetworks) / sizeof(wifiNetworks[0]); i++) {
    if (wifi_store_find(wifiStore, wifiNetworks[i].ssid) < 0) {
      if (!wifiMulti->addAP(wifiNetworks[i].ssid, wifiNetworks[i].pass)) {
        message_log(WARN, "...Failed to add a network from secrets.h");
      }
    }
  }

}


// ####################################################################################################
// Requests from the touch screen
// ####################################################################################################

static bool wifi_request(const char *ssid, const char *pass, const bool forget) {

  if ((clockMode != CLOCK_MASTER) || !wifiRequestSemaphore || wifi_join_busy()) {
    return false;
  }

  portENTER_CRITICAL(&wifiMux);
  memset(&wifiRequest, 0, sizeof(wifiRequest));
  strncpy(wifiRequest.ssid, ssid, sizeof(wifiRequest.ssid) - 1);
  wifiRequest.forget           = forget;
  wifiRequest.useKnownPassword = (pass == NULL);
  if (pass) {
    strncpy(wifiRequest.pass, pass, sizeof(wifiRequest.pass) - 1);
  }
  wifiRequest.pending = true;
  if (!forget) {
    wifiJoinStateNow = WIFI_JOIN_CONNECTING;
  }
  portEXIT_CRITICAL(&wifiMux);

  xSemaphoreGive(wifiRequestSemaphore);       // wake the house task now
  return true;

}


// pass = NULL uses the saved or secrets.h password; "" joins an open network
bool wifi_join_request(const char *ssid, const char *pass) {
  return wifi_request(ssid, pass, false);
}


bool wifi_forget_request(const char *ssid) {
  return wifi_request(ssid, NULL, true);
}


bool wifi_join_busy(void) {
  return wifiJoinStateNow == WIFI_JOIN_CONNECTING;
}


wifiJoinState_t wifi_join_state(void) {
  return wifiJoinStateNow;
}


void wifi_wake(void) {

  if (wifiRequestSemaphore) {
    xSemaphoreGive(wifiRequestSemaphore);
  }

}


// The house task sleeps here, so that a request is acted on immediately
void wifi_wait(const TickType_t ticks) {

  if (wifiRequestSemaphore) {
    xSemaphoreTake(wifiRequestSemaphore, ticks);
  }
  else {
    vTaskDelay(ticks);
  }

}


static void wifi_on_connected(void) {

  char logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Connected WiFi to %s, IP %s",
           WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
  message_log(INFO, logBuf);

  // Development mode determined by Wi-Fi connection to home SSID
  // Development mode determines to which Google sheet activity is logged
  if (!strcmp(WiFi.SSID().c_str(), "Yates")) {
    environment = ENVIRONMENT_DEVELOPMENT;
    message_log(INFO, "WiFi SSID indicates development mode");
  }

  if (clockMode == CLOCK_MASTER) {
    // Trigger NTP update on WiFi connect
    message_log(INFO, "Retrieving current date/time via NTP");
    xSemaphoreGive(ntpSemaphore);
  }

}


static void wifi_process_request(void) {

  char     ssid[WIFI_STORE_SSID_LEN];
  char     pass[WIFI_STORE_PASS_LEN] = "";
  char     logBuf[LOG_BUF_LEN];
  bool     forget;
  bool     useKnown;
  bool     connected = false;
  uint32_t start;

  portENTER_CRITICAL(&wifiMux);
  if (!wifiRequest.pending) {
    portEXIT_CRITICAL(&wifiMux);
    return;
  }
  wifiRequest.pending = false;
  memcpy(ssid, wifiRequest.ssid, sizeof(ssid));
  forget   = wifiRequest.forget;
  useKnown = wifiRequest.useKnownPassword;
  if (!useKnown) {
    memcpy(pass, wifiRequest.pass, sizeof(pass));
  }
  else {
    int i = wifi_store_find(wifiStore, ssid);
    if (i >= 0) {
      memcpy(pass, wifiStore.net[i].pass, sizeof(pass));
    }
  }
  memset(wifiRequest.pass, 0, sizeof(wifiRequest.pass));
  portEXIT_CRITICAL(&wifiMux);

  if (forget) {
    portENTER_CRITICAL(&wifiMux);
    wifi_store_remove(wifiStore, ssid);
    portEXIT_CRITICAL(&wifiMux);
    wifi_store_save();
    wifi_multi_build();
    snprintf(logBuf, sizeof(logBuf), "Forgot WiFi network %s", ssid);
    message_log(INFO, logBuf);
    return;                                   // Stays connected until the link drops
  }

  if (useKnown && !pass[0] && wifi_secret_password(ssid)) {
    strncpy(pass, wifi_secret_password(ssid), sizeof(pass) - 1);
  }

  snprintf(logBuf, sizeof(logBuf), "Joining WiFi network %s", ssid);
  message_log(INFO, logBuf);

  // A connection cannot start while a background scan is running
  start = millis();
  while ((WiFi.scanComplete() == WIFI_SCAN_RUNNING) && ((millis() - start) < WIFI_TIMEOUT_MS)) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }

  WiFi.disconnect(false, false);
  vTaskDelay(pdMS_TO_TICKS(500));
  wifiDisconnectReason = 0;                   // Ignore the event from our own disconnect
  WiFi.begin(ssid, pass[0] ? pass : NULL);

  start = millis();
  while (!connected && ((millis() - start) < WIFI_TIMEOUT_MS)) {
    vTaskDelay(pdMS_TO_TICKS(200));
    connected = (WiFi.status() == WL_CONNECTED) && (WiFi.SSID() == ssid);
  }

  if (connected) {
    // Only store what has been proven to work, and do not copy secrets.h passwords into NVS
    const char *secret = wifi_secret_password(ssid);
    portENTER_CRITICAL(&wifiMux);
    if (secret && !strcmp(secret, pass)) {
      wifi_store_remove(wifiStore, ssid);
    }
    else {
      wifi_store_put(wifiStore, ssid, pass);
    }
    portEXIT_CRITICAL(&wifiMux);
    wifi_store_save();
    wifi_multi_build();
    wifiJoinStateNow = WIFI_JOIN_OK;
    wifi_on_connected();
  }
  else {
    uint8_t reason = wifiDisconnectReason;
    if ((reason == WIFI_REASON_AUTH_FAIL) || (reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT) ||
        (reason == WIFI_REASON_HANDSHAKE_TIMEOUT) || (reason == WIFI_REASON_AUTH_EXPIRE)) {
      wifiJoinStateNow = WIFI_JOIN_BAD_PASSWORD;
    }
    else if (reason == WIFI_REASON_NO_AP_FOUND) {
      wifiJoinStateNow = WIFI_JOIN_NOT_FOUND;
    }
    else {
      wifiJoinStateNow = WIFI_JOIN_FAILED;
    }
    snprintf(logBuf, sizeof(logBuf), "Failed to join %s", ssid);
    message_log(WARN, logBuf);
    WiFi.disconnect(false, false);            // Stop retrying; go back to the known networks
  }

  memset(pass, 0, sizeof(pass));

}


// ####################################################################################################
// Setup WiFi
// ####################################################################################################

void wifi_configure(void) {

  IPAddress SoftAP_IP;
  char      logBuf[LOG_BUF_LEN];
  char      deviceLocationHostname[DEVICE_NAME_MAX_LEN];

  message_log(INFO, "Configuring WiFi...");

  snprintf(wifiHostname, sizeof(wifiHostname), "%s %s", deviceLocationName, WIFI_STA_HOSTNAME_SUFFIX);
  snprintf(logBuf, sizeof(logBuf), "...WiFi station hostname is %s", wifiHostname);
  message_log(INFO, logBuf);

  snprintf(deviceLocationHostname, sizeof(deviceLocationHostname), "display-%s", locationHostname[deviceLocation]);
  WiFi.setHostname(deviceLocationHostname);

  WiFi.onEvent(wifi_event_process);

  if (clockMode == CLOCK_MASTER) {

    // Master needs both station and access point modes
    WiFi.mode(WIFI_AP_STA);

    message_log(INFO, "...Set Wi-Fi mode to AP_STA");

    // Known external networks: saved on the touch screen, plus secrets.h
    wifiRequestSemaphore = xSemaphoreCreateBinary();
    wifi_store_load();
    wifi_multi_build();

    if (!WiFi.softAP(softAP_SSID, softAP_Pass)) {
      message_log(ERROR, "Failed to start soft access point");
    }
    else {
      SoftAP_IP = WiFi.softAPIP();   // only valid once the access point has started
      snprintf(logBuf, sizeof(logBuf), "...Soft access point enabled as IP %s", SoftAP_IP.toString().c_str());
      message_log(INFO, logBuf);
    }

  }
  else {

    // Slave needs station mode only
    WiFi.mode(WIFI_MODE_STA);

    message_log(INFO, "...Set Wi-Fi mode to STA");

    snprintf(logBuf, sizeof(logBuf), "Adding softAP SSID of %s", softAP_SSID);
    message_log(INFO, logBuf);

    // Slave then only connects to the Master
    wifiMulti = new WiFiMulti();
    snprintf(logBuf, sizeof(logBuf), "Adding SSID %s", softAP_SSID);
    if (!wifiMulti->addAP(softAP_SSID, softAP_Pass)) {
      snprintf(logBuf, sizeof(logBuf), "Failed to add softAP SSID of %s", softAP_SSID);
      message_log(INFO, logBuf);
    }

  }

  message_log(INFO, "...Wi-Fi configuration complete");

}


// ####################################################################################################
// Periodically check if WiFi connected, and if not attempt to connect
// ####################################################################################################

void wifi_connect(void) {

  static uint8_t linkFailures = 0;

  wifi_process_request();

  if (!wifiMulti) {
    return;                                   // Not configured yet
  }

  // WL_CONNECTED can be stale: if the Clock Master restarts, a slave may not notice.
  // Ping it (the gateway) each pass and leave the network if it stops answering.
  if (clockMode == CLOCK_MASTER) {
    brigota::confirm();
  }
  else if ((WiFi.status() == WL_CONNECTED) && !brigota::receiving()) {
    if (Ping.ping(WiFi.gatewayIP(), 1)) {
      linkFailures = 0;
      brigota::confirm();
    }
    else if (++linkFailures >= WIFI_LINK_CHECK_FAILURES) {
      message_log(WARN, "Clock Master not responding, rejoining WiFi");
      linkFailures = 0;
      WiFi.disconnect();                    // Rejoined on the next pass
      return;
    }
  }

  if  (WiFi.status() != WL_CONNECTED) {

    linkFailures = 0;

    //message_log(INFO,"Not connected to WiFi");

    if (clockMode == CLOCK_MASTER) {
      message_log(INFO, "Clock master, connecting to public WiFi");
    }
    else {
      message_log(INFO, "Clock slave, connecting to Master Clock WiFi");
    }

    // Connect to strongest network found
    if (wifiMulti->run(WIFI_TIMEOUT_MS) == WL_CONNECTED) {
      wifi_on_connected();
    }
    else {
      message_log(INFO, "Failed to connect WiFi");
    }

  }

}


// ####################################################################################################
// WiFi Event Processor
// ####################################################################################################

void wifi_event_process(const WiFiEvent_t event,const WiFiEventInfo_t info) {

  char      logBuf[LOG_BUF_LEN];
  macAddr_t mac;

  switch (event) {
    case ARDUINO_EVENT_WIFI_READY:
      message_log(INFO, "WiFi Event: WIFI_READY");
      break;

    case ARDUINO_EVENT_WIFI_SCAN_DONE:
      //message_log(INFO,"WiFi Event: WIFI_SCAN_DONE");
      break;

    case ARDUINO_EVENT_WIFI_STA_START:
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: WIFI_STA_START - Setting hostname to %s", wifiHostname);
      message_log(INFO, logBuf);
      break;

    case ARDUINO_EVENT_WIFI_STA_STOP:
      message_log(INFO, "WiFi Event: WIFI_STA_STOP");
      break;

    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: WIFI_STA_CONNECTED - %s", info.wifi_sta_connected.ssid);
      message_log(INFO, logBuf);
      memcpy(wifiStaConnectedSsid, info.wifi_sta_connected.ssid, sizeof(info.wifi_sta_connected.ssid));
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      wifiDisconnectReason = info.wifi_sta_disconnected.reason;
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: STA_DISCONNECTED - %s",
               get_wifi_disconnect_reason(info.wifi_sta_disconnected.reason).c_str());
      message_log(INFO, logBuf);
      break;

    case ARDUINO_EVENT_WIFI_STA_AUTHMODE_CHANGE:
      message_log(INFO, "WiFi Event: STA_AUTHMODE_CHANGE");
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: STA_GOT_IP - Local IP %s", WiFi.localIP().toString().c_str());
      message_log(INFO, logBuf);
      internet_connect_test();
      break;

    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
      message_log(INFO, "WiFi Event: IFI_STA_LOST_IP");
      break;

    case ARDUINO_EVENT_WPS_ER_SUCCESS:
      message_log(INFO, "WiFi Event: WPS_ER_SUCCESS");
      break;

    case ARDUINO_EVENT_WPS_ER_FAILED:
      message_log(INFO, "WiFi Event: WPS_ER_FAILED");
      break;

    case ARDUINO_EVENT_WPS_ER_TIMEOUT:
      message_log(INFO, "WiFi Event: WPS_ER_TIMEOUT");
      break;

    case ARDUINO_EVENT_WPS_ER_PIN:
      message_log(INFO, "WiFi Event: WPS_ER_PIN");
      break;

    case ARDUINO_EVENT_WIFI_AP_START:
      message_log(INFO, "WiFi Event: WIFI_AP_START");
      break;

    case ARDUINO_EVENT_WIFI_AP_STOP:
      message_log(INFO, "WiFi Event: WIFI_AP_STOP");
      break;

    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      memcpy(mac, info.wifi_ap_staconnected.mac, 6);
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: WIFI_AP_STACONNECTED - %02x:%02x:%02x:%02x:%02x:%02x",
               mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
      message_log(INFO, logBuf);
      break;

    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      message_log(INFO, "WiFi Event: WIFI_AP_STADISCONNECTED");
      break;

    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: WIFI_AP_STAIPASSIGNED - %s",
               ((IPAddress)info.wifi_ap_staipassigned.ip.addr).toString().c_str());
      message_log(INFO, logBuf);
      // Slave clock connected, so push out date/time/zone details
      udp_data_dttm_send();
      break;

    case ARDUINO_EVENT_WIFI_AP_PROBEREQRECVED:
      message_log(INFO, "WiFi Event: WIFI_AP_PROBEREQRECVED");
      break;

    case ARDUINO_EVENT_WIFI_AP_GOT_IP6:
      message_log(INFO, "WiFi Event: WIFI_AP_GOT_IP6");
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP6:
      message_log(INFO, "WiFi Event: WIFI_STA_GOT_IP");
      break;

    case ARDUINO_EVENT_ETH_GOT_IP6:
      message_log(INFO, "WiFi Event: Ethernet IPv6 is preferred");
      break;

    case ARDUINO_EVENT_ETH_START:
      message_log(INFO, "WiFi Event: ETH_START");
      break;

    case ARDUINO_EVENT_ETH_STOP:
      message_log(INFO, "WiFi Event: ETH_STOP");
      break;

    case ARDUINO_EVENT_ETH_CONNECTED:
      message_log(INFO, "WiFi Event: ETH_CONNECTED");
      break;

    case ARDUINO_EVENT_ETH_DISCONNECTED:
      message_log(INFO, "WiFi Event: ETH_DISCONNECTED");
      break;

    case ARDUINO_EVENT_ETH_GOT_IP:
      message_log(INFO, "WiFi Event: ETH_GOT_IP");
      break;

    default:
      snprintf(logBuf, sizeof(logBuf), "WiFi Event: Unknown (%u)", (uint8_t)event);
      message_log(INFO, logBuf);
      break;
  }
}


// ####################################################################################################
// Wifi Disconnect Reason
// ####################################################################################################

String get_wifi_disconnect_reason(const uint8_t reason) {

  switch (reason) {
    case WIFI_REASON_UNSPECIFIED:                       return "UNSPECIFIED";
    case WIFI_REASON_AUTH_EXPIRE:                       return "AUTH_EXPIRE";
    case WIFI_REASON_AUTH_LEAVE:                        return "AUTH_LEAVE";
    case WIFI_REASON_ASSOC_TOOMANY:                     return "ASSOC_TOOMANY";
    case WIFI_REASON_CLASS2_FRAME_FROM_NONAUTH_STA:     return "NOT_AUTHED";
    case WIFI_REASON_CLASS3_FRAME_FROM_NONASSOC_STA :   return "NOT_ASSOCED";
    case WIFI_REASON_ASSOC_LEAVE:                       return "ASSOC_LEAVE";
    case WIFI_REASON_ASSOC_NOT_AUTHED:                  return "ASSOC_NOT_AUTHED";
    case WIFI_REASON_MIC_FAILURE:                       return "MIC_FAILURE";
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:            return "4WAY_HANDSHAKE_TIMEOUT";
    case WIFI_REASON_GROUP_KEY_UPDATE_TIMEOUT:          return "GROUP_KEY_UPDATE_TIMEOUT";
    case WIFI_REASON_IE_IN_4WAY_DIFFERS:                return "IE_IN_4WAY_DIFFERS";
    case WIFI_REASON_AKMP_INVALID:                      return "AKMP_INVALID";
    case WIFI_REASON_CIPHER_SUITE_REJECTED:             return "CIPHER_SUITE_REJECTED";
    case WIFI_REASON_BEACON_TIMEOUT:                    return "BEACON_TIMEOUT";
    case WIFI_REASON_NO_AP_FOUND:                       return "NO_AP_FOUND";
    case WIFI_REASON_AUTH_FAIL:                         return "AUTH_FAIL (Wrong Password?)";
    case WIFI_REASON_ASSOC_FAIL:                        return "ASSOC_FAIL";
    case WIFI_REASON_HANDSHAKE_TIMEOUT:                 return "HANDSHAKE_TIMEOUT";
    case WIFI_REASON_CONNECTION_FAIL:                   return "CONNECTION_FAIL";
    case WIFI_REASON_AP_TSF_RESET:                      return "AP_TSF_RESET";
    case WIFI_REASON_ROAMING:                           return "ROAMING";
    case WIFI_REASON_ASSOC_COMEBACK_TIME_TOO_LONG:      return "ASSOC_COMEBACK_TIME_TOO_LONG";
    case WIFI_REASON_SA_QUERY_TIMEOUT:                  return "SA_QUERY_TIMEOUT";
    case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD:     return "NO_AP_FOUND_IN_RSSI_THRESHOLD";
    case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD: return "NO_AP_FOUND_IN_AUTHMODE_THRESHOLD";
    case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY: return "NO_AP_FOUND_W_COMPATIBLE_SECURITY";
    case WIFI_REASON_STA_LEAVING:                       return "STA_LEAVING";                        // 36,

    default:
      return "Unknown";
      
  }

}


// ####################################################################################################
// Test whether we have internet connectivity
// ####################################################################################################

void internet_connect_test (void) {

  IPAddress ipInternetTest (8, 8, 8, 8);

  if (WiFi.status() == WL_CONNECTED) {

    // Ping Google DNS server as a test whether we have internet connectivity
    if (Ping.ping(ipInternetTest)) {
      if (!internetConnected) {
        message_log(INFO, "Internet connectivity established");
      }
      internetConnected = true;
      if (!googleClientConfigured) {
        google_configure();
        googleClientConfigured = true;
      }
    }
    else {
      if (internetConnected) {
        message_log(INFO, "Internet connectivity lost");
      }
      internetConnected      = false;
      googleClientConfigured = false;
    }

  }
}
