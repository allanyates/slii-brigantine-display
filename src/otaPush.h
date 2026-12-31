#ifndef DISPLAY_OTA_PUSH_H
#define DISPLAY_OTA_PUSH_H

// The Clock Master sends its own firmware to the slaves over its access point
void ota_listener_start(void);      // Slave
void ota_check_request(void);       // Master: ask each slave which firmware it runs
void ota_push_request(void);        // Master: press twice to send
void ota_report(void);
bool ota_receiving(void);
void ota_confirm_image(void);       // This image works: do not roll back

#endif
