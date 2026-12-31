#ifndef DISPLAY_PAGE_WIFI_PASSWORD_H
#define DISPLAY_PAGE_WIFI_PASSWORD_H

#include <Arduino.h>

void wifi_password_open(const char *ssid, const bool open);
void display_page_wifi_password(const bool newPage);
void touch_page_wifi_password(const uint32_t xS,const uint32_t yS);

#endif
