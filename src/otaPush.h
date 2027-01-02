#ifndef DISPLAY_OTA_PUSH_H
#define DISPLAY_OTA_PUSH_H

// Firmware updates run by the Clock Master: its own image to the other displays, and
// GitHub releases to the fire controller and (through it) the fire stations

#include <Arduino.h>

#define OTA_ROWS  9                 // Most devices listed in a group

typedef enum { OTA_DISPLAYS, OTA_FIRE, OTA_STATIONS, OTA_GROUPS } otaGroup_t;

typedef struct {
  char     name[24];
  char     status[40];
  uint16_t colour;
} otaRow_t;

typedef struct {
  char     header[64];              // Release, or what is happening overall
  uint8_t  count;
  otaRow_t row[OTA_ROWS];
  bool     canUpdate;               // Something is out of date and nothing is running
} otaView_t;

void ota_listener_start(void);      // Slave
bool ota_check_request(const otaGroup_t group);   // false: busy, ask again
void ota_update_request(const otaGroup_t group);
void ota_view(const otaGroup_t group, otaView_t &view);

#endif
