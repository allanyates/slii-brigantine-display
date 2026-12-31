#ifndef DISPLAY_PAGE_REPORT_H
#define DISPLAY_PAGE_REPORT_H

#include <Arduino.h>
#include <time.h>

// Scrollable text pages with a refresh button, used by the Google and Victron pages
void report_line(const uint16_t colour, const char *format, ...) __attribute__((format(printf, 2, 3)));
void report_time(const time_t epoch, char *text, const size_t size);      // Local time
void report_duration(const uint32_t seconds, char *text, const size_t size);

void display_page_google(const bool newPage);
void display_page_victron(const bool newPage);
void display_page_update(const bool newPage);
void touch_page_report(const uint32_t xS, const uint32_t yS);

#endif
