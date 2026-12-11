#include "net_tls.h"
#include <esp_heap_caps.h>

static SemaphoreHandle_t s_tlsMutex = nullptr;
static volatile bool s_tlsActive = false;

void tlsBegin() {
  if (!s_tlsMutex) s_tlsMutex = xSemaphoreCreateMutex();
}

bool tlsLock(uint32_t timeoutMs) {
  if (!s_tlsMutex) tlsBegin();
  if (!s_tlsMutex) return false;
  if (xSemaphoreTake(s_tlsMutex, pdMS_TO_TICKS(timeoutMs)) != pdTRUE) {
    Serial.println("[TLS] ocupado; reintentando luego");
    return false;
  }
  s_tlsActive = true;
  Serial.printf("[TLS] heap=%u largest=%u dma=%u dmaLargest=%u\n",
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
  return true;
}

void tlsUnlock() {
  s_tlsActive = false;
  if (s_tlsMutex) xSemaphoreGive(s_tlsMutex);
}

bool tlsActive() { return s_tlsActive; }
