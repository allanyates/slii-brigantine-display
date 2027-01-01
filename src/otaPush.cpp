#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <ArduinoJson.h>
#include <MD5Builder.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <brignet_ota.h>
#include <secrets.h>
#include "display.h"
#include "pageReport.h"
#include "otaPush.h"

#ifndef SECRET_OTA_KEY
#define SECRET_OTA_KEY  SECRET_SOFTAP_PASS
#endif
#ifndef SECRET_GITHUB_TOKEN
#define SECRET_GITHUB_TOKEN  ""
#endif

#define RELEASES_URL     "https://api.github.com/repos/allanyates/slii-brigantine-binaries/releases?per_page=10"
#define FIRE_ASSET       "fire_controller.bin"
#define FIRE_KIND        "fire-controller"
#define STATION_ASSET    "fire_station.bin"
#define STATION_KIND     "fire-station"
#define STATION_WAIT_MS  600000
#define OTA_CHUNK        1460
#define OTA_CONFIRM_MS   10000
#define OTA_RESTART_MS   10000       // Let a device go down before asking for it
#define OTA_RETURN_MS    90000       // Then allow this long for it to come back
#define IMAGE_MAX        0x1F0000    // Size of an application slot

typedef enum { JOB_CHECK, JOB_SLAVES, JOB_FIRE, JOB_STATIONS } otaJob_t;

typedef struct {
  char     ip[16];
  char     name[32];
  char     status[48];
  uint16_t colour;
  bool     restarting;              // Sent, not yet seen again
} otaDevice_t;

typedef struct {
  char     tag[24];
  char     url[160];
  char     digest[80];
  uint32_t size;
} release_t;

typedef struct {
  uint32_t       size;
  String         md5;
  const uint8_t *data;              // NULL: this device's own running image
  bool           fire;              // For the fire controller
} source_t;

static const char     imageMarker[] = "BRIG-IMAGE:display";
static otaDevice_t    otaDevice[HOSTINFO_MAX];
static uint8_t        otaDevices;
static release_t      release;
static char           releaseStatus[64];
static char           stationStatus[500];         // From the fire controller, lines split by ';'
static volatile bool  otaBusy;
static otaJob_t       otaJob;
static otaJob_t       armedJob;
static uint32_t       armedMillis;
static bool           armed;


// ---- Slave --------------------------------------------------------------------------------------

static void slave_started(void) {
  message_log(INFO, "Receiving firmware from the Clock Master");
  displayPage = DISPLAY_PAGE_UPDATE;
}


static void slave_finished(const char *result) {
  message_log(INFO, result);
  if (strcmp(result, "OK")) {
    displayPage = DISPLAY_PAGE_MENU;
  }
}


void ota_listener_start(void) {

  const brigota::config_t config = { imageMarker, SECRET_OTA_KEY, NULL, slave_started, slave_finished };
  if (!brigota::listen(config)) {
    message_log(ERROR, "Failed to start the update listener");
  }

}


// ---- GitHub -------------------------------------------------------------------------------------

static void github_headers(HTTPClient &http, const char *accept) {
  http.addHeader("Accept", accept);
  http.addHeader("Authorization", "Bearer " SECRET_GITHUB_TOKEN);
  http.addHeader("X-GitHub-Api-Version", "2022-11-28");
}


