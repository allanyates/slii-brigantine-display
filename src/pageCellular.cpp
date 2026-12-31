// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "display.h"
#include "pageCellular.h"
#include "touch.h"
#include "pageDisplay.h"
#include "cellular.h"
#include "pageDisplayUtilities.h"
#include <TFT_eSPI.h>
#include <Timezone.h>


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PAGE_CELLULAR_ROW_Y(n)     (DISPLAY_HEADER_LINE_Y + DISPLAY_HEADER_LINE_SPACE_BELOW + ((n) - 1) * DISPLAY_LINE_INTERVAL)

// Two columns of label and value
#define PAGE_CELLULAR_COL_1_X      0
#define PAGE_CELLULAR_COL_2_X      115
#define PAGE_CELLULAR_COL_2_W      110
#define PAGE_CELLULAR_COL_3_X      232
#define PAGE_CELLULAR_COL_4_X      346      // Clear of "Last Connect:"
#define PAGE_CELLULAR_COL_4_W      (DISPLAY_LCD_WIDTH - PAGE_CELLULAR_COL_4_X)
#define PAGE_CELLULAR_SYS_X        330      // System values: its labels are shorter
#define PAGE_CELLULAR_SYS_W        (DISPLAY_LCD_WIDTH - PAGE_CELLULAR_SYS_X)

// LAN client table
#define PAGE_CELLULAR_NAME_X       0
#define PAGE_CELLULAR_NAME_W       235
#define PAGE_CELLULAR_IP_X         245
#define PAGE_CELLULAR_IP_W         140
#define PAGE_CELLULAR_LINK_X       395
#define PAGE_CELLULAR_LINK_W       (DISPLAY_LCD_WIDTH - PAGE_CELLULAR_LINK_X)

#define PAGE_CELLULAR_CELLS        32       // Most values on any one tab
#define PAGE_CELLULAR_TEXT_LEN     48
#define PAGE_CELLULAR_REFRESH_MS   500

// Signal strength bars. The tallest matches the height of DISPLAY_FONT capitals and digits
#define PAGE_CELLULAR_BARS         5
#define PAGE_CELLULAR_BAR_W        4
#define PAGE_CELLULAR_BAR_GAP      2
#define PAGE_CELLULAR_BAR_MAX_H   13
#define PAGE_CELLULAR_BAR_STEP     2       // Height difference between bars
#define PAGE_CELLULAR_BAR_BASE_Y  14       // Below the bottom of the bars, from the top of the row

static_assert(PAGE_CELLULAR_ROW_Y(11) <= DISPLAY_TAB_END_Y, "rows overlap the tabs");


// ####################################################################################################
// Constants
// ####################################################################################################

const char pageCellularHeaderText[]   = "Cellular";
const char cellularTab1Text[]         = "WAN";
const char cellularTab2Text[]         = "LAN";
const char cellularTab3Text[]         = "System";


// ####################################################################################################
// Global Variables
// ####################################################################################################

static char          cellShown[PAGE_CELLULAR_CELLS][PAGE_CELLULAR_TEXT_LEN];   // What is on screen
static uint8_t       cellNext;
static bool          cellRedraw;
static peplinkData_t pageData;
static uint32_t      pageRefreshMillis;


// ####################################################################################################
// Function Prototypes
// ####################################################################################################

static void display_page_cellular_tab_one  (const bool redraw);
static void display_page_cellular_tab_two  (const bool redraw);
static void display_page_cellular_tab_three(const bool redraw);


// ####################################################################################################
// Display Page Cellular
// ####################################################################################################

