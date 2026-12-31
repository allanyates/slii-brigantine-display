// Recent message_log and activity_log lines, held in PSRAM for the Logs page. Lost on restart.
#ifndef DISPLAY_LOG_STORE_H
#define DISPLAY_LOG_STORE_H

#include <Arduino.h>
#include "logRing.h"

typedef enum { LOG_STORE_SYSTEM, LOG_STORE_ACTIVITY, LOG_STORE_COUNT } logStoreId_t;

void log_store_configure(void);   // Before the first message_log()
void log_store_add(const logStoreId_t id, const uint32_t epoch, const uint8_t severity, const char *text);
bool log_store_get(const logStoreId_t id, const uint32_t number, logEntry_t &out);
void log_store_bounds(const logStoreId_t id, uint32_t &oldest, uint32_t &next);

#endif
