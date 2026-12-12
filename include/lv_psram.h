#pragma once
#include <esp_heap_caps.h>

// LVGL usa PSRAM para sus objetos/estilos. El búfer de dibujo sigue en RAM
// interna para evitar tearing en el panel RGB; así TLS conserva RAM interna.
static inline void* lvPsramAlloc(size_t size) {
  void* p = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return p;
}

static inline void lvPsramFree(void* p) {
  heap_caps_free(p);
}

static inline void* lvPsramRealloc(void* p, size_t size) {
  void* q = heap_caps_realloc(p, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!q) q = heap_caps_realloc(p, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return q;
}