void display_page_cellular(const bool newPage) {

  bool newTab;

  if (newPage) {

    display_draw_header(pageCellularHeaderText);
    display_draw_button_menu_inactive();
    display_draw_tabs(cellularTab1Text,cellularTab2Text,cellularTab3Text,TABS_ONE_BUTTON);
    displayPageTab     = DISPLAY_PAGE_TAB_ONE;
    displayPageTabPrev = DISPLAY_PAGE_TAB_ONE;
  }

  newTab = false;
  if (displayPageTab != displayPageTabPrev) {
    displayPageTabPrev = displayPageTab;
    display_draw_tab_area_clear();
    newTab  = true;
  }

  if (newPage || newTab) {
    tab_select_render();
  }

  // Highlight menu button if it has been pressed
  // No need to un-highlight after a delay, as the page will be changing
  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  cellRedraw = newPage || newTab;
  if (!cellRedraw && ((millis() - pageRefreshMillis) < PAGE_CELLULAR_REFRESH_MS)) {
    return;
  }
  pageRefreshMillis = millis();

  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  // The router is only queried by the clock master
  if (clockMode != CLOCK_MASTER) {
    if (cellRedraw) {
      tft.drawString("Router information is shown on the clock master.", 0, PAGE_CELLULAR_ROW_Y(1));
    }
    return;
  }

  peplink_snapshot(pageData);
  cellNext = 0;

  switch (displayPageTab) {
    case DISPLAY_PAGE_TAB_ONE:
      display_page_cellular_tab_one(cellRedraw);
      break;
    case DISPLAY_PAGE_TAB_TWO:
      display_page_cellular_tab_two(cellRedraw);
      break;
    case DISPLAY_PAGE_TAB_THREE:
      display_page_cellular_tab_three(cellRedraw);
      break;
  }

}


// ####################################################################################################
// Drawing helpers
// ####################################################################################################

// Draw a value only if it differs from what is on screen. Cells must be drawn in the same order each time.
static void cell(const int16_t x, const uint8_t row, const int16_t width, const char *text, const uint16_t colour = TFT_WHITE) {

  char    fitted[PAGE_CELLULAR_TEXT_LEN];
  uint8_t i = cellNext++;

  if (i >= PAGE_CELLULAR_CELLS) {
    return;
  }

  snprintf(fitted, sizeof(fitted), "%s", text);
  for (size_t len = strlen(fitted); len && (tft.textWidth(fitted) > width); ) {
    fitted[--len] = 0;                               // Never run into the next column
  }

  if (!cellRedraw && !strcmp(cellShown[i], fitted)) {
    return;
  }
  strcpy(cellShown[i], fitted);

  tft.setTextColor(colour, TFT_BLACK);
  tft.setTextPadding(width);                         // Erases the previous, longer value
  tft.drawString(fitted, x, PAGE_CELLULAR_ROW_Y(row));
  tft.setTextPadding(0);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

}


static void cell_number(const int16_t x, const uint8_t row, const int16_t width, const bool valid,
                        const char *format, const double value) {

  char buffer[FORMATTED_VALUE_LEN] = "--";
  if (valid) {
    snprintf(buffer, sizeof(buffer), format, value);
  }
  cell(x, row, width, buffer);

}


// Signal level as 1 to 5 rising bars; those not reached are dim. Uses a cell slot, like cell()
static void cell_bars(const int16_t x, const uint8_t row, const int16_t width, const bool valid, const int level) {

  if (!valid) {
    cell(x, row, width, "--");
    return;
  }

  uint8_t i = cellNext++;
  if (i >= PAGE_CELLULAR_CELLS) {
    return;
  }

  char key[PAGE_CELLULAR_TEXT_LEN];
  snprintf(key, sizeof(key), "bars %d", level);
  if (!cellRedraw && !strcmp(cellShown[i], key)) {
    return;
  }
  strcpy(cellShown[i], key);

  const int16_t y = PAGE_CELLULAR_ROW_Y(row);
  tft.fillRect(x, y, width, PAGE_CELLULAR_BAR_BASE_Y, TFT_BLACK);      // Erase what was there

  for (uint8_t bar = 0; bar < PAGE_CELLULAR_BARS; bar++) {
    int16_t height = PAGE_CELLULAR_BAR_MAX_H - (PAGE_CELLULAR_BARS - 1 - bar) * PAGE_CELLULAR_BAR_STEP;
    tft.fillRect(x + bar * (PAGE_CELLULAR_BAR_W + PAGE_CELLULAR_BAR_GAP),
                 y + PAGE_CELLULAR_BAR_BASE_Y - height,
                 PAGE_CELLULAR_BAR_W, height, (bar < level) ? TFT_WHITE : TFT_DARKGREY);
  }

}


