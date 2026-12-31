#include <Arduino.h>
#include <TFT_eSPI.h>
#include <ESP_Google_Sheet_Client.h>
#include <secrets.h>
#include "display.h"
#include "google.h"
#include "activityLog.h"
#include "pageReport.h"
#include "googleCheck.h"

#define CHECK_MAX_SHEETS  8
#define MIME_SHEET        "application/vnd.google-apps.spreadsheet"

typedef struct {
  char id[64];
  char name[48];
  char mime[80];
  char tabs[64];
  char problem[140];        // Empty when the sheet can be updated
  bool listed;              // Seen in the Drive file list
} sheetInfo_t;

typedef struct {
  uint8_t     count;
  time_t      tested;
  char        listError[100];
  sheetInfo_t sheet[CHECK_MAX_SHEETS];
} checkResult_t;

extern TaskHandle_t activityLogTaskHndl;
extern bool         activityLogTaskCreated;

static checkResult_t  checkShown;                   // Guarded by checkMux
static portMUX_TYPE   checkMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool  checkRequested;
static volatile bool  checkRunning;
static volatile time_t logWriteOk;
static volatile time_t logWriteFailed;


static const char *check_log_sheet_id(void) {
  return (environment == ENVIRONMENT_DEVELOPMENT) ? GOOGLE_SPREADSHEET_ID_DEV : GOOGLE_SPREADSHEET_ID_PROD;
}


void google_check_log_result(const bool success) {
  if (success) {
    logWriteOk = rtcEsp.getEpoch();
  }
  else {
    logWriteFailed = rtcEsp.getEpoch();
  }
}


void google_check_request(void) {

  checkRequested = true;
  if (activityLogTaskCreated) {
    xTaskNotifyGive(activityLogTaskHndl);
  }

}


static bool json_text(FirebaseJson &json, const char *path, char *text, const size_t size) {

  FirebaseJsonData data;
  json.get(data, path);
  snprintf(text, size, "%s", data.success ? data.stringValue.c_str() : "");
  return data.success;

}


static sheetInfo_t *check_add(checkResult_t &result, const char *id) {

  for (uint8_t i = 0; i < result.count; i++) {
    if (!strcmp(result.sheet[i].id, id)) {
      return &result.sheet[i];
    }
  }
  if (result.count >= CHECK_MAX_SHEETS) {
    return NULL;
  }
  sheetInfo_t *sheet = &result.sheet[result.count++];
  snprintf(sheet->id, sizeof(sheet->id), "%s", id);
  return sheet;

}


// Every spreadsheet-like file that has been shared with the service account
static void check_list(checkResult_t &result) {

  FirebaseJson response;
  char         path[32], id[64], name[48], mime[80];

  if (!GSheet.listFiles(&response, 20)) {
    snprintf(result.listError, sizeof(result.listError), "%s", GSheet.errorReason().c_str());
    return;
  }

  for (uint8_t i = 0; i < 20; i++) {
    snprintf(path, sizeof(path), "files/[%u]/id", i);
    if (!json_text(response, path, id, sizeof(id))) {
      break;
    }
    snprintf(path, sizeof(path), "files/[%u]/name", i);
    json_text(response, path, name, sizeof(name));
    snprintf(path, sizeof(path), "files/[%u]/mimeType", i);
    json_text(response, path, mime, sizeof(mime));

    if (strstr(mime, "spreadsheet") || strstr(mime, "excel") || strstr(mime, "csv")) {
      sheetInfo_t *sheet = check_add(result, id);
      if (sheet) {
        sheet->listed = true;
        snprintf(sheet->name, sizeof(sheet->name), "%s", name);
        snprintf(sheet->mime, sizeof(sheet->mime), "%s", mime);
      }
    }
  }

}


// Insert a row and delete it again in one request. Google applies both or neither,
// so the content is unchanged, but it fails without permission to edit that tab
static bool check_write(const char *id, const int32_t tabId) {

  FirebaseJson      response, insertRow, deleteRow;
  FirebaseJsonArray requests;

  insertRow.set("insertDimension/range/sheetId",    tabId);
  insertRow.set("insertDimension/range/dimension",  "ROWS");
  insertRow.set("insertDimension/range/startIndex", 0);
  insertRow.set("insertDimension/range/endIndex",   1);
  deleteRow.set("deleteDimension/range/sheetId",    tabId);
  deleteRow.set("deleteDimension/range/dimension",  "ROWS");
  deleteRow.set("deleteDimension/range/startIndex", 0);
  deleteRow.set("deleteDimension/range/endIndex",   1);
  requests.add(insertRow);
  requests.add(deleteRow);

  return GSheet.batchUpdate(&response, id, &requests);

}


