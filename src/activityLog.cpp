// ####################################################################################################
// Header Includes
// ####################################################################################################

#include "activityLog.h"
#include "google.h"
#include "display.h"
#include "memory.h"
#include "logStore.h"
#include "googleCheck.h"
#include <Timezone.h>
#include <ESP_Google_Sheet_Client.h>
#include <RTClib.h>                  // https://github.com/adafruit/RTClib


// ####################################################################################################
// Definitions
// ####################################################################################################

#define ACTIVITY_LOG_QUEUE_SIZE        100
#define ACTIVITY_LOG_TASK_INTERVAL_MS  5000

// New entries are inserted at the top of the sheet.
#define ACTIVITY_LOG_HEADER_ROWS       0   // Rows to keep above the newest entry (1 if the sheet has a title row)
// Numeric ID of the tab: the number after "gid=" in the browser's address bar (the first tab is normally 0)
#define ACTIVITY_LOG_SHEET_ID_PROD     0
#define ACTIVITY_LOG_SHEET_ID_DEV      0


// ####################################################################################################
// Global Variables
// ####################################################################################################

TaskHandle_t  activityLogTaskHndl;
bool          activityLogTaskCreated;
QueueHandle_t activityLogQueue;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

void activity_log_task(void * parameter);
static bool activity_log_insert(const char *spreadsheetId, const int32_t sheetId,
                                const char *timeText, const char *entryText);


// ####################################################################################################
// Configure activity log
// ####################################################################################################

void activity_log_configure(void) {

  char       logBuf[LOG_BUF_LEN];
  BaseType_t xRc;

  message_log(INFO, "Configuring activity log...");

  activityLogTaskCreated = false;

  activityLogQueue = psram_queue_create(ACTIVITY_LOG_QUEUE_SIZE, sizeof(activityLog_t));

  if (activityLogQueue == NULL)  {
    message_log(WARN, "...Failed to create activity log queue");
    message_log(WARN, "...Not creating activity log task");
    return;
  }

  message_log(INFO, "...Activity log queue created successfully");

  xRc = xTaskCreatePinnedToCore(
          activity_log_task,
          "ActivityLog",
          10000,                    // Also runs the Google sheet tests
          NULL,
          1,
          &activityLogTaskHndl,
          1);

  if (xRc != pdPASS ) {
    snprintf(logBuf, sizeof(logBuf), "...Failed to create activity log task: %d", xRc);
    message_log(WARN, logBuf);
    return;
  }

  activityLogTaskCreated = true;

  message_log(INFO, "...Activity log task configured successfully");

}


// ####################################################################################################
// Log activity
// ####################################################################################################

void activity_log(const activityText_t actText) {

  activityLog_t activityLog;
  DateTime      dateTimeGmt;
  time_t        timeGmt;

  dateTimeGmt = rtcEsp.getEpoch();
  timeGmt     = dateTimeGmt.unixtime();

  activityLog.activityTimeGmt = timeGmt;

  strncpy(activityLog.activityText, actText, sizeof(activityLog.activityText));
  activityLog.activityText[sizeof(activityLog.activityText) - 1] = 0;

  log_store_add(LOG_STORE_ACTIVITY, (uint32_t)timeGmt, INFO, activityLog.activityText);   // For the Logs page

  if (activityLogTaskCreated) {
    if (!xQueueSend(activityLogQueue, (void *)&activityLog, 0)) {
      message_log(WARN, "Failed to send activity log to queue");
    }
  }
  else if (clockMode == CLOCK_SLAVE) {

    // Only the clock master keeps the log, so forward the entry to it
    msgData_t msgData = {};
    msgData.msgType                     = MSG_TYPE_ACTIVITY;
    msgData.msgActivity.activityTimeGmt = timeGmt;
    strncpy(msgData.msgActivity.activityText, actText, sizeof(msgData.msgActivity.activityText) - 1);
    brignet::send(msgData);

  }

}


// ####################################################################################################
// Insert one entry at the top of the sheet
// ####################################################################################################