static void format_time(char *buffer, const size_t size, const uint32_t gmt) {

  Timezone *zone;

  if (!gmt) {
    snprintf(buffer, size, "--");
    return;
  }

  if (deviceDttm.dstSync == DST_SYNC_AUTO) {
    zone = timezones[deviceDttm.tzIdx];
  }
  else {
    zone = deviceDttm.dst ? timezonesDst[deviceDttm.tzIdx] : timezonesStd[deviceDttm.tzIdx];
  }

  time_t local = zone->toLocal((time_t)gmt);
  tm     parts;
  gmtime_r(&local, &parts);
  strftime(buffer, size, "%b %d %H:%M", &parts);

}


static void format_duration(char *buffer, const size_t size, const uint32_t seconds) {

  uint32_t days    = seconds / 86400;
  uint32_t hours   = (seconds / 3600) % 24;
  uint32_t minutes = (seconds / 60) % 60;

  if (days) {
    snprintf(buffer, size, "%lud %luh %lum", (unsigned long)days, (unsigned long)hours, (unsigned long)minutes);
  }
  else if (hours) {
    snprintf(buffer, size, "%luh %lum", (unsigned long)hours, (unsigned long)minutes);
  }
  else {
    snprintf(buffer, size, "%lum", (unsigned long)minutes);
  }

}


// Five rows: Connected, Since, Duration, Last Connect (when the previous one ended), Ago
static void history_labels(const int16_t x, const uint8_t row) {

  static const char *const labels[] = { "Connected:", "Since:", "Duration:", "Last Connect:", "Ago:" };
  for (uint8_t i = 0; i < 5; i++) {
    tft.drawString(labels[i], x, PAGE_CELLULAR_ROW_Y(row + i));
  }

}


static void history_values(const int16_t x, const uint8_t row, const int16_t width,
                           const linkHistory_t &h, const bool known) {

  char     buffer[FORMATTED_VALUE_LEN];
  uint32_t now = deviceDttm.dttmValid ? (uint32_t)rtcEsp.getEpoch() : 0;

  cell(x, row, width, !known ? "Unknown" : h.up ? "Yes" : "No", !known ? TFT_WHITE : h.up ? TFT_GREEN : TFT_ORANGE);

  format_time(buffer, sizeof(buffer), (known && h.up) ? h.since : 0);
  cell(x, row + 1, width, buffer);

  snprintf(buffer, sizeof(buffer), "--");
  if (known && h.up && h.since && (now >= h.since)) {
    format_duration(buffer, sizeof(buffer), now - h.since);
  }
  cell(x, row + 2, width, buffer);

  format_time(buffer, sizeof(buffer), h.lastEnd);
  cell(x, row + 3, width, buffer);

  snprintf(buffer, sizeof(buffer), "--");
  if (h.lastEnd && (now >= h.lastEnd)) {
    format_duration(buffer, sizeof(buffer), now - h.lastEnd);
  }
  cell(x, row + 4, width, buffer);

}


static const char *or_dashes(const bool valid, const char *text) {
  return (valid && text[0]) ? text : "--";
}


// ####################################################################################################
// Display Page Cellular - Tab One - WAN
// ####################################################################################################

