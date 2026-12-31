// ####################################################################################################
// Header Includes
// ####################################################################################################

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>
#include "display.h"
#include "memory.h"


PsramJsonAllocator psramJsonAllocator;


// ####################################################################################################
// Allocate in PSRAM, falling back to internal RAM
// ####################################################################################################

static void *psram_or_internal_calloc(size_t n, size_t size) {

  void *p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

}


// mbedTLS (WiFiClientSecure) is built to use internal RAM only. Its large record buffers
// are redirected; small, frequently used allocations stay in the faster internal RAM.
static void *tls_calloc(size_t n, size_t size) {

  if ((n * size) >= PSRAM_MALLOC_THRESHOLD) {
    return psram_or_internal_calloc(n, size);
  }
  return heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

}


void *PsramJsonAllocator::allocate(size_t size) {
  return psram_or_internal_calloc(1, size);
}


void PsramJsonAllocator::deallocate(void *ptr) {
  heap_caps_free(ptr);
}


void *PsramJsonAllocator::reallocate(void *ptr, size_t size) {

  void *p = heap_caps_realloc(ptr, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_realloc(ptr, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

}


// ####################################################################################################
// Configure. Must run before any TLS connection or queue creation
// ####################################################################################################

void memory_configure(void) {

  if (psramFound()) {
    heap_caps_malloc_extmem_enable(PSRAM_MALLOC_THRESHOLD);
    mbedtls_platform_set_calloc_free(tls_calloc, heap_caps_free);
  }

}


// ####################################################################################################
// Queue with its storage in PSRAM. The small control block (and its lock) stays internal.
// ####################################################################################################

// Do not use for a queue that an interrupt handler sends to
QueueHandle_t psram_queue_create(UBaseType_t length, UBaseType_t itemSize) {

  if (psramFound()) {
    uint8_t       *storage = (uint8_t *)heap_caps_malloc((size_t)length * itemSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    StaticQueue_t *control = (StaticQueue_t *)heap_caps_malloc(sizeof(StaticQueue_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    if (storage && control) {
      return xQueueCreateStatic(length, itemSize, storage, control);   // Never deleted
    }
    heap_caps_free(storage);
    heap_caps_free(control);
  }
  return xQueueCreate(length, itemSize);

}


// ####################################################################################################
// Report
// ####################################################################################################

void memory_report(void) {

  char logBuf[LOG_BUF_LEN];

  snprintf(logBuf, sizeof(logBuf), "Internal free %u, lowest %u, largest block %u",
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  message_log(INFO, logBuf);
  snprintf(logBuf, sizeof(logBuf), "PSRAM free %u", (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  message_log(INFO, logBuf);

#if configUSE_TRACE_FACILITY
  UBaseType_t   count = uxTaskGetNumberOfTasks() + 4;
  TaskStatus_t *tasks = (TaskStatus_t *)psram_or_internal_calloc(count, sizeof(TaskStatus_t));

  if (tasks) {
    count = uxTaskGetSystemState(tasks, count, NULL);
    for (UBaseType_t i = 0; i < count; i++) {
      snprintf(logBuf, sizeof(logBuf), "  Task %-16s unused stack %u bytes",
               tasks[i].pcTaskName, (unsigned)tasks[i].usStackHighWaterMark);
      message_log(INFO, logBuf);
    }
    heap_caps_free(tasks);
  }
#endif

}