// The newest release that carries the fire controller image
static void github_latest(const char *wanted) {

  release = {};
  if (!strlen(SECRET_GITHUB_TOKEN)) {
    snprintf(releaseStatus, sizeof(releaseStatus), "No SECRET_GITHUB_TOKEN in secrets.h");
    return;
  }
  if (!internetConnected) {
    snprintf(releaseStatus, sizeof(releaseStatus), "No internet");
    return;
  }

  NetworkClientSecure tls;
  HTTPClient          http;
  tls.useBuiltinCACertBundle();
  http.setUserAgent("brigantine");
  http.useHTTP10(true);                            // So the reply can be parsed as it arrives
  if (!http.begin(tls, RELEASES_URL)) {
    snprintf(releaseStatus, sizeof(releaseStatus), "Cannot reach GitHub");
    return;
  }
  github_headers(http, "application/vnd.github+json");

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    snprintf(releaseStatus, sizeof(releaseStatus), "GitHub error %d (check token)", code);
  }
  else {
    JsonDocument filter, doc;
    filter[0]["tag_name"]            = true;
    filter[0]["draft"]               = true;
    filter[0]["assets"][0]["name"]   = true;
    filter[0]["assets"][0]["url"]    = true;
    filter[0]["assets"][0]["size"]   = true;
    filter[0]["assets"][0]["digest"] = true;

    if (deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter))) {
      snprintf(releaseStatus, sizeof(releaseStatus), "Bad reply from GitHub");
    }
    else {
      snprintf(releaseStatus, sizeof(releaseStatus), "No release has %s", wanted);
      for (JsonObject item : doc.as<JsonArray>()) {
        if (item["draft"].as<bool>()) {
          continue;
        }
		JsonArray assets = item["assets"];
		for (JsonObject asset : assets) {          if (!release.size && !strcmp(asset["name"] | "", wanted)) {
            snprintf(release.tag,    sizeof(release.tag),    "%s", item["tag_name"] | "");
            snprintf(release.url,    sizeof(release.url),    "%s", asset["url"]     | "");
            snprintf(release.digest, sizeof(release.digest), "%s", asset["digest"]  | "");
            release.size = asset["size"] | 0;
            snprintf(releaseStatus, sizeof(releaseStatus), "Latest release: %s (%lu KB)",
                     release.tag, (unsigned long)(release.size / 1024));
          }
        }
      }
    }
  }
  http.end();

}


// GitHub answers with a redirect to a signed address, which must not be sent the token
static bool github_fetch(uint8_t *data) {

  NetworkClientSecure tls;
  HTTPClient          http;
  const char         *keep[] = { "Location" };
  String              location;

  tls.useBuiltinCACertBundle();
  http.setUserAgent("brigantine");
  if (!http.begin(tls, release.url)) {
    return false;
  }
  github_headers(http, "application/octet-stream");
  http.collectHeaders(keep, 1);
  int code = http.GET();
  if ((code == 301) || (code == 302) || (code == 307)) {
    location = http.header("Location");
    http.end();
    tls.stop();
    if (!http.begin(tls, location)) {
      return false;
    }
    code = http.GET();
  }

  uint32_t received = 0;
  if (code == HTTP_CODE_OK) {
    NetworkClient *stream   = http.getStreamPtr();
    uint32_t       lastData = millis();
    while ((received < release.size) && ((millis() - lastData) < 30000)) {
      int n = stream->available();
      if (n > 0) {
        n = stream->read(data + received, min((uint32_t)n, release.size - received));
        if (n > 0) {
          received += n;
          lastData  = millis();
        }
      }
      else if (!stream->connected()) {
        break;
      }
      else {
        vTaskDelay(1);
      }
    }
  }
  http.end();
  return received == release.size;

}


// Complete, unaltered, and really built for the fire controller
static const char *image_check(const uint8_t *data, const char *kind) {

  if (!strncmp(release.digest, "sha256:", 7)) {
    uint8_t hash[32];
    char    hex[65];
    mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), data, release.size, hash);
    for (uint8_t i = 0; i < 32; i++) {
      snprintf(hex + 2 * i, 3, "%02x", hash[i]);
    }
    if (strcmp(hex, release.digest + 7)) {
      return "Download failed its SHA-256 check";
    }
  }

  // Built at run time, so this firmware does not itself contain the fire controller marker
  char marker[40];
  snprintf(marker, sizeof(marker), "%s%s", "BRIG-IMAGE:", kind);
  if ((data[0] != 0xE9) || !memmem(data, release.size, marker, strlen(marker))) {
    return "Wrong kind of image";
  }
  return NULL;

}


// ---- Sending ------------------------------------------------------------------------------------

static void ota_status(otaDevice_t &device, const uint16_t colour, const char *status) {
  snprintf(device.status, sizeof(device.status), "%s", status);
  device.colour = colour;
}