static void check_sheet(sheetInfo_t &sheet) {

  FirebaseJson     response;
  FirebaseJsonData data;
  char             path[48], title[32];
  int32_t          firstTab = -1;
  bool             hasTabZero = false;
  bool             isLogSheet = !strcmp(sheet.id, GOOGLE_SPREADSHEET_ID_PROD) ||
                                !strcmp(sheet.id, GOOGLE_SPREADSHEET_ID_DEV);

  if (sheet.listed && strcmp(sheet.mime, MIME_SHEET)) {
    snprintf(sheet.problem, sizeof(sheet.problem), "Not a Google Sheet (Excel/CSV): use File > Save as Google Sheets");
    return;
  }

  if (!GSheet.get(&response, sheet.id)) {
    snprintf(sheet.problem, sizeof(sheet.problem), "Cannot open (shared? XLS?): %s", GSheet.errorReason().c_str());
    return;
  }

  if (!sheet.name[0]) {
    json_text(response, "properties/title", sheet.name, sizeof(sheet.name));
  }

  size_t used = 0;
  for (uint8_t i = 0; i < 20; i++) {
    snprintf(path, sizeof(path), "sheets/[%u]/properties/sheetId", i);
    response.get(data, path);
    if (!data.success) {
      break;
    }
    int32_t tabId = data.intValue;
    if (firstTab < 0) {
      firstTab = tabId;
    }
    hasTabZero |= (tabId == 0);
    snprintf(path, sizeof(path), "sheets/[%u]/properties/title", i);
    json_text(response, path, title, sizeof(title));
    if (used < sizeof(sheet.tabs)) {
      used += snprintf(sheet.tabs + used, sizeof(sheet.tabs) - used, "%s%s", used ? ", " : "", title);
    }
  }

  if (isLogSheet && !hasTabZero) {
    snprintf(sheet.problem, sizeof(sheet.problem), "No tab with gid 0, which the activity log writes to");
  }
  else if (!check_write(sheet.id, isLogSheet ? 0 : firstTab)) {
    snprintf(sheet.problem, sizeof(sheet.problem), "Write failed: %s", GSheet.errorReason().c_str());
  }

}


void google_check_service(void) {

  if (!checkRequested || !googleReady) {
    return;                                  // Stays requested until Google is ready
  }
  checkRequested = false;
  checkRunning   = true;

  checkResult_t *result = (checkResult_t *)ps_calloc(1, sizeof(checkResult_t));
  if (result) {
    check_add(*result, GOOGLE_SPREADSHEET_ID_PROD);     // Listed even if not shared
    check_add(*result, GOOGLE_SPREADSHEET_ID_DEV);
    check_list(*result);
    for (uint8_t i = 0; i < result->count; i++) {
      check_sheet(result->sheet[i]);
    }
    result->tested = rtcEsp.getEpoch();

    portENTER_CRITICAL(&checkMux);
    checkShown = *result;
    portEXIT_CRITICAL(&checkMux);
    free(result);
  }

  checkRunning = false;

}


// A long message over two lines
static void report_wrapped(const uint16_t colour, const char *text) {

  report_line(colour, "   %.52s", text);
  if (strlen(text) > 52) {
    report_line(colour, "   %.52s", text + 52);
  }

}


void google_check_report(void) {

  static checkResult_t result;               // Display task only
  char                 when[24];

  portENTER_CRITICAL(&checkMux);
  result = checkShown;
  portEXIT_CRITICAL(&checkMux);

  report_line(googleReady ? TFT_GREEN : TFT_RED, "Google: %s   Internet: %s   Mode: %s",
              googleReady ? "ready" : "not ready", internetConnected ? "yes" : "no",
              (environment == ENVIRONMENT_DEVELOPMENT) ? "Development" : "Production");
  if (logWriteOk) {
    report_time(logWriteOk, when, sizeof(when));
    report_line(TFT_WHITE, "Last log write: %s", when);
  }
  if (logWriteFailed) {
    report_time(logWriteFailed, when, sizeof(when));
    report_line(TFT_YELLOW, "Last failed write: %s", when);
  }
  report_line(TFT_LIGHTGREY, "Share sheets as Editor with:");
  report_wrapped(TFT_LIGHTGREY, SECRET_GOOGLE_CLIENT_EMAIL);

  if (!activityLogTaskCreated) {
    report_line(TFT_RED, "Activity log task not running: cannot test");
    return;
  }
  if (checkRequested || checkRunning) {
    report_line(TFT_YELLOW, "%s", checkRunning ? "Testing sheets..." : "Waiting for Google to be ready...");
  }
  if (!result.tested) {
    return;
  }

  report_time(result.tested, when, sizeof(when));
  report_line(TFT_WHITE, "Tested %s: %u sheet(s)", when, result.count);
  if (result.listError[0]) {
    report_line(TFT_YELLOW, "Could not list shared files:");
    report_wrapped(TFT_YELLOW, result.listError);
  }

  for (uint8_t i = 0; i < result.count; i++) {
    const sheetInfo_t &sheet = result.sheet[i];
    const char        *role  = !strcmp(sheet.id, check_log_sheet_id())     ? " [IN USE]"
                             : !strcmp(sheet.id, GOOGLE_SPREADSHEET_ID_PROD) ? " [production]"
                             : !strcmp(sheet.id, GOOGLE_SPREADSHEET_ID_DEV)  ? " [development]" : "";

    report_line(sheet.problem[0] ? TFT_RED : TFT_GREEN, "%s %.36s%s", sheet.problem[0] ? "FAIL" : "OK",
                sheet.name[0] ? sheet.name : "(name unknown)", role);
    report_line(TFT_LIGHTGREY, "   ID %.20s...  %s", sheet.id, sheet.listed ? "shared" : "not in shared list");
    if (sheet.tabs[0]) {
      report_line(TFT_LIGHTGREY, "   Tabs: %s", sheet.tabs);
    }
    if (sheet.problem[0]) {
      report_wrapped(TFT_RED, sheet.problem);
    }
  }

}