// The row is inserted and filled by a single request, which Google applies completely or not at all
static bool activity_log_insert(const char *spreadsheetId, const int32_t sheetId,
                                const char *timeText, const char *entryText) {

  FirebaseJson      response;
  FirebaseJson      insertRow;
  FirebaseJson      fillRow;
  FirebaseJsonArray requests;

  insertRow.set("insertDimension/range/sheetId",    sheetId);
  insertRow.set("insertDimension/range/dimension",  "ROWS");
  insertRow.set("insertDimension/range/startIndex", ACTIVITY_LOG_HEADER_ROWS);
  insertRow.set("insertDimension/range/endIndex",   ACTIVITY_LOG_HEADER_ROWS + 1);
  insertRow.set("insertDimension/inheritFromBefore", false);  // Format like a data row, not the title

  fillRow.set("updateCells/start/sheetId",     sheetId);
  fillRow.set("updateCells/start/rowIndex",    ACTIVITY_LOG_HEADER_ROWS);
  fillRow.set("updateCells/start/columnIndex", 0);
  fillRow.set("updateCells/fields",            "userEnteredValue");
  // stringValue: text is stored as written, even if it starts with "="
  fillRow.set("updateCells/rows/[0]/values/[0]/userEnteredValue/stringValue", timeText);
  fillRow.set("updateCells/rows/[0]/values/[1]/userEnteredValue/stringValue", entryText);

  requests.add(insertRow);
  requests.add(fillRow);

  return GSheet.batchUpdate(&response, spreadsheetId, &requests);

}


// ####################################################################################################
// Activity Log Task
// ####################################################################################################

void activity_log_task(void * parameter) {

  activityLog_t activityLog;
  char          logBuf[LOG_BUF_LEN];
  bool          success;
  tm            *timeInfoLocal;
  char          tBuff[25];
  Timezone*     timeZonePtr;
  time_t        timeLocal;

  for (;;) {

    google_check_service();       // Sheet tests asked for by the Google page

    if (xQueuePeek(activityLogQueue, &(activityLog), 0)) {

      if (googleReady) {

        if (xQueueReceive(activityLogQueue, &(activityLog), portMAX_DELAY)) {

          if (deviceDttm.dstSync == DST_SYNC_AUTO) {
            timeZonePtr = timezones[deviceDttm.tzIdx];
          }
          else {
            if (deviceDttm.dst) {
              timeZonePtr = timezonesDst[deviceDttm.tzIdx];
            }
            else {
              timeZonePtr = timezonesStd[deviceDttm.tzIdx];
            }
          }

          // Calculate time in local timezone including DST
          timeLocal = (*timeZonePtr).toLocal(activityLog.activityTimeGmt, &tcr);

          // Parse current date/time
          timeInfoLocal = gmtime(&timeLocal);

          strftime(tBuff, 25, "%Y-%m-%d %H:%M:%S ", timeInfoLocal);

          if (deviceDttm.dstSync == DST_SYNC_AUTO) {
            if ((*timeZonePtr).locIsDST(timeLocal)) {
              strcat(tBuff, tzNameShortDST[deviceDttm.tzIdx]);
            }
            else {
              strcat(tBuff, tzNameShort[deviceDttm.tzIdx]);
            }
          }
          else {
            if (deviceDttm.dst) {
              strcat(tBuff, tzNameShortDST[deviceDttm.tzIdx]);
            }
            else {
              strcat(tBuff, tzNameShort[deviceDttm.tzIdx]);
            }
          }

          activityLog.activityText[sizeof(activityLog.activityText) - 1] = 0;

          success = false;
          switch(environment) {
            case ENVIRONMENT_PRODUCTION:
              success = activity_log_insert(GOOGLE_SPREADSHEET_ID_PROD, ACTIVITY_LOG_SHEET_ID_PROD,
                                            tBuff, activityLog.activityText);
              break;
            case ENVIRONMENT_DEVELOPMENT:
              success = activity_log_insert(GOOGLE_SPREADSHEET_ID_DEV, ACTIVITY_LOG_SHEET_ID_DEV,
                                            tBuff, activityLog.activityText);
              break;
          }
          google_check_log_result(success);
          if (!success) {
            snprintf(logBuf, sizeof(logBuf), "Google error: %s", GSheet.errorReason().c_str());
            message_log(WARN, logBuf);
          }
        }
      }
    }

    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(ACTIVITY_LOG_TASK_INTERVAL_MS));   // A test request ends the wait

  }

}


// ####################################################################################################
// Process received activity UDP packet
// ####################################################################################################

void udp_data_activity_packet_process(const msgActivity_t msgActivity) {

  activityLog_t activityLog;
  char          logBuf[255];

  activityLog.activityTimeGmt = msgActivity.activityTimeGmt;

  strncpy(activityLog.activityText, msgActivity.activityText, sizeof(activityLog.activityText));
  activityLog.activityText[sizeof(activityLog.activityText) - 1] = 0;

  log_store_add(LOG_STORE_ACTIVITY, (uint32_t)activityLog.activityTimeGmt, INFO, activityLog.activityText);

  if (activityLogTaskCreated) {
    if (!xQueueSend(activityLogQueue, (void *)&activityLog, 0)) {
      message_log(WARN, "Failed to send activity log to queue");
    }
  }

}