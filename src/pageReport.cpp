#include <Arduino.h>
#include <stdarg.h>
#include <TFT_eSPI.h>
#include <Timezone.h>
#include "display.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"
#include "pageReport.h"
#include "googleCheck.h"
#include "victronScan.h"
#include "otaPush.h"

#define REPORT_AREA_Y      (DISPLAY_HEADER_LINE_Y + 3)
#define REPORT_LINE_H      19
#define REPORT_ROWS        12
#define REPORT_MAX_LINES   120
#define REPORT_LINE_LEN    72
#define REPORT_REFRESH_MS  1000

#define REPORT_TEST_X      0
#define REPORT_UP_X        (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define REPORT_DOWN_X      (2 * (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING))

typedef struct {
  uint16_t colour;
  char     text[REPORT_LINE_LEN];
} reportLine_t;

typedef enum { REPORT_NONE, REPORT_TEST, REPORT_UP, REPORT_DOWN } reportCommand_t;

static TFT_eSprite              reportSprite = TFT_eSprite(&tft);
static bool                     reportSpriteCreated;
static reportLine_t            *reportLines;        // PSRAM
static uint16_t                 reportCount;
static uint16_t                 reportTop;
static uint32_t                 reportDrawnMillis;
static volatile reportCommand_t reportCommand;      // Set by the touch task


void report_line(const uint16_t colour, const char *format, ...) {

  if (reportCount >= REPORT_MAX_LINES) {
    return;
  }
  va_list args;
  va_start(args, format);
  vsnprintf(reportLines[reportCount].text, REPORT_LINE_LEN, format, args);
  va_end(args);
  reportLines[reportCount++].colour = colour;

}


void report_time(const time_t epoch, char *text, const size_t size) {

  if (epoch < 1000000000L) {
    snprintf(text, size, "time not set");
    return;
  }
  Timezone *zone;
  if (deviceDttm.dstSync == DST_SYNC_AUTO) {
    zone = timezones[deviceDttm.tzIdx];
  }
  else {
    zone = deviceDttm.dst ? timezonesDst[deviceDttm.tzIdx] : timezonesStd[deviceDttm.tzIdx];
  }
  time_t local = zone->toLocal(epoch);
  tm     parts;
  gmtime_r(&local, &parts);
  strftime(text, size, "%b %d %H:%M:%S", &parts);

}


void report_duration(const uint32_t seconds, char *text, const size_t size) {

  snprintf(text, size, "%lud %02lu:%02lu:%02lu", (unsigned long)(seconds / 86400),
           (unsigned long)((seconds / 3600) % 24), (unsigned long)((seconds / 60) % 60),
           (unsigned long)(seconds % 60));

}


static void report_page(const bool newPage, const char *title, const char *testLabel,
                        void (*request)(void), void (*build)(void), void (*button)(void) = NULL,
                        void (*second)(void) = NULL, const char *secondLabel = "Up",
                        void (*third)(void) = NULL, const char *thirdLabel = "Down") {

  bool redraw = newPage;

  if (newPage) {
    if (!reportLines) {
      reportLines = (reportLine_t *)ps_malloc(REPORT_MAX_LINES * sizeof(reportLine_t));
    }
    if (!reportSpriteCreated) {
      reportSprite.setColorDepth(8);
      reportSpriteCreated = (reportSprite.createSprite(DISPLAY_LCD_WIDTH, REPORT_ROWS * REPORT_LINE_H) != NULL);
      reportSprite.setFreeFont(DISPLAY_FONT);
      reportSprite.setTextDatum(TL_DATUM);
    }
    reportTop     = 0;
    reportCommand = REPORT_NONE;
    display_draw_header(title);
    display_draw_button_menu_inactive();
    display_draw_button(testLabel, REPORT_TEST_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    display_draw_button(secondLabel, REPORT_UP_X,   DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    display_draw_button(thirdLabel, REPORT_DOWN_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    request();                                       // Fresh results each visit
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (!reportLines || !reportSpriteCreated) {
    return;
  }

  reportCommand_t command = reportCommand;
  reportCommand = REPORT_NONE;

  if (command == REPORT_TEST) {
    (button ? button : request)();
    reportTop = 0;
  }
  else if ((command == REPORT_UP) && second) {
    second();
    reportTop = 0;
  }
  else if (command == REPORT_UP) {
    reportTop = (reportTop > (REPORT_ROWS - 1)) ? reportTop - (REPORT_ROWS - 1) : 0;
  }
  else if ((command == REPORT_DOWN) && third) {
    third();
    reportTop = 0;
  }
  else if (command == REPORT_DOWN) {
    if ((reportTop + REPORT_ROWS) < reportCount) {
      reportTop += REPORT_ROWS - 1;
    }
  }

  if (redraw || (command != REPORT_NONE) || ((millis() - reportDrawnMillis) >= REPORT_REFRESH_MS)) {
    reportDrawnMillis = millis();
    reportCount       = 0;
    build();
    if (reportTop >= reportCount) {
      reportTop = 0;
    }
    reportSprite.fillSprite(TFT_BLACK);
    for (uint16_t row = 0; (row < REPORT_ROWS) && ((reportTop + row) < reportCount); row++) {
      reportSprite.setTextColor(reportLines[reportTop + row].colour);
      reportSprite.drawString(reportLines[reportTop + row].text, 0, row * REPORT_LINE_H);
    }
    reportSprite.pushSprite(0, REPORT_AREA_Y);
  }

}


void display_page_google(const bool newPage) {
  report_page(newPage, "Google Sheets", "Test", google_check_request, google_check_report);
}


void display_page_victron(const bool newPage) {
  report_page(newPage, "Victron CCGX", "Scan", victron_scan_request, victron_scan_report);
}


void display_page_update(const bool newPage) {
  // A slave shows progress here; opening it must never start a transfer
  bool master = (clockMode == CLOCK_MASTER);
  report_page(newPage, "Firmware Update", master ? "Slaves" : "-",
              master ? ota_check_request : +[]() {}, ota_report,
              master ? ota_push_request  : +[]() {},
              master ? ota_fire_request  : +[]() {}, master ? "Fire" : "-",
              master ? ota_station_request : +[]() {}, master ? "Stations" : "-");
}


void touch_page_report(const uint32_t xS, const uint32_t yS) {

  if (yS <= DISPLAY_BUTTON_MENU_Y) {
    return;
  }
  if (xS < (REPORT_TEST_X + DISPLAY_BUTTON_WIDTH)) {
    reportCommand = REPORT_TEST;
  }
  else if ((xS >= REPORT_UP_X) && (xS < (REPORT_UP_X + DISPLAY_BUTTON_WIDTH))) {
    reportCommand = REPORT_UP;
  }
  else if ((xS >= REPORT_DOWN_X) && (xS < (REPORT_DOWN_X + DISPLAY_BUTTON_WIDTH))) {
    reportCommand = REPORT_DOWN;
  }

}
