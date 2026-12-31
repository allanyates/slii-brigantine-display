// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Timezone.h>
#include "pageLog.h"
#include "logStore.h"
#include "display.h"
#include "pageDisplay.h"
#include "pageDisplayUtilities.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_LOG_AREA_Y         (DISPLAY_HEADER_LINE_Y + 3)
#define PAGE_LOG_LINE_H         19
#define PAGE_LOG_ROWS           12
#define PAGE_LOG_AREA_H         (PAGE_LOG_ROWS * PAGE_LOG_LINE_H)
#define PAGE_LOG_WRAP_MAX       3       // Screen rows for one long entry
#define PAGE_LOG_INDENT         14      // Continuation rows
#define PAGE_LOG_REFRESH_MS     250
#define PAGE_LOG_STATUS_X       150
#define PAGE_LOG_STATUS_W       180

#define PAGE_LOG_SYSTEM_X       0
#define PAGE_LOG_ACTIVITY_X     (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING)
#define PAGE_LOG_OLDER_X        (2 * (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING))
#define PAGE_LOG_NEWER_X        (3 * (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING))
#define PAGE_LOG_LATEST_X       (4 * (DISPLAY_BUTTON_WIDTH + DISPLAY_BUTTON_SPACING))

static_assert(PAGE_LOG_AREA_Y + PAGE_LOG_AREA_H <= DISPLAY_BUTTON_MENU_Y, "log rows overlap the buttons");
static_assert(PAGE_LOG_LATEST_X + DISPLAY_BUTTON_WIDTH < DISPLAY_BUTTON_MENU_X, "buttons overlap Menu");

typedef enum {LOG_COMMAND_NONE, LOG_COMMAND_SYSTEM, LOG_COMMAND_ACTIVITY,
              LOG_COMMAND_OLDER, LOG_COMMAND_NEWER, LOG_COMMAND_LATEST } logCommand_t;


// ####################################################################################################
// Global Variables
// ####################################################################################################

static TFT_eSprite           logSprite = TFT_eSprite(&tft);   // In PSRAM: redraws without flicker
static bool                  logSpriteCreated;
static logStoreId_t          logShown = LOG_STORE_SYSTEM;
static logView_t             logView  = { true, 0 };
static volatile logCommand_t logCommand;                      // Set by the touch task
static uint32_t              logDrawnNext;
static uint32_t              logRefreshMillis;


// ####################################################################################################
// One entry as screen rows
// ####################################################################################################

static void log_format(const logEntry_t &e, char *line, const size_t size) {

  char stamp[24];

  if (e.epoch < 1000000000UL) {                 // Clock not set yet
    snprintf(stamp, sizeof(stamp), "+%lus", (unsigned long)(e.millis / 1000));
  }
  else {
    Timezone *zone;
    if (deviceDttm.dstSync == DST_SYNC_AUTO) {
      zone = timezones[deviceDttm.tzIdx];
    }
    else {
      zone = deviceDttm.dst ? timezonesDst[deviceDttm.tzIdx] : timezonesStd[deviceDttm.tzIdx];
    }
    time_t local = zone->toLocal((time_t)e.epoch);
    tm     parts;
    gmtime_r(&local, &parts);
    strftime(stamp, sizeof(stamp), (logShown == LOG_STORE_SYSTEM) ? "%H:%M:%S" : "%b %d %H:%M", &parts);
  }

  snprintf(line, size, "%s  %s", stamp, e.text);

}


// ####################################################################################################
// Break an entry into rows that fit the screen, at spaces where possible. Draws them if y >= 0.
// ####################################################################################################

static uint32_t log_wrap(const uint32_t number, const int32_t y) {

  static logEntry_t e;                          // Only the display task runs this
  char              line[LOG_ENTRY_TEXT_LEN + 24];
  char              row[sizeof(line)];
  uint32_t          rows = 0;

  if (!log_store_get(logShown, number, e)) {
    return 1;
  }
  log_format(e, line, sizeof(line));

  uint16_t colour = (e.severity == ERROR) ? TFT_RED : (e.severity == WARN) ? TFT_YELLOW : TFT_WHITE;
  const char *rest = line;

  while (*rest && (rows < PAGE_LOG_WRAP_MAX)) {
    int16_t indent = rows ? PAGE_LOG_INDENT : 0;
    size_t  take   = 0;
    size_t  space  = 0;

    while (rest[take]) {
      row[take]     = rest[take];
      row[take + 1] = 0;
      if (logSprite.textWidth(row) > (DISPLAY_LCD_WIDTH - indent)) {
        break;
      }
      if (rest[take] == ' ') {
        space = take;
      }
      take++;
    }
    if (rest[take] && (space > (take / 2))) {
      take = space + 1;
    }
    if (!take) {
      take = 1;
    }

    if (y >= 0) {
      memcpy(row, rest, take);
      row[take] = 0;
      logSprite.setTextColor(colour);
      logSprite.drawString(row, indent, y + rows * PAGE_LOG_LINE_H);
    }
    rest += take;
    rows++;
  }

  return rows ? rows : 1;

}


// ####################################################################################################
// Count log rows
// ####################################################################################################

static uint32_t log_rows(const uint32_t number) {
  return log_wrap(number, -1);
}


// ####################################################################################################
// Draw the visible part of the log
// ####################################################################################################