static void display_page_cellular_tab_one(const bool redraw) {

  const peplinkData_t &d      = pageData;
  const bool           wan    = d.wanValid;
  const bool           signal = wan && d.signalValid;

  if (redraw) {
    static const char *const labels[] = { "Carrier:", "Country:", "Technology:", "Power Bars:",
                                          "RSSI (dBm):", "SINR (dB):", "RSRP (dBm):", "RSRQ (dB):" };
    for (uint8_t i = 0; i < 8; i++) {
      tft.drawString(labels[i], PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(i + 1));
    }
    history_labels(PAGE_CELLULAR_COL_3_X, 1);
    tft.drawString("WAN IP:", PAGE_CELLULAR_COL_3_X, PAGE_CELLULAR_ROW_Y(7));
    tft.drawString("Status:", PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(10));
  }

  cell(PAGE_CELLULAR_COL_2_X, 1, PAGE_CELLULAR_COL_2_W, or_dashes(wan, d.carrierName));
  cell(PAGE_CELLULAR_COL_2_X, 2, PAGE_CELLULAR_COL_2_W, or_dashes(wan, d.carrierCountry));
  cell(PAGE_CELLULAR_COL_2_X, 3, PAGE_CELLULAR_COL_2_W, or_dashes(wan, d.network));
  cell_bars  (PAGE_CELLULAR_COL_2_X, 4, PAGE_CELLULAR_COL_2_W, wan,    d.signalLevel);
  cell_number(PAGE_CELLULAR_COL_2_X, 5, PAGE_CELLULAR_COL_2_W, signal, "%.0f",      d.rssi);
  cell_number(PAGE_CELLULAR_COL_2_X, 6, PAGE_CELLULAR_COL_2_W, signal, "%.1f",      d.sinr);
  cell_number(PAGE_CELLULAR_COL_2_X, 7, PAGE_CELLULAR_COL_2_W, signal, "%.0f",      d.rsrp);
  cell_number(PAGE_CELLULAR_COL_2_X, 8, PAGE_CELLULAR_COL_2_W, signal, "%.1f",      d.rsrq);

  history_values(PAGE_CELLULAR_COL_4_X, 1, PAGE_CELLULAR_COL_4_W, d.cellular, wan);
  cell(PAGE_CELLULAR_COL_4_X, 7, PAGE_CELLULAR_COL_4_W, or_dashes(wan, d.wanIp));
  cell(PAGE_CELLULAR_COL_2_X, 10, DISPLAY_LCD_WIDTH - PAGE_CELLULAR_COL_2_X,
       !d.apiUp ? "Router not reachable" : or_dashes(wan, d.wanStatus));

}


// ####################################################################################################
// Display Page Cellular - Tab Two - LAN
// ####################################################################################################

static void display_page_cellular_tab_two(const bool redraw) {

  const peplinkData_t &d = pageData;
  char                 buffer[FORMATTED_VALUE_LEN] = "Clients: --";

  if (redraw) {
    tft.drawString("Router IP:",   PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(1));
    tft.drawString("Subnet Mask:", PAGE_CELLULAR_COL_3_X, PAGE_CELLULAR_ROW_Y(1));
    tft.drawString("IP Address",   PAGE_CELLULAR_IP_X,    PAGE_CELLULAR_ROW_Y(3));
    tft.drawString("Link",         PAGE_CELLULAR_LINK_X,  PAGE_CELLULAR_ROW_Y(3));
    tft.drawFastHLine(0, PAGE_CELLULAR_ROW_Y(4) - 3, DISPLAY_LCD_WIDTH, TFT_DARKGREY);
  }

  cell(PAGE_CELLULAR_COL_2_X - 20, 1, PAGE_CELLULAR_COL_2_W + 20, or_dashes(d.lanValid, d.lanIp));
  cell(PAGE_CELLULAR_COL_4_X,      1, PAGE_CELLULAR_COL_4_W,      or_dashes(d.lanValid, d.lanMask));

  if (d.clientsValid) {
    if (d.clientCount > PEPLINK_MAX_CLIENTS) {
      snprintf(buffer, sizeof(buffer), "Clients: %u (%u shown)", d.clientCount, PEPLINK_MAX_CLIENTS);
    }
    else {
      snprintf(buffer, sizeof(buffer), "Clients: %u", d.clientCount);
    }
  }
  cell(PAGE_CELLULAR_NAME_X, 3, PAGE_CELLULAR_NAME_W, buffer);

  for (uint8_t i = 0; i < PEPLINK_MAX_CLIENTS; i++) {
    bool used = d.clientsValid && (i < d.clientCount);
    cell(PAGE_CELLULAR_NAME_X, 4 + i, PAGE_CELLULAR_NAME_W, used ? d.client[i].name : "");
    cell(PAGE_CELLULAR_IP_X,   4 + i, PAGE_CELLULAR_IP_W,   used ? d.client[i].ip   : "");
    cell(PAGE_CELLULAR_LINK_X, 4 + i, PAGE_CELLULAR_LINK_W, !used ? "" : d.client[i].wireless ? "Wi-Fi" : "Wired");
  }

}


