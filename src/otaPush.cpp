#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <ArduinoJson.h>
#include <MD5Builder.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <brignet_ota.h>
#include <fire_stations.h>
#include <secrets.h>
#include "display.h"
#include "fire.h"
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
#define OTA_RESTART_MS   10000       // Let a device go down before asking for it
#define OTA_RETURN_MS    90000       // Then allow this long for it to come back
#define IMAGE_MAX        0x1F0000    // Size of an application slot
#define DISPLAY_ROWS     7           // Including this one
#define NVS_SPACE        "firmware"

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
} source_t;

static const char     imageMarker[] = "BRIG-IMAGE:display";
static release_t      release;                    // Job task only
static char           releaseStatus[64];          // Job task only
static otaView_t      views[OTA_GROUPS];          // Guarded by viewMux
static bool           outdated[OTA_GROUPS];       // Guarded by viewMux
static portMUX_TYPE   viewMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool  otaBusy;
static otaGroup_t     jobGroup;
static bool           jobUpdate;


// ---- What the page shows ------------------------------------------------------------------------

static void view_header(const otaGroup_t group, const char *text) {
  portENTER_CRITICAL(&viewMux);
  strlcpy(views[group].header, text, sizeof(views[group].header));
  portEXIT_CRITICAL(&viewMux);
}


static void view_row(const otaGroup_t group, const uint8_t row, const uint16_t colour, const char *status) {
  portENTER_CRITICAL(&viewMux);
  strlcpy(views[group].row[row].status, status, sizeof(views[group].row[row].status));
  views[group].row[row].colour = colour;
  portEXIT_CRITICAL(&viewMux);
}


static void view_name(const otaGroup_t group, const uint8_t row, const char *name) {
  portENTER_CRITICAL(&viewMux);
  strlcpy(views[group].row[row].name, name, sizeof(views[group].row[row].name));
  if (views[group].count <= row) {
    views[group].count = row + 1;
  }
  portEXIT_CRITICAL(&viewMux);
}


void ota_view(const otaGroup_t group, otaView_t &view) {

  // The stations listed are those the fire controller reports as installed
  if (group == OTA_STATIONS) {
    static const char *none = "";
    uint8_t count = 0;
    portENTER_CRITICAL(&viewMux);
    view = views[group];
    portEXIT_CRITICAL(&viewMux);
    otaRow_t known[OTA_ROWS];
    memcpy(known, view.row, sizeof(known));
    for (uint8_t a = 0; (a < STATION_COUNT) && (count < OTA_ROWS); a++) {
      if (!fireStationInstalled[a]) {
        continue;
      }
      otaRow_t &row = view.row[count++];
      strlcpy(row.name,   STATION_SHORT_NAMES[a], sizeof(row.name));
      strlcpy(row.status, none, sizeof(row.status));
      row.colour = TFT_DARKGREY;
      for (uint8_t i = 0; i < OTA_ROWS; i++) {
        if (!strcmp(known[i].name, row.name)) {
          row = known[i];
        }
      }
    }
    view.count = count;
  }
  else {
    portENTER_CRITICAL(&viewMux);
    view = views[group];
    portEXIT_CRITICAL(&viewMux);
  }
  view.canUpdate = outdated[group] && !otaBusy;

}


// ---- Slave --------------------------------------------------------------------------------------