// Connect and read what the device is running
static bool ota_greet(WiFiClient &client, const char *ip, char *nonce, char *md5, bool &isFire) {

  char tag[8], kind[40] = "";

  if (!client.connect(ip, brigota::PORT, 3000)) {
    return false;
  }
  if (sscanf(brigota::readLine(client).c_str(), "%7s %16s %32s %39s", tag, nonce, md5, kind) < 3) {
    return false;
  }
  isFire = (strstr(kind, FIRE_KIND) != NULL);      // Older slaves send no kind
  return true;

}


// image is NULL when there is nothing to send to this kind of device
static void ota_one(otaDevice_t &device, const source_t &image, const bool send) {

  static uint8_t buffer[OTA_CHUNK];
  WiFiClient     client;
  char           nonce[17], md5[33], text[48];
  bool           isFire;

  ota_status(device, TFT_YELLOW, "connecting");
  if (!ota_greet(client, device.ip, nonce, md5, isFire)) {
    ota_status(device, TFT_DARKGREY, "no updater (old firmware or offline)");
    return;
  }

  if (isFire != image.fire) {                      // Never cross the two kinds of firmware
    snprintf(text, sizeof(text), "%s, running %.8s", isFire ? "fire controller" : "display", md5);
    ota_status(device, TFT_LIGHTGREY, text);
    return;
  }
  if (image.md5 == md5) {
    ota_status(device, TFT_GREEN, "up to date");
    return;
  }
  if (!send) {
    ota_status(device, TFT_ORANGE, "different firmware");
    return;
  }

  client.printf("%lu %s %s\n", (unsigned long)image.size, image.md5.c_str(),
                brigota::sign(SECRET_OTA_KEY, String(nonce) + image.size + image.md5).c_str());
  String reply = brigota::readLine(client);
  if (reply != "GO") {
    ota_status(device, TFT_RED, reply.length() ? reply.c_str() : "no reply");
    return;
  }

  const esp_partition_t *own = esp_ota_get_running_partition();
  for (uint32_t offset = 0; offset < image.size; ) {
    size_t n = min((uint32_t)OTA_CHUNK, image.size - offset);
    if (image.data) {
      memcpy(buffer, image.data + offset, n);
    }
    else if (esp_partition_read(own, offset, buffer, n) != ESP_OK) {
      ota_status(device, TFT_RED, "flash read failed");
      return;
    }
    if (client.write(buffer, n) != n) {
      break;                                       // The reply may say why
    }
    offset += n;
    snprintf(text, sizeof(text), "sending %u%%", (unsigned)((uint64_t)offset * 100 / image.size));
    ota_status(device, TFT_YELLOW, text);
  }

  reply = brigota::readLine(client);
  if (reply == "OK") {
    ota_status(device, TFT_YELLOW, "sent: restarting");
    device.restarting = true;
  }
  else {
    ota_status(device, TFT_RED, reply.length() ? reply.c_str() : "send failed");
  }

}