static void log_draw(void) {

  uint32_t oldest, next;
  char     status[32];

  log_store_bounds(logShown, oldest, next);
  logDrawnNext = next;

  logRange_t range = log_view_range(logView, oldest, next, PAGE_LOG_ROWS, log_rows);

  logSprite.fillSprite(TFT_BLACK);
  int32_t y = 0;
  for (uint32_t n = range.start; n < range.end; n++) {
    y += log_wrap(n, y) * PAGE_LOG_LINE_H;
  }
  if (range.start == range.end) {
    logSprite.setTextColor(TFT_WHITE);
    logSprite.drawString("Nothing logged yet", 0, 0);
  }
  logSprite.pushSprite(0, PAGE_LOG_AREA_Y);

  // Which log, and where in it
  if (logView.follow) {
    snprintf(status, sizeof(status), "Live");
  }
  else {
    snprintf(status, sizeof(status), "%lu-%lu of %lu", (unsigned long)(range.start - oldest + 1),
             (unsigned long)(range.end - oldest), (unsigned long)(next - oldest));
  }
  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(logView.follow ? TFT_GREEN : TFT_ORANGE, TFT_BLACK);
  tft.setTextPadding(PAGE_LOG_STATUS_W);
  tft.drawString(status, PAGE_LOG_STATUS_X, 3);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

}


// ####################################################################################################
// Draw log buttons
// ####################################################################################################

static void log_draw_buttons(void) {

  display_draw_button("System",   PAGE_LOG_SYSTEM_X,   DISPLAY_BUTTON_MENU_Y,
                      (logShown == LOG_STORE_SYSTEM)   ? BUTTON_STATE_GREEN : BUTTON_STATE_INACTIVE);
  display_draw_button("Activity", PAGE_LOG_ACTIVITY_X, DISPLAY_BUTTON_MENU_Y,
                      (logShown == LOG_STORE_ACTIVITY) ? BUTTON_STATE_GREEN : BUTTON_STATE_INACTIVE);
  display_draw_button("Older",    PAGE_LOG_OLDER_X,    DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
  display_draw_button("Newer",    PAGE_LOG_NEWER_X,    DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
  display_draw_button("Latest",   PAGE_LOG_LATEST_X,   DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);

}


// ####################################################################################################
// Display Page Log
// ####################################################################################################

void display_page_log(const bool newPage) {

  bool redraw = newPage;

  if (newPage) {
    if (!logSpriteCreated) {
      logSprite.setColorDepth(8);
      logSpriteCreated = (logSprite.createSprite(DISPLAY_LCD_WIDTH, PAGE_LOG_AREA_H) != NULL);
      logSprite.setFreeFont(DISPLAY_FONT);
      logSprite.setTextDatum(TL_DATUM);
    }
    logView.follow = true;
    logCommand     = LOG_COMMAND_NONE;
    display_draw_header("Logs");
    display_draw_button_menu_inactive();
    log_draw_buttons();
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (!logSpriteCreated) {
    if (newPage) {
      tft.drawString("Not enough memory to show the log", 0, PAGE_LOG_AREA_Y);
    }
    return;
  }

  logCommand_t command = logCommand;
  logCommand = LOG_COMMAND_NONE;

  if (command != LOG_COMMAND_NONE) {
    uint32_t oldest, next;
    log_store_bounds(logShown, oldest, next);
    switch (command) {
      case LOG_COMMAND_SYSTEM:
      case LOG_COMMAND_ACTIVITY:
        logShown       = (command == LOG_COMMAND_SYSTEM) ? LOG_STORE_SYSTEM : LOG_STORE_ACTIVITY;
        logView.follow = true;
        log_draw_buttons();
        break;
      case LOG_COMMAND_OLDER:
        log_view_older(logView, oldest, next, PAGE_LOG_ROWS, log_rows);
        break;
      case LOG_COMMAND_NEWER:
        log_view_newer(logView, oldest, next, PAGE_LOG_ROWS, log_rows);
        break;
      default:
        logView.follow = true;
        break;
    }
    redraw = true;
  }

  // Scroll as new lines arrive
  if (!redraw && ((millis() - logRefreshMillis) >= PAGE_LOG_REFRESH_MS)) {
    uint32_t oldest, next;
    log_store_bounds(logShown, oldest, next);
    redraw = logView.follow ? (next != logDrawnNext) : (oldest >= logView.end);
  }

  if (redraw) {
    logRefreshMillis = millis();
    log_draw();
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_LOG
// ####################################################################################################

void touch_page_log(const uint32_t xS,const uint32_t yS) {

  // Nothing is logged here: it would add to the log being read
  if (yS <= DISPLAY_BUTTON_MENU_Y) {
    return;
  }

  const struct {
    uint16_t     x;
    logCommand_t command;
  } buttons[] = {
    { PAGE_LOG_SYSTEM_X, LOG_COMMAND_SYSTEM }, { PAGE_LOG_ACTIVITY_X, LOG_COMMAND_ACTIVITY },
    { PAGE_LOG_OLDER_X,  LOG_COMMAND_OLDER  }, { PAGE_LOG_NEWER_X,    LOG_COMMAND_NEWER    },
    { PAGE_LOG_LATEST_X, LOG_COMMAND_LATEST }
  };

  for (const auto &button : buttons) {
    if ((xS >= button.x) && (xS < (uint32_t)(button.x + DISPLAY_BUTTON_WIDTH))) {
      logCommand = button.command;
      return;
    }
  }

}
