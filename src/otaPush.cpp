#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <secrets.h>
#include "display.h"
#include "pageReport.h"
#include "otaPush.h"

#ifndef SECRET_OTA_KEY
#define SECRET_OTA_KEY  SECRET_SOFTAP_PASS
#endif

#define OTA_PORT         3333
#define OTA_TIMEOUT_MS   15000
#define OTA_CHUNK        1460
#define OTA_CONFIRM_MS   10000
#define OTA_RESTART_MS   10000       // Let a slave go down before asking for it
#define OTA_RETURN_MS    90000       // Then allow this long for it to come back

typedef struct {
  char     ip[16];
  char     name[32];
  char     status[40];
  uint16_t colour;
  bool     restarting;              // Sent, not yet seen again
} otaDevice_t;

static otaDevice_t   otaDevice[HOSTINFO_MAX];
static uint8_t       otaDevices;
static volatile bool otaBusy;                 // Master task running
static volatile bool otaIncoming;             // Slave receiving
static volatile bool otaSend;
static uint32_t      otaArmedMillis;
static bool          otaArmed;

// Keep a new image on trial until ota_confirm_image(): a reset before then restores the old one
extern "C" bool verifyRollbackLater() { return true; }

void ota_confirm_image(void) {
  static bool confirmed;
  if (!confirmed) {
    confirmed = true;
    esp_ota_mark_app_valid_cancel_rollback();
  }
}

bool ota_receiving(void) { return otaIncoming; }


// Proves that the sender knows the key, for this connection and this image
static String ota_sign(const String &text) {

  uint8_t mac[32];
  char    hex[65];

  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                  (const uint8_t *)SECRET_OTA_KEY, strlen(SECRET_OTA_KEY),
                  (const uint8_t *)text.c_str(), text.length(), mac);
  for (uint8_t i = 0; i < 32; i++) {
    snprintf(hex + 2 * i, 3, "%02x", mac[i]);
  }
  return String(hex);

}


