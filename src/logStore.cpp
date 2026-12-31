// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <esp_heap_caps.h>
#include "logStore.h"


// ####################################################################################################
// Definitions
// ####################################################################################################

// About 165 bytes a line
#define LOG_STORE_SYSTEM_LINES     2000
#define LOG_STORE_ACTIVITY_LINES   1000
#define LOG_STORE_NO_PSRAM_LINES   40


// ####################################################################################################
// Global Variables
// ####################################################################################################

static logRing_t    logRings[LOG_STORE_COUNT];
static portMUX_TYPE logStoreMux = portMUX_INITIALIZER_UNLOCKED;


// ####################################################################################################
// Configure
// ####################################################################################################

void log_store_configure(void) {

  const uint32_t lines[LOG_STORE_COUNT] = { LOG_STORE_SYSTEM_LINES, LOG_STORE_ACTIVITY_LINES };

  for (uint8_t i = 0; i < LOG_STORE_COUNT; i++) {
    uint32_t capacity = lines[i];
    void    *memory   = heap_caps_malloc((size_t)capacity * sizeof(logEntry_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!memory) {
      capacity = LOG_STORE_NO_PSRAM_LINES;
      memory   = heap_caps_malloc((size_t)capacity * sizeof(logEntry_t), MALLOC_CAP_8BIT);
    }
    logRings[i].entry    = (logEntry_t *)memory;
    logRings[i].capacity = capacity;
    logRings[i].next     = 0;
  }

}


// ####################################################################################################
// Access. Called from several tasks (not from interrupts)
// ####################################################################################################

void log_store_add(const logStoreId_t id, const uint32_t epoch, const uint8_t severity, const char *text) {

  uint32_t now = millis();

  portENTER_CRITICAL(&logStoreMux);
  log_ring_add(logRings[id], epoch, now, severity, text);
  portEXIT_CRITICAL(&logStoreMux);

}


bool log_store_get(const logStoreId_t id, const uint32_t number, logEntry_t &out) {

  portENTER_CRITICAL(&logStoreMux);
  bool found = log_ring_get(logRings[id], number, out);
  portEXIT_CRITICAL(&logStoreMux);
  return found;

}


void log_store_bounds(const logStoreId_t id, uint32_t &oldest, uint32_t &next) {

  portENTER_CRITICAL(&logStoreMux);
  oldest = log_ring_oldest(logRings[id]);
  next   = logRings[id].next;
  portEXIT_CRITICAL(&logStoreMux);

}
