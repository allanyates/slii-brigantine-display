// PSRAM use and memory reporting
#ifndef MEMORY_CONFIG_H
#define MEMORY_CONFIG_H

#include <Arduino.h>
#include <ArduinoJson.h>

// malloc() requests of this size or more go to PSRAM
#define PSRAM_MALLOC_THRESHOLD    1024
#define MEMORY_REPORT_INTERVAL_MS 60000

// JsonDocument doc(&psramJsonAllocator);
class PsramJsonAllocator : public ArduinoJson::Allocator {
public:
  void *allocate(size_t size) override;
  void  deallocate(void *ptr) override;
  void *reallocate(void *ptr, size_t size) override;
};
extern PsramJsonAllocator psramJsonAllocator;

void          memory_configure(void);   // Call first in setup()
QueueHandle_t psram_queue_create(UBaseType_t length, UBaseType_t itemSize);
void          memory_report(void);      // Logs heap and task stack headroom

#endif