static String ota_read_line(WiFiClient &client) {

  uint32_t start = millis();
  while (!client.available()) {
    if (!client.connected() || ((millis() - start) >= OTA_TIMEOUT_MS)) {
      return String();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  client.setTimeout(OTA_TIMEOUT_MS);
  String line = client.readStringUntil('\n');
  line.trim();
  return line;

}


// ESP.getSketchSize() verifies the whole image on every call, and two tasks doing that at
// once fail with "bootloader_mmap twice". Read both once; C++ makes this thread safe
typedef struct {
  uint32_t size;
  String   md5;
} otaImage_t;

static const otaImage_t &ota_image(void) {
  static const otaImage_t image = { ESP.getSketchSize(), ESP.getSketchMD5() };
  return image;
}


// ---- Slave --------------------------------------------------------------------------------------

static const char *ota_receive(WiFiClient &client) {

  static uint8_t buffer[OTA_CHUNK];
  char           nonce[17], md5[33], sign[65];
  unsigned long  size;

  snprintf(nonce, sizeof(nonce), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  client.printf("BRIG1 %s %s\n", nonce, ota_image().md5.c_str());

  String header = ota_read_line(client);
  if (!header.length()) {
    return NULL;                              // Master was only checking
  }
  if ((sscanf(header.c_str(), "%lu %32s %64s", &size, md5, sign) != 3) ||
      (ota_sign(String(nonce) + size + md5) != sign)) {
    return "ERR not authorised";
  }
  if (!Update.begin(size) || !Update.setMD5(md5)) {
    return "ERR no room: wrong partition table?";
  }

  otaIncoming = true;
  message_log(INFO, "Receiving firmware from the Clock Master");
  displayPage = DISPLAY_PAGE_UPDATE;
  client.print("GO\n");

  uint32_t received = 0;
  uint32_t lastData = millis();
  while ((received < size) && ((millis() - lastData) < OTA_TIMEOUT_MS)) {
    int n = client.available();
    if (n > 0) {
      n = client.read(buffer, min((uint32_t)min(n, OTA_CHUNK), (uint32_t)(size - received)));
      if ((n <= 0) || (Update.write(buffer, n) != (size_t)n)) {
        break;
      }
      received += n;
      lastData  = millis();
    }
    else if (!client.connected()) {
      break;
    }
    else {
      vTaskDelay(1);
    }
  }

  if ((received != size) || !Update.end()) {  // end() verifies the MD5
    Update.abort();
    return "ERR transfer failed";
  }
  return "OK";

}


static void ota_listener_task(void *parameter) {

  WiFiServer server(OTA_PORT);
  bool       listening = false;

  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!listening) {
        server.begin();
        listening = true;
      }
      WiFiClient client = server.accept();
      if (client && (client.remoteIP() == WiFi.gatewayIP())) {      // Only the Clock Master
        const char *reply = ota_receive(client);
        if (reply) {
          client.printf("%s\n", reply);
          message_log(INFO, reply);
        }
        client.flush();
        vTaskDelay(pdMS_TO_TICKS(500));
        client.stop();
        if (reply && !strcmp(reply, "OK")) {
          ESP.restart();
        }
        if (otaIncoming) {
          otaIncoming = false;
          displayPage = DISPLAY_PAGE_MENU;
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }

}


void ota_listener_start(void) {

  if (xTaskCreatePinnedToCore(ota_listener_task, "OtaListen", 8192, NULL, 1, NULL, 1) != pdPASS) {
    message_log(ERROR, "Failed to start the update listener");
  }

}


// ---- Master -------------------------------------------------------------------------------------

static void ota_status(otaDevice_t &device, const uint16_t colour, const char *status) {
  snprintf(device.status, sizeof(device.status), "%s", status);
  device.colour = colour;
}


static void ota_one(otaDevice_t &device, const bool send) {

  static uint8_t buffer[OTA_CHUNK];
  WiFiClient     client;
  char           tag[8], nonce[17], md5[33], text[24];

  ota_status(device, TFT_YELLOW, "connecting");
  if (!client.connect(device.ip, OTA_PORT, 3000)) {
    ota_status(device, TFT_DARKGREY, "no updater (old firmware or offline)");
    return;
  }
  String greeting = ota_read_line(client);
  if (sscanf(greeting.c_str(), "%7s %16s %32s", tag, nonce, md5) != 3) {
    ota_status(device, TFT_RED, "bad reply");
    return;
  }

  const String   &myMd5 = ota_image().md5;
  const uint32_t  size  = ota_image().size;
  if (myMd5 == md5) {
    ota_status(device, TFT_GREEN, "up to date");
    return;
  }
  if (!send) {
    ota_status(device, TFT_ORANGE, "different firmware");
    return;
  }

  client.printf("%lu %s %s\n", (unsigned long)size, myMd5.c_str(),
                ota_sign(String(nonce) + size + myMd5).c_str());
  String reply = ota_read_line(client);
  if (reply != "GO") {
    ota_status(device, TFT_RED, reply.length() ? reply.c_str() : "no reply");
    return;
  }

  const esp_partition_t *image = esp_ota_get_running_partition();
  for (uint32_t offset = 0; offset < size; ) {
    size_t n = min((uint32_t)OTA_CHUNK, size - offset);
    if ((esp_partition_read(image, offset, buffer, n) != ESP_OK) || (client.write(buffer, n) != n)) {
      ota_status(device, TFT_RED, "send failed");
      return;
    }
    offset += n;
    snprintf(text, sizeof(text), "sending %u%%", (unsigned)((uint64_t)offset * 100 / size));
    ota_status(device, TFT_YELLOW, text);
  }

  reply = ota_read_line(client);
  if (reply == "OK") {
    ota_status(device, TFT_YELLOW, "sent: restarting");
    device.restarting = true;
  }
  else {
    ota_status(device, TFT_RED, reply.length() ? reply.c_str() : "no reply");
  }

}


// Ask each updated slave what it is running once it is back
static void ota_verify(void) {

  WiFiClient client;
  char       tag[8], nonce[17], md5[33];
  bool       waiting = false;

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
      if (client.connect(device.ip, OTA_PORT, 2000) &&
          (sscanf(ota_read_line(client).c_str(), "%7s %16s %32s", tag, nonce, md5) == 3)) {
        device.restarting = false;
        if (ota_image().md5 == md5) {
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


// One slave at a time, so the others keep working
static void ota_master_task(void *parameter) {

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
    ota_one(otaDevice[i], otaSend);
  }
  ota_verify();
  otaBusy = false;
  vTaskDelete(NULL);

}


static void ota_start(const bool send) {

  if (otaBusy) {
    return;
  }
  otaBusy = true;
  otaSend = send;
  if (xTaskCreatePinnedToCore(ota_master_task, "OtaPush", 8192, NULL, 1, NULL, 1) != pdPASS) {
    otaBusy = false;
  }

}


void ota_check_request(void) {
  otaArmed = false;
  ota_start(false);
}


void ota_push_request(void) {

  if (otaArmed && ((millis() - otaArmedMillis) < OTA_CONFIRM_MS)) {
    otaArmed = false;
    ota_start(true);
  }
  else {
    otaArmed       = true;
    otaArmedMillis = millis();
  }

}


void ota_report(void) {

  if (otaIncoming) {
    report_line(TFT_YELLOW, "Receiving new firmware...");
    report_line(TFT_WHITE,  "%u%%", (unsigned)(Update.size() ? (uint64_t)Update.progress() * 100 / Update.size() : 0));
    report_line(TFT_WHITE,  "Do not switch off. The display restarts itself.");
    return;
  }

  report_line(TFT_WHITE, "This firmware: %lu KB  %.8s", (unsigned long)(ota_image().size / 1024),
              ota_image().md5.c_str());
  if (otaArmed && ((millis() - otaArmedMillis) < OTA_CONFIRM_MS)) {
    report_line(TFT_ORANGE, "Press Push again to update the slaves");
  }
  if (!otaDevices) {
    report_line(TFT_LIGHTGREY, "No slaves have reported in yet");
  }
  for (uint8_t i = 0; i < otaDevices; i++) {
    report_line(otaDevice[i].colour, "%.18s %s: %s", otaDevice[i].name, otaDevice[i].ip, otaDevice[i].status);
  }

}
