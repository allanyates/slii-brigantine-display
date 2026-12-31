#ifndef DISPLAY_VICTRON_SCAN_H
#define DISPLAY_VICTRON_SCAN_H

#include <Arduino.h>

void victron_scan_request(void);                 // Display task
void victron_scan_report(void);                  // Display task
void victron_scan_service(void);                 // House task only: it owns the Modbus client
void victron_link_update(const bool connected);  // House task only

// In power.cpp
void victron_units_found(const uint8_t *batteries, const uint8_t nBatteries,
                         const uint8_t *chargers,  const uint8_t nChargers);

#endif