// Ask each updated device what it is running once it is back
static void ota_verify(const source_t &image) {

  char     nonce[17], md5[33];
  bool     isFire;
  bool     waiting = false;

  for (uint8_t i = 0; i < otaDevices; i++) {
    waiting |= otaDevice[i].restarting;
  }
  if (!waiting) {
    return;
  }
  vTaskDelay(pdMS_TO_TICKS(OTA_RESTART_MS));

  uint32_t start = millis();
  while (waiting && ((millis() - start) < OTA_RETURN_MS)) {
    waiting = false;
    for (uint8_t i = 0; i < otaDevices; i++) {
      otaDevice_t &device = otaDevice[i];
      if (!device.restarting) {
        continue;
      }
      WiFiClient client;
      if (ota_greet(client, device.ip, nonce, md5, isFire)) {
        device.restarting = false;
        if (image.md5 == md5) {
          ota_status(device, TFT_GREEN, "updated");
        }
        else {
          ota_status(device, TFT_RED, "back on old firmware");
        }
      }
      client.stop();
      waiting |= device.restarting;
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }

  for (uint8_t i = 0; i < otaDevices; i++) {
    if (otaDevice[i].restarting) {
      otaDevice[i].restarting = false;
      ota_status(otaDevice[i], TFT_RED, "not back after restart");
    }
  }

}


// One device at a time, so the others keep working
static void ota_send_all(const source_t &image, const bool send) {

  otaDevices = 0;
  for (int8_t i = 0; i <= hostInfoPtr; i++) {
    otaDevice_t &device = otaDevice[otaDevices];
    snprintf(device.ip,   sizeof(device.ip),   "%s", hostInfo[i].ipStr);
    snprintf(device.name, sizeof(device.name), "%s", hostInfo[i].hostName);
    device.restarting = false;
    ota_status(device, TFT_LIGHTGREY, "waiting");
    otaDevices++;
  }
  for (uint8_t i = 0; i < otaDevices; i++) {
    ota_one(otaDevice[i], image, send);
  }
  ota_verify(image);

}


// Give the image to the fire controller, then follow its progress with the stations
static void ota_stations(const source_t &image) {

  static uint8_t buffer[OTA_CHUNK];
  char           nonce[17], md5[33];
  bool           isFire;
  const char    *ip = NULL;

  snprintf(stationStatus, sizeof(stationStatus), "Looking for the fire controller");
  for (int8_t i = 0; (i <= hostInfoPtr) && !ip; i++) {
    WiFiClient client;
    if (ota_greet(client, hostInfo[i].ipStr, nonce, md5, isFire) && isFire) {
      ip = hostInfo[i].ipStr;
    }
  }
  WiFiClient client;
  if (!ip || !ota_greet(client, ip, nonce, md5, isFire) || !isFire) {
    snprintf(stationStatus, sizeof(stationStatus), "Fire controller not found");
    return;
  }

  client.printf("%lu %s %s station\n", (unsigned long)image.size, image.md5.c_str(),
                brigota::sign(SECRET_OTA_KEY, String(nonce) + image.size + image.md5 + "station").c_str());
  String reply = brigota::readLine(client);
  if (reply == "GO") {
    snprintf(stationStatus, sizeof(stationStatus), "Sending to the fire controller");
    for (uint32_t offset = 0; offset < image.size; ) {
      size_t n = min((uint32_t)OTA_CHUNK, image.size - offset);
      memcpy(buffer, image.data + offset, n);
      if (client.write(buffer, n) != n) {
        break;
      }
      offset += n;
    }
    reply = brigota::readLine(client);
  }
  client.stop();
  if (reply != "OK") {
    snprintf(stationStatus, sizeof(stationStatus), "%s", reply.length() ? reply.c_str() : "No reply");
    return;
  }

  uint32_t start = millis();
  while ((millis() - start) < STATION_WAIT_MS) {
    vTaskDelay(pdMS_TO_TICKS(3000));
    WiFiClient poll;
    char       tag[8], kind[40];
    int        at = 0;
    if (!poll.connect(ip, brigota::PORT, 3000)) {
      continue;
    }
    String line = brigota::readLine(poll);
    poll.stop();
    if ((sscanf(line.c_str(), "%7s %16s %32s %39s %n", tag, nonce, md5, kind, &at) >= 4) && at) {
      snprintf(stationStatus, sizeof(stationStatus), "%s", line.c_str() + at);
      if (line.substring(at).startsWith("Done") || line.substring(at).startsWith("Stopped") ||
          line.substring(at).startsWith("Failed")) {
        return;
      }
    }
  }

}


static void ota_fire(const bool stations) {

  github_latest(stations ? STATION_ASSET : FIRE_ASSET);
  if (!release.size) {
    return;
  }
  if (release.size > IMAGE_MAX) {
    snprintf(releaseStatus, sizeof(releaseStatus), "%s is too big", release.tag);
    return;
  }
  uint8_t *data = (uint8_t *)ps_malloc(release.size);
  if (!data) {
    snprintf(releaseStatus, sizeof(releaseStatus), "Not enough PSRAM");
    return;
  }

  snprintf(releaseStatus, sizeof(releaseStatus), "Downloading %s...", release.tag);
  const char *problem = github_fetch(data) ? image_check(data, stations ? STATION_KIND : FIRE_KIND)
                                           : "Download failed";
  if (problem) {
    snprintf(releaseStatus, sizeof(releaseStatus), "%s", problem);
  }
  else {
    MD5Builder md5;
    md5.begin();
    for (uint32_t offset = 0; offset < release.size; offset += 4096) {
      md5.add(data + offset, min((uint32_t)4096, release.size - offset));
    }
    md5.calculate();
    const source_t image = { release.size, md5.toString(), data, true };
    snprintf(releaseStatus, sizeof(releaseStatus), "%s: release %s",
             stations ? "Fire stations" : "Fire controller", release.tag);
    if (stations) {
      ota_stations(image);
    }
    else {
      ota_send_all(image, true);
    }
  }
  free(data);

}


static void ota_master_task(void *parameter) {

  if ((otaJob == JOB_FIRE) || (otaJob == JOB_STATIONS)) {
    ota_fire(otaJob == JOB_STATIONS);
  }
  else {
    const source_t own = { brigota::runningImage().size, brigota::runningImage().md5, NULL, false };
    ota_send_all(own, otaJob == JOB_SLAVES);
    if (otaJob == JOB_CHECK) {
      github_latest(FIRE_ASSET);
    }
  }
  otaBusy = false;
  vTaskDelete(NULL);

}


static void ota_start(const otaJob_t job) {

  if (otaBusy) {
    return;
  }
  otaBusy = true;
  otaJob  = job;
  if (job != JOB_STATIONS) {
    stationStatus[0] = 0;
  }
  if (xTaskCreatePinnedToCore(ota_master_task, "OtaPush", 12288, NULL, 1, NULL, 1) != pdPASS) {
    otaBusy = false;
  }

}


static bool ota_is_armed(void) {
  return armed && ((millis() - armedMillis) < OTA_CONFIRM_MS);
}


static void ota_press(const otaJob_t job) {

  if (ota_is_armed() && (armedJob == job)) {
    armed = false;
    ota_start(job);
  }
  else {
    armed       = true;
    armedJob    = job;
    armedMillis = millis();
  }

}


void ota_check_request(void) {
  armed = false;
  ota_start(JOB_CHECK);
}


void ota_push_request(void) { ota_press(JOB_SLAVES); }
void ota_fire_request(void) { ota_press(JOB_FIRE); }
void ota_station_request(void) { ota_press(JOB_STATIONS); }


void ota_report(void) {

  if (brigota::receiving()) {
    report_line(TFT_YELLOW, "Receiving new firmware...");
    report_line(TFT_WHITE,  "%u%%", brigota::percent());
    report_line(TFT_WHITE,  "Do not switch off. The display restarts itself.");
    return;
  }

  const brigota::image_t &own = brigota::runningImage();
  report_line(TFT_WHITE, "This firmware: %lu KB  %.8s", (unsigned long)(own.size / 1024), own.md5.c_str());
  if (clockMode != CLOCK_MASTER) {
    return;
  }
  report_line(TFT_LIGHTGREY, "%s", releaseStatus);
  if (ota_is_armed()) {
    report_line(TFT_ORANGE, (armedJob == JOB_FIRE)     ? "Press Fire again to update the fire controller"
                          : (armedJob == JOB_STATIONS) ? "Press Stations again to update the stations"
                                                       : "Press Slaves again to update the slaves");
  }
  if (stationStatus[0]) {                    // In place of the device list, to fit the page
    for (const char *line = stationStatus; line; ) {
      const char *end = strchr(line, ';');
      report_line(TFT_WHITE, "%.*s", (int)(end ? end - line : strlen(line)), line);
      line = end ? end + 1 : NULL;
    }
    return;
  }
  if (!otaDevices) {
    report_line(TFT_LIGHTGREY, "No devices have reported in yet");
  }
  for (uint8_t i = 0; i < otaDevices; i++) {
    report_line(otaDevice[i].colour, "%.16s %s: %s", otaDevice[i].name, otaDevice[i].ip, otaDevice[i].status);
  }

}
