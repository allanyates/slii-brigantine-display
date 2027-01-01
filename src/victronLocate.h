#ifndef DISPLAY_VICTRON_LOCATE_H
#define DISPLAY_VICTRON_LOCATE_H

#include <Arduino.h>
#include <IPAddress.h>

// Finds the CCGX by its MQTT broker: the saved address first, then the whole subnet.
// Returns false while still looking; the search runs in its own task
bool    victron_locate(IPAddress *ccgxIpAddr);
uint8_t victron_locate_progress(void);        // Host being scanned, 0 when not scanning

#endif
