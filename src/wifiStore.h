// Saved networks and keyboard layout. No Arduino dependencies, so it can be tested on a PC.
#ifndef WIFI_STORE_H
#define WIFI_STORE_H
#include <stdint.h>
#include <string.h>

#define WIFI_STORE_VERSION   1
#define WIFI_STORE_MAX       8      // Saved networks; the least recently joined is dropped
#define WIFI_STORE_SSID_LEN  33     // 32 characters + null
#define WIFI_STORE_PASS_LEN  64     // 63 characters + null

typedef struct {
  char ssid[WIFI_STORE_SSID_LEN];
  char pass[WIFI_STORE_PASS_LEN];   // Empty for an open network
} wifiSaved_t;

// Stored in NVS as one blob. Entry 0 is the most recently joined.
typedef struct {
  uint8_t     version;
  uint8_t     count;
  wifiSaved_t net[WIFI_STORE_MAX];
} wifiStore_t;

inline void wifi_store_clear(wifiStore_t &s) {
  memset(&s, 0, sizeof(s));
  s.version = WIFI_STORE_VERSION;
}

// Check what came back from NVS before trusting it
inline bool wifi_store_valid(wifiStore_t &s) {
  if ((s.version != WIFI_STORE_VERSION) || (s.count > WIFI_STORE_MAX)) {
    return false;
  }
  for (uint8_t i = 0; i < s.count; i++) {
    s.net[i].ssid[WIFI_STORE_SSID_LEN - 1] = 0;
    s.net[i].pass[WIFI_STORE_PASS_LEN - 1] = 0;
  }
  return true;
}

inline int wifi_store_find(const wifiStore_t &s, const char *ssid) {
  for (uint8_t i = 0; i < s.count; i++) {
    if (!strcmp(s.net[i].ssid, ssid)) {
      return i;
    }
  }
  return -1;
}

inline bool wifi_store_remove(wifiStore_t &s, const char *ssid) {
  int i = wifi_store_find(s, ssid);
  if (i < 0) {
    return false;
  }
  memmove(&s.net[i], &s.net[i + 1], (s.count - i - 1) * sizeof(wifiSaved_t));
  s.count--;
  memset(&s.net[s.count], 0, sizeof(wifiSaved_t));
  return true;
}

inline void wifi_store_put(wifiStore_t &s, const char *ssid, const char *pass) {
  wifiSaved_t entry;
  memset(&entry, 0, sizeof(entry));
  strncpy(entry.ssid, ssid, sizeof(entry.ssid) - 1);
  strncpy(entry.pass, pass, sizeof(entry.pass) - 1);
  wifi_store_remove(s, ssid);
  if (s.count == WIFI_STORE_MAX) {
    s.count--;
  }
  memmove(&s.net[1], &s.net[0], s.count * sizeof(wifiSaved_t));
  s.net[0] = entry;
  s.count++;
}


// ####################################################################################################
// Keyboard: 4 rows of 10 keys in three layers. A space in a layer is an unused key.
// ####################################################################################################

#define KEYBOARD_ROWS    4
#define KEYBOARD_COLS    10
#define KEYBOARD_KEY_W   48
#define KEYBOARD_KEY_H   40
#define KEYBOARD_PITCH_Y 42
#define KEYBOARD_Y       92

typedef enum { KEYBOARD_LOWER, KEYBOARD_UPPER, KEYBOARD_SYMBOLS, KEYBOARD_LAYERS } keyboardLayer_t;

static const char *const keyboardRows[KEYBOARD_LAYERS][KEYBOARD_ROWS] = {
  {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_.@"},
  {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM_.@"},
  {"!\"#$%&'()*", "+,-./:;<=>", "?@[\\]^_`{|", "}~        "}
};

// Returns the character under a touch, or 0 if it is not on a key
inline char keyboard_hit(const keyboardLayer_t layer, const uint32_t x, const uint32_t y) {
  if (y < KEYBOARD_Y) {
    return 0;
  }
  uint32_t row = (y - KEYBOARD_Y) / KEYBOARD_PITCH_Y;
  uint32_t col = x / KEYBOARD_KEY_W;
  if ((row >= KEYBOARD_ROWS) || (col >= KEYBOARD_COLS)) {
    return 0;
  }
  char c = keyboardRows[layer][row][col];
  return (c == ' ') ? 0 : c;
}

#endif
