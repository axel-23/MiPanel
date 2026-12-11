#pragma once
#include <Arduino.h>

// Serializa los handshakes TLS de clima/cripto. Dos handshakes simultaneos
// compiten por buffers internos/DMA y pueden fallar con
// "esp-sha: Failed to allocate buf memory".
void tlsBegin();
bool tlsLock(uint32_t timeoutMs = 20000);
void tlsUnlock();
bool tlsActive();

struct TlsGuard {
  bool ok;
  TlsGuard(uint32_t timeoutMs = 20000) : ok(tlsLock(timeoutMs)) {}
  ~TlsGuard() { if (ok) tlsUnlock(); }
};