static void slave_started(void) {
  message_log(INFO, "Receiving firmware from the Clock Master");
  displayPage = DISPLAY_PAGE_CONFIG_FIRMWARE;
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


// The newest release that carries the wanted file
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


// ---- Devices ------------------------------------------------------------------------------------

// Find the fire controller among the hosts that have reported in
static bool find_controller(char *ip, const size_t size, char *md5, char *status, const size_t statusSize) {

  for (int8_t i = 0; i <= hostInfoPtr; i++) {
    WiFiClient client;
    if (!client.connect(hostInfo[i].ipStr, brigota::PORT, 3000)) {
      continue;
    }
    String line = brigota::readLine(client);
    char   tag[8], nonce[17], kind[40] = "";
    int    at = 0;
    if ((sscanf(line.c_str(), "%7s %16s %32s %39s %n", tag, nonce, md5, kind, &at) >= 4) && strstr(kind, FIRE_KIND)) {
      strlcpy(ip, hostInfo[i].ipStr, size);
      if (status) {
        strlcpy(status, at ? line.c_str() + at : "", statusSize);
      }
      return true;
    }
  }
  return false;

}


// Send an image, reporting progress on a row. target is "" or "station"
static bool send_image(const char *ip, const source_t &image, const char *target,
                       const otaGroup_t group, const int8_t row) {

  static uint8_t buffer[OTA_CHUNK];
  WiFiClient     client;
  char           nonce[17], md5[33], text[40];
  bool           isFire;

  if (!ota_greet(client, ip, nonce, md5, isFire)) {
    if (row >= 0) view_row(group, row, TFT_RED, "No reply");
    return false;
  }

  client.printf("%lu %s %s %s\n", (unsigned long)image.size, image.md5.c_str(),
                brigota::sign(SECRET_OTA_KEY, String(nonce) + image.size + image.md5 + target).c_str(), target);
  String reply = brigota::readLine(client);

  if (reply == "GO") {
    const esp_partition_t *own = esp_ota_get_running_partition();
    for (uint32_t offset = 0; offset < image.size; ) {
      size_t n = min((uint32_t)OTA_CHUNK, image.size - offset);
      if (image.data) {
        memcpy(buffer, image.data + offset, n);
      }
      else if (esp_partition_read(own, offset, buffer, n) != ESP_OK) {
        break;
      }
      if (client.write(buffer, n) != n) {
        break;                                       // The reply may say why
      }
      offset += n;
      snprintf(text, sizeof(text), "Sending %u%%", (unsigned)((uint64_t)offset * 100 / image.size));
      if (row >= 0) view_row(group, row, TFT_YELLOW, text);
      else          view_header(group, text);
    }
    reply = brigota::readLine(client);
  }

  if (reply == "OK") {
    return true;
  }
  const char *why = reply.length() ? reply.c_str() : "Send failed";
  if (row >= 0) view_row(group, row, TFT_RED, why);
  else          view_header(group, why);
  return false;

}


// Wait for a restarted device and report what it came back with
static void confirm_image(const char *ip, const source_t &image, const otaGroup_t group, const uint8_t row) {

  char     nonce[17], md5[33];
  bool     isFire;
  uint32_t start = millis();

  view_row(group, row, TFT_YELLOW, "Restarting");
  vTaskDelay(pdMS_TO_TICKS(OTA_RESTART_MS));
  while ((millis() - start) < OTA_RETURN_MS) {
    WiFiClient client;
    if (ota_greet(client, ip, nonce, md5, isFire)) {
      if (image.md5 == md5) view_row(group, row, TFT_GREEN, "Updated");
      else                  view_row(group, row, TFT_RED, "Back on old build");
      return;
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
  view_row(group, row, TFT_RED, "Not back after restart");

}


// ---- Displays -----------------------------------------------------------------------------------

// The other displays seen before, so that one which is off still has its line
static uint8_t known_displays(char names[][24]) {

  Preferences pref;
  uint8_t     count = 0;
  if (pref.begin(NVS_SPACE, true)) {
    count = pref.getBytes("displays", names, (DISPLAY_ROWS - 1) * 24) / 24;
    pref.end();
  }
  return count;

}


static void displays_job(const bool update) {

  char     names[DISPLAY_ROWS - 1][24] = {};
  char     ips[DISPLAY_ROWS - 1][16]   = {};
  bool     stale[DISPLAY_ROWS - 1]     = {};
  uint8_t  count   = known_displays(names);
  bool     added   = false;
  bool     pending = false;
  const source_t own = { brigota::runningImage().size, brigota::runningImage().md5, NULL };

  view_header(OTA_DISPLAYS, "Checking...");
  view_name(OTA_DISPLAYS, 0, "This display");
  view_row(OTA_DISPLAYS, 0, TFT_GREEN, "Current");
  for (uint8_t i = 0; i < count; i++) {
    view_name(OTA_DISPLAYS, i + 1, names[i]);
    view_row(OTA_DISPLAYS, i + 1, TFT_DARKGREY, "Checking");
  }

  for (int8_t h = 0; h <= hostInfoPtr; h++) {
    WiFiClient client;
    char       nonce[17], md5[33];
    bool       isFire;
    if (!ota_greet(client, hostInfo[h].ipStr, nonce, md5, isFire) || isFire) {
      continue;
    }
    uint8_t i = 0;
    while ((i < count) && strncmp(names[i], hostInfo[h].hostName, sizeof(names[i]) - 1)) i++;
    if (i == count) {
      if (count >= DISPLAY_ROWS - 1) continue;
      strlcpy(names[count++], hostInfo[h].hostName, sizeof(names[0]));
      view_name(OTA_DISPLAYS, i + 1, names[i]);
      added = true;
    }
    strlcpy(ips[i], hostInfo[h].ipStr, sizeof(ips[i]));
    stale[i] = (own.md5 != md5);
    view_row(OTA_DISPLAYS, i + 1, stale[i] ? TFT_ORANGE : TFT_GREEN, stale[i] ? "Update available" : "Current");
  }

  for (uint8_t i = 0; i < count; i++) {
    if (!ips[i][0]) view_row(OTA_DISPLAYS, i + 1, TFT_DARKGREY, "Offline");
    pending |= stale[i];
  }

  Preferences pref;
  if (added && pref.begin(NVS_SPACE, false)) {
    pref.putBytes("displays", names, count * sizeof(names[0]));
    pref.end();
  }

  if (update) {
    pending = false;
    view_header(OTA_DISPLAYS, "Updating, one display at a time");
    for (uint8_t i = 0; i < count; i++) {
      if (!stale[i]) continue;
      if (send_image(ips[i], own, "", OTA_DISPLAYS, i + 1)) {
        confirm_image(ips[i], own, OTA_DISPLAYS, i + 1);
      }
    }
  }

  char text[64];
  snprintf(text, sizeof(text), "%s build %.8s", update ? "Finished:" : "This", own.md5.c_str());
  view_header(OTA_DISPLAYS, text);
  outdated[OTA_DISPLAYS] = pending;

}


// ---- Releases -----------------------------------------------------------------------------------

// Download the release into PSRAM and check it. NULL on failure, with releaseStatus set
static uint8_t *download(const otaGroup_t group, const char *kind, String &md5Out) {

  char text[64];
  if (release.size > IMAGE_MAX) {
    snprintf(releaseStatus, sizeof(releaseStatus), "%s is too big", release.tag);
    return NULL;
  }
  uint8_t *data = (uint8_t *)ps_malloc(release.size);
  if (!data) {
    snprintf(releaseStatus, sizeof(releaseStatus), "Not enough PSRAM");
    return NULL;
  }
  snprintf(text, sizeof(text), "Downloading %s...", release.tag);
  view_header(group, text);

  const char *problem = github_fetch(data) ? image_check(data, kind) : "Download failed";
  if (problem) {
    strlcpy(releaseStatus, problem, sizeof(releaseStatus));
    free(data);
    return NULL;
  }
  MD5Builder md5;
  md5.begin();
  for (uint32_t offset = 0; offset < release.size; offset += 4096) {
    md5.add(data + offset, min((uint32_t)4096, release.size - offset));
  }
  md5.calculate();
  md5Out = md5.toString();
  return data;

}


// The MD5 that devices report for the latest release. GitHub gives only SHA-256, so
// each new release is downloaded once and the answer remembered
static String release_md5(const otaGroup_t group, const char *kind) {

  const bool  fire = (group == OTA_FIRE);
  const char *id   = release.digest[0] ? release.digest : release.url;
  Preferences pref;
  String      md5;

  if (pref.begin(NVS_SPACE, true)) {
    if (pref.getString(fire ? "fireId" : "stationId", "") == id) {
      md5 = pref.getString(fire ? "fireMd5" : "stationMd5", "");
    }
    pref.end();
  }
  if (md5.length()) {
    return md5;
  }
  uint8_t *data = download(group, kind, md5);
  if (data) {
    free(data);
    if (pref.begin(NVS_SPACE, false)) {
      pref.putString(fire ? "fireId"  : "stationId",  id);
      pref.putString(fire ? "fireMd5" : "stationMd5", md5);
      pref.end();
    }
  }
  return md5;

}


static void release_header(const otaGroup_t group, const String &md5) {

  char text[64];
  if (md5.length()) snprintf(text, sizeof(text), "Latest release: %s", release.tag);
  else              strlcpy(text, releaseStatus, sizeof(text));
  view_header(group, text);

}


// ---- Fire controller ----------------------------------------------------------------------------

static void fire_job(const bool update) {

  char ip[16], md5[33];

  outdated[OTA_FIRE] = false;
  view_name(OTA_FIRE, 0, "Fire Controller");
  view_row(OTA_FIRE, 0, TFT_DARKGREY, "Checking");
  view_header(OTA_FIRE, "Checking...");

  const bool found = find_controller(ip, sizeof(ip), md5, NULL, 0);
  github_latest(FIRE_ASSET);
  const String latest = release.size ? release_md5(OTA_FIRE, FIRE_KIND) : String();
  release_header(OTA_FIRE, latest);

  if (!found) {
    view_row(OTA_FIRE, 0, TFT_DARKGREY, "Offline");
    return;
  }
  if (!latest.length()) {
    view_row(OTA_FIRE, 0, TFT_LIGHTGREY, "Online, release unknown");
    return;
  }
  const bool stale = (latest != md5);
  view_row(OTA_FIRE, 0, stale ? TFT_ORANGE : TFT_GREEN, stale ? "Update available" : "Current");
  outdated[OTA_FIRE] = stale;

  if (!update || !stale) {
    return;
  }
  outdated[OTA_FIRE] = false;
  source_t image = { release.size, String(), NULL };
  uint8_t *data  = download(OTA_FIRE, FIRE_KIND, image.md5);
  release_header(OTA_FIRE, image.md5);
  if (!data) {
    return;
  }
  image.data = data;
  if (send_image(ip, image, "", OTA_FIRE, 0)) {
    confirm_image(ip, image, OTA_FIRE, 0);
  }
  free(data);

}


// ---- Fire stations ------------------------------------------------------------------------------

// Show the controller's report: "phase,percent,ending;station,result,version;..."
// Returns the phase, or -1 if it is not in that form
static int station_report(char *report, const String &latest, bool &stale, const bool running) {

  static const char *results[] = { "", "Waiting", "Current", "Waiting to send", "Updated", "No updater or offline",
                                   "Failed", "Refused: in use", "Not back", "Back on old build", "Not restarted" };
  static const char *phases[]  = { "", "Checking", "Erasing", "Sending", "Verifying", "Restarting", "Restarting" };

  int phase = -1, percent = 0, at = 0;
  if (sscanf(report, "%d,%d,%n", &phase, &percent, &at) < 2) {
    return -1;
  }
  char *save;
  char *item   = strchr(report, ';');
  if (item) *item++ = 0;
  const char *ending = at ? report + at : "";

  if (running) {
    char text[64];
    if (phase == 3)      snprintf(text, sizeof(text), "Sending to stations %d%%", percent);
    else if (phase > 0)  snprintf(text, sizeof(text), "%s stations", phases[min(phase, 6)]);
    else                 strlcpy(text, ending, sizeof(text));
    view_header(OTA_STATIONS, text);
  }

  stale = false;
  uint8_t row = 0;
  for (item = item ? strtok_r(item, ";", &save) : NULL; item && (row < OTA_ROWS); item = strtok_r(NULL, ";", &save)) {
    unsigned a, result;
    char     version[9] = "";
    if ((sscanf(item, "%u,%u,%8s", &a, &result, version) != 3) || (a >= STATION_COUNT) || (result > 10)) {
      continue;
    }
    const bool known   = strcmp(version, "-") != 0;
    const bool differs = known && latest.length() && !latest.startsWith(version);
    stale |= differs;
    view_name(OTA_STATIONS, row, STATION_SHORT_NAMES[a]);
    if (running && result) {
      const bool bad = (result >= 5);
      view_row(OTA_STATIONS, row, bad ? TFT_RED : ((result == 2) || (result == 4)) ? TFT_GREEN : TFT_YELLOW,
               results[result]);
    }
    else if (!known) {
      view_row(OTA_STATIONS, row, TFT_DARKGREY, "No updater or offline");
    }
    else if (!latest.length()) {
      view_row(OTA_STATIONS, row, TFT_LIGHTGREY, "Online, release unknown");
    }
    else {
      view_row(OTA_STATIONS, row, differs ? TFT_ORANGE : TFT_GREEN, differs ? "Update available" : "Current");
    }
    row++;
  }
  return phase;

}


static void stations_job(const bool update) {

  char ip[16], md5[33];
  static char report[500];
  bool stale = false;

  outdated[OTA_STATIONS] = false;
  view_header(OTA_STATIONS, "Checking...");

  const bool found = find_controller(ip, sizeof(ip), md5, report, sizeof(report));
  github_latest(STATION_ASSET);
  const String latest = release.size ? release_md5(OTA_STATIONS, STATION_KIND) : String();
  release_header(OTA_STATIONS, latest);

  if (!found) {
    view_header(OTA_STATIONS, "Fire controller not found");
    return;
  }
  if (station_report(report, latest, stale, false) < 0) {
    view_header(OTA_STATIONS, "Update the fire controller first");
    return;
  }
  outdated[OTA_STATIONS] = stale;

  if (!update || !stale) {
    return;
  }
  outdated[OTA_STATIONS] = false;
  source_t image = { release.size, String(), NULL };
  uint8_t *data  = download(OTA_STATIONS, STATION_KIND, image.md5);
  if (!data) {
    view_header(OTA_STATIONS, releaseStatus);
    return;
  }
  image.data = data;
  view_header(OTA_STATIONS, "Sending to the fire controller");
  const bool sent = send_image(ip, image, "station", OTA_STATIONS, -1);
  free(data);
  if (!sent) {
    return;
  }

  uint32_t start = millis();
  while ((millis() - start) < STATION_WAIT_MS) {
    vTaskDelay(pdMS_TO_TICKS(2000));
    char now[16];
    if (find_controller(now, sizeof(now), md5, report, sizeof(report)) &&
        (station_report(report, image.md5, stale, true) == 0)) {
      outdated[OTA_STATIONS] = stale;
      return;
    }
  }
  view_header(OTA_STATIONS, "Gave up waiting for the fire controller");

}


// ---- Jobs ---------------------------------------------------------------------------------------

static void ota_master_task(void *parameter) {

  switch (jobGroup) {
    case OTA_DISPLAYS: displays_job(jobUpdate); break;
    case OTA_FIRE:     fire_job(jobUpdate);     break;
    default:           stations_job(jobUpdate); break;
  }
  otaBusy = false;
  vTaskDelete(NULL);

}


static bool ota_start(const otaGroup_t group, const bool update) {

  if (otaBusy || (clockMode != CLOCK_MASTER)) {
    return false;
  }
  otaBusy   = true;
  jobGroup  = group;
  jobUpdate = update;
  if (xTaskCreatePinnedToCore(ota_master_task, "OtaPush", 12288, NULL, 1, NULL, 1) != pdPASS) {
    otaBusy = false;
    return false;
  }
  return true;

}


bool ota_check_request(const otaGroup_t group)  { return ota_start(group, false); }
void ota_update_request(const otaGroup_t group) { ota_start(group, true); }
