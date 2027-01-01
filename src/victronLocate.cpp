#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <PubSubClient.h>            // https://github.com/knolleary/pubsubclient
#include <ArduinoJson.h>
#include "display.h"
#include "wifiDisplay.h"
#include "victronLocate.h"

#define MQTT_PORT               1883
#define LOCATE_CONNECT_MS        250       // TCP connect, per host
#define LOCATE_SAVED_MS         1000       // Longer for the address that should be there
#define LOCATE_REPLY_MS         2000       // For the broker to publish the serial topic
#define LOCATE_RESCAN_MS      300000       // Between scans that found nothing
#define LOCATE_NVS_SPACE    "victron"
#define LOCATE_NVS_KEY       "ccgxIp"

static volatile uint32_t locateFound;      // Address, 0 if none waiting to be used
static volatile bool     locateRunning;
static volatile uint8_t  locateHost;


uint8_t victron_locate_progress(void) { return locateHost; }


// A CCGX publishes N/<portal id>/system/0/Serial = {"value":"<portal id>"}
static bool locate_is_ccgx(const IPAddress &ip, const uint32_t connectMs) {

  WiFiClient client;
  if (!client.connect(ip, MQTT_PORT, connectMs)) {
    return false;
  }

  bool         matched = false;
  PubSubClient mqtt(client);                 // Uses the connection already open
  mqtt.setSocketTimeout(LOCATE_REPLY_MS / 1000);
  mqtt.setCallback([&matched](char *topic, uint8_t *payload, unsigned int length) {
    JsonDocument doc;
    if (strncmp(topic, "N/", 2) || deserializeJson(doc, (const char *)payload, length)) {
      return;
    }
    const char *serial = doc["value"] | "";
    size_t      len    = strlen(serial);
    matched = len && !strncmp(topic + 2, serial, len) && !strcmp(topic + 2 + len, "/system/0/Serial");
  });

  char id[32];
  snprintf(id, sizeof(id), "brigantine-%08lx", (unsigned long)ESP.getEfuseMac());
  if (mqtt.connect(id) && mqtt.subscribe("N/+/system/0/Serial")) {
    uint32_t start = millis();
    while (!matched && mqtt.loop() && ((millis() - start) < LOCATE_REPLY_MS)) {
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
  mqtt.disconnect();
  client.stop();
  return matched;

}


static uint32_t locate_scan(void) {

  const IPAddress own = WiFi.localIP();
  message_log(INFO, "Searching the network for the Victron CCGX");

  for (uint16_t host = 1; (host <= 254) && (WiFi.status() == WL_CONNECTED); host++) {
    locateHost = host;
    IPAddress ip(own[0], own[1], own[2], host);
    if ((host != own[3]) && locate_is_ccgx(ip, LOCATE_CONNECT_MS)) {
      locateHost = 0;
      return (uint32_t)ip;
    }
  }
  locateHost = 0;
  return 0;

}


static void locate_task(void *parameter) {

  static uint32_t scannedMillis;
  static bool     scanned;
  char            logBuf[LOG_BUF_LEN];
  Preferences     pref;

  uint32_t saved = 0;
  if (pref.begin(LOCATE_NVS_SPACE, true)) {
    saved = pref.getUInt(LOCATE_NVS_KEY, 0);
    pref.end();
  }

  // Two tries, so that one lost packet does not start a scan
  uint32_t found = 0;
  for (uint8_t i = 0; saved && !found && (i < 2); i++) {
    if (locate_is_ccgx(IPAddress(saved), LOCATE_SAVED_MS)) {
      found = saved;
    }
  }

  if (!found && (!scanned || ((millis() - scannedMillis) >= LOCATE_RESCAN_MS))) {
    found         = locate_scan();
    scanned       = true;
    scannedMillis = millis();
    if (!found) {
      message_log(WARN, "No Victron CCGX found on the network");
    }
  }

  if (found) {
    snprintf(logBuf, sizeof(logBuf), "Victron CCGX found at %s", IPAddress(found).toString().c_str());
    message_log(INFO, logBuf);
    if ((found != saved) && pref.begin(LOCATE_NVS_SPACE, false)) {
      pref.putUInt(LOCATE_NVS_KEY, found);
      pref.end();
    }
    locateFound = found;
    wifi_wake();                             // Connect now
  }

  locateRunning = false;
  vTaskDelete(NULL);

}


bool victron_locate(IPAddress *ccgxIpAddr) {

  if (locateFound) {
    *ccgxIpAddr = IPAddress(locateFound);
    locateFound = 0;                         // Checked again after any disconnect
    return true;
  }
  if (!locateRunning) {
    locateRunning = true;
    if (xTaskCreatePinnedToCore(locate_task, "CcgxFind", 6144, NULL, 1, NULL, 1) != pdPASS) {
      locateRunning = false;
    }
  }
  return false;

}
