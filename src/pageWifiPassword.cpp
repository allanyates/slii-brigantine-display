// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include "pageWifiPassword.h"
#include "pageWifi.h"
#include "display.h"
#include "pageDisplayUtilities.h"
#include "pageDisplay.h"
#include "wifiDisplay.h"
#include "wifiStore.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

#define PASSWORD_TOP_Y          (DISPLAY_HEADER_LINE_Y + 3)
#define PASSWORD_FIELD_Y        56
#define PASSWORD_FIELD_W        235
#define PASSWORD_FIELD_H        30
#define PASSWORD_SHOW_X         245
#define PASSWORD_FORGET_X       327
#define PASSWORD_BACK_X         409
#define PASSWORD_SHIFT_X        0
#define PASSWORD_SYMBOL_X       82
#define PASSWORD_SPACE_X        164
#define PASSWORD_DELETE_X       246
#define PASSWORD_JOIN_X         328      // Ends before the Menu button

static_assert(KEYBOARD_Y + KEYBOARD_ROWS * KEYBOARD_PITCH_Y <= DISPLAY_BUTTON_MENU_Y, "keys overlap the buttons");
static_assert(PASSWORD_TOP_Y + DISPLAY_BUTTON_HEIGHT <= KEYBOARD_Y, "top buttons overlap the keys");
static_assert(PASSWORD_JOIN_X + DISPLAY_BUTTON_WIDTH < DISPLAY_BUTTON_MENU_X, "Join overlaps Menu");


// ####################################################################################################
// Global Variables
// ####################################################################################################

static char             passwordSsid[WIFI_STORE_SSID_LEN];
static char             passwordText[WIFI_STORE_PASS_LEN];
static bool             passwordOpen;
static bool             passwordShow;
static wifiKnown_t      passwordKnown;
static keyboardLayer_t  passwordLayer;
static volatile bool    passwordKeysRedraw;
static volatile bool    passwordFieldRedraw;


// ####################################################################################################
// Prepare the page for a network
// ####################################################################################################

void wifi_password_open(const char *ssid, const bool open) {

  memset(passwordText, 0, sizeof(passwordText));
  snprintf(passwordSsid, sizeof(passwordSsid), "%s", ssid);
  passwordOpen  = open;
  passwordShow  = false;
  passwordKnown = wifi_network_known(ssid);
  passwordLayer = KEYBOARD_LOWER;

}


// WPA passwords have at least 8 characters. Empty means "use the one already known"
static bool password_can_join(void) {

  size_t len = strlen(passwordText);
  return passwordOpen || (len >= 8) || ((len == 0) && (passwordKnown != WIFI_KNOWN_NONE));

}


// ####################################################################################################
// Drawing
// ####################################################################################################

