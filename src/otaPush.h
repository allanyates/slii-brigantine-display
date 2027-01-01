#ifndef DISPLAY_OTA_PUSH_H
#define DISPLAY_OTA_PUSH_H

// The Clock Master sends firmware over its access point: its own to the slaves, and a
// GitHub release to the fire controller
void ota_listener_start(void);      // Slave
void ota_check_request(void);       // Master: what is running, and what is released
void ota_push_request(void);        // Master: press twice to update the slaves
void ota_fire_request(void);        // Master: press twice to update the fire controller
void ota_station_request(void);     // Master: press twice to update the fire stations
void ota_report(void);

#endif