// ####################################################################################################
// Display Page Cellular - Tab Three - System
// ####################################################################################################

static void display_page_cellular_tab_three(const bool redraw) {

  const peplinkData_t &d  = pageData;
  const bool           up = d.apiUp;
  char                 buffer[FORMATTED_VALUE_LEN];

  if (redraw) {
    static const char *const labels[] = { "Model:", "Name:", "Hardware:", "Serial:", "Firmware:",
                                          "Uptime:", "CPU Load:", "LAN MAC:", "WAN MAC:" };
    history_labels(PAGE_CELLULAR_COL_1_X, 1);
    tft.drawString("eSIM Left:",  PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(7));
    tft.drawString("eSIM Until:", PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(8));
    tft.drawString("Care Until:", PAGE_CELLULAR_COL_1_X, PAGE_CELLULAR_ROW_Y(9));
    for (uint8_t i = 0; i < 9; i++) {
      tft.drawString(labels[i], PAGE_CELLULAR_COL_3_X, PAGE_CELLULAR_ROW_Y(i + 1));
    }
  }

  // Connection from this display to the router
  history_values(PAGE_CELLULAR_COL_2_X, 1, PAGE_CELLULAR_COL_2_W, d.router, true);

  // Subscriptions
  cell_number(PAGE_CELLULAR_COL_2_X, 7, PAGE_CELLULAR_COL_2_W, up && (d.esimLeftGb >= 0), "%.2f GB", d.esimLeftGb);
  cell(PAGE_CELLULAR_COL_2_X, 8, PAGE_CELLULAR_COL_2_W, or_dashes(up, d.esimExpiry));
  snprintf(buffer, sizeof(buffer), "--");
  if (up && d.careExpiry) {
    if (d.careActive) {
      time_t expiry = d.careExpiry;
      tm     parts;
      gmtime_r(&expiry, &parts);
      strftime(buffer, sizeof(buffer), "%b %d, %Y", &parts);
    }
    else {
      snprintf(buffer, sizeof(buffer), "Inactive");
    }
  }
  cell(PAGE_CELLULAR_COL_2_X, 9, PAGE_CELLULAR_COL_2_W, buffer);

  // The router itself
  cell(PAGE_CELLULAR_SYS_X, 1, PAGE_CELLULAR_SYS_W, or_dashes(up, d.model));
  cell(PAGE_CELLULAR_SYS_X, 2, PAGE_CELLULAR_SYS_W, or_dashes(up, d.routerName));
  cell(PAGE_CELLULAR_SYS_X, 3, PAGE_CELLULAR_SYS_W, or_dashes(up, d.hardwareRev));
  cell(PAGE_CELLULAR_SYS_X, 4, PAGE_CELLULAR_SYS_W, or_dashes(up, d.serial));
  cell(PAGE_CELLULAR_SYS_X, 5, PAGE_CELLULAR_SYS_W, or_dashes(up, d.firmware));
  snprintf(buffer, sizeof(buffer), "--");
  if (up && d.uptimeSeconds) {
    format_duration(buffer, sizeof(buffer), d.uptimeSeconds);
  }
  cell(PAGE_CELLULAR_SYS_X, 6, PAGE_CELLULAR_SYS_W, buffer);
  cell_number(PAGE_CELLULAR_SYS_X, 7, PAGE_CELLULAR_SYS_W, up && (d.cpuPercent >= 0), "%.0f%%", d.cpuPercent);
  cell(PAGE_CELLULAR_SYS_X, 8, PAGE_CELLULAR_SYS_W, or_dashes(up, d.lanMac));
  cell(PAGE_CELLULAR_SYS_X, 9, PAGE_CELLULAR_SYS_W, or_dashes(up, d.wanMac));

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_CELLULAR
// ####################################################################################################

void touch_page_cellular(const uint32_t xS,const uint32_t yS) {

  if (touch_tab(xS,yS)) {
    return;
  }

  return;

}