static void password_draw_field(void) {

  char   shown[WIFI_STORE_PASS_LEN];
  size_t len = strlen(passwordText);
  char  *tail;

  tft.fillRect(0, PASSWORD_FIELD_Y, PASSWORD_FIELD_W, PASSWORD_FIELD_H, TFT_BLACK);
  tft.drawRect(0, PASSWORD_FIELD_Y, PASSWORD_FIELD_W, PASSWORD_FIELD_H, TFT_WHITE);
  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(ML_DATUM);

  snprintf(shown, sizeof(shown), "%s", passwordText);
  if (!passwordShow && (len > 1)) {
    memset(shown, '*', len - 1);                 // The last character stays visible as feedback
  }
  tail = shown;                                  // Long passwords show their end
  while (*tail && (tft.textWidth(tail) > (PASSWORD_FIELD_W - 10))) {
    tail++;
  }

  if (len) {
    tft.drawString(tail, 5, PASSWORD_FIELD_Y + PASSWORD_FIELD_H / 2);
  }
  else {
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.drawString(passwordOpen ? "Open network" :
                   (passwordKnown != WIFI_KNOWN_NONE) ? "Password already known" : "Enter password",
                   5, PASSWORD_FIELD_Y + PASSWORD_FIELD_H / 2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
  }
  tft.setTextDatum(TL_DATUM);

  display_draw_button(passwordShow ? "Hide" : "Show", PASSWORD_SHOW_X, PASSWORD_TOP_Y, BUTTON_STATE_INACTIVE);
  display_draw_button("Join", PASSWORD_JOIN_X, DISPLAY_BUTTON_MENU_Y,
                      password_can_join() ? BUTTON_STATE_GREEN : BUTTON_STATE_GREY);

}


static void password_draw_keys(void) {

  char key[2] = {0, 0};

  tft.setFreeFont(DISPLAY_FONT);
  tft.setTextDatum(MC_DATUM);

  for (uint8_t row = 0; row < KEYBOARD_ROWS; row++) {
    for (uint8_t col = 0; col < KEYBOARD_COLS; col++) {
      uint16_t x = col * KEYBOARD_KEY_W;
      uint16_t y = KEYBOARD_Y + row * KEYBOARD_PITCH_Y;
      key[0] = keyboardRows[passwordLayer][row][col];
      tft.fillRect(x, y, KEYBOARD_KEY_W, KEYBOARD_KEY_H, TFT_BLACK);
      if (key[0] != ' ') {
        tft.drawRoundRect(x + 1, y, KEYBOARD_KEY_W - 2, KEYBOARD_KEY_H, DISPLAY_BUTTON_RADIUS, TFT_WHITE);
        tft.drawString(key, x + KEYBOARD_KEY_W / 2, y + KEYBOARD_KEY_H / 2);
      }
    }
  }
  tft.setTextDatum(TL_DATUM);

  display_draw_button((passwordLayer == KEYBOARD_UPPER) ? "abc" : "ABC", PASSWORD_SHIFT_X,
                      DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
  display_draw_button((passwordLayer == KEYBOARD_SYMBOLS) ? "abc" : "#+=", PASSWORD_SYMBOL_X,
                      DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);

}


// ####################################################################################################
// Display Page Wi-Fi Password
// ####################################################################################################

void display_page_wifi_password(const bool newPage) {

  if (newPage) {
    display_draw_header("Wi-Fi Password");
    display_draw_button_menu_inactive();
    tft.setFreeFont(DISPLAY_FONT);
    tft.drawString(passwordSsid, 0, PASSWORD_TOP_Y + 4);
    if (passwordKnown == WIFI_KNOWN_SAVED) {
      display_draw_button("Forget", PASSWORD_FORGET_X, PASSWORD_TOP_Y, BUTTON_STATE_INACTIVE);
    }
    display_draw_button("Back",  PASSWORD_BACK_X,   PASSWORD_TOP_Y,        BUTTON_STATE_INACTIVE);
    display_draw_button("Space", PASSWORD_SPACE_X,  DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    display_draw_button("Del",   PASSWORD_DELETE_X, DISPLAY_BUTTON_MENU_Y, BUTTON_STATE_INACTIVE);
    passwordKeysRedraw  = true;
    passwordFieldRedraw = true;
  }

  if (buttonMenuActive) {
    display_draw_button_menu_active();
  }

  if (passwordKeysRedraw) {
    passwordKeysRedraw = false;
    password_draw_keys();
  }

  if (passwordFieldRedraw) {
    passwordFieldRedraw = false;
    password_draw_field();
  }

}


// ####################################################################################################
// Check for button touched - DISPLAY_PAGE_WIFI_PASSWORD
// ####################################################################################################

static bool password_in_button(const uint32_t xS, const uint32_t yS, const uint16_t x, const uint16_t y) {

  return (xS > x) && (xS < (uint32_t)(x + DISPLAY_BUTTON_WIDTH)) &&
         (yS > y) && (yS < (uint32_t)(y + DISPLAY_BUTTON_HEIGHT));

}


static void password_type(const char c) {

  size_t len = strlen(passwordText);
  if (len < (sizeof(passwordText) - 1)) {
    passwordText[len + 1] = 0;
    passwordText[len]     = c;
    passwordFieldRedraw   = true;
  }

}


static void password_leave(const displayPage_t page) {

  memset(passwordText, 0, sizeof(passwordText));   // Do not keep it in memory
  displayPage = page;

}


void touch_page_wifi_password(const uint32_t xS,const uint32_t yS) {

  char c = keyboard_hit(passwordLayer, xS, yS);
  if (c && (yS < DISPLAY_BUTTON_MENU_Y)) {
    password_type(c);
    return;
  }

  if (password_in_button(xS, yS, PASSWORD_BACK_X, PASSWORD_TOP_Y)) {
    password_leave(DISPLAY_PAGE_WIFI_SELECT);
  }
  else if (password_in_button(xS, yS, PASSWORD_SHOW_X, PASSWORD_TOP_Y)) {
    passwordShow        = !passwordShow;
    passwordFieldRedraw = true;
  }
  else if ((passwordKnown == WIFI_KNOWN_SAVED) && password_in_button(xS, yS, PASSWORD_FORGET_X, PASSWORD_TOP_Y)) {
    message_log(INFO, "...Wi-Fi forget touched");
    if (wifi_forget_request(passwordSsid)) {
      password_leave(DISPLAY_PAGE_WIFI_STATION);
    }
  }
  else if (password_in_button(xS, yS, PASSWORD_SHIFT_X, DISPLAY_BUTTON_MENU_Y)) {
    passwordLayer      = (passwordLayer == KEYBOARD_UPPER) ? KEYBOARD_LOWER : KEYBOARD_UPPER;
    passwordKeysRedraw = true;
  }
  else if (password_in_button(xS, yS, PASSWORD_SYMBOL_X, DISPLAY_BUTTON_MENU_Y)) {
    passwordLayer      = (passwordLayer == KEYBOARD_SYMBOLS) ? KEYBOARD_LOWER : KEYBOARD_SYMBOLS;
    passwordKeysRedraw = true;
  }
  else if (password_in_button(xS, yS, PASSWORD_SPACE_X, DISPLAY_BUTTON_MENU_Y)) {
    password_type(' ');
  }
  else if (password_in_button(xS, yS, PASSWORD_DELETE_X, DISPLAY_BUTTON_MENU_Y)) {
    size_t len = strlen(passwordText);
    if (len) {
      passwordText[len - 1] = 0;
      passwordFieldRedraw   = true;
    }
  }
  else if (password_in_button(xS, yS, PASSWORD_JOIN_X, DISPLAY_BUTTON_MENU_Y) && password_can_join()) {
    message_log(INFO, "...Wi-Fi join touched");
    const char *pass = passwordOpen ? "" : (passwordText[0] ? passwordText : NULL);
    if (wifi_join_request(passwordSsid, pass)) {
      password_leave(DISPLAY_PAGE_WIFI_STATION);   // The result is shown there
    }
  }

}
