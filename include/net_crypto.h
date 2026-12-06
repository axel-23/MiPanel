#pragma once
#include <Arduino.h>
#include "config.h"

struct CoinData {
  String id;
  String symbol;
  String name;
  float  price  = 0;
  float  change = 0;
  bool   valid  = false;
};

extern CoinData g_coins[MAX_COINS];
extern int      g_coinCount;
extern bool     g_cryptoValid;
extern bool     g_cryptoError;
extern uint32_t g_cryptoUpdated;
extern volatile bool g_cryptoDirty;
extern volatile bool g_cryptoForce;
extern SemaphoreHandle_t g_cryptoMutex;

void cryptoBegin();
bool cryptoFetchNow();
String coinSymbol(const String& id);
String coinName(const String& id);

inline void cryptoLock()   { if (g_cryptoMutex) xSemaphoreTake(g_cryptoMutex, portMAX_DELAY); }
inline void cryptoUnlock() { if (g_cryptoMutex) xSemaphoreGive(g_cryptoMutex); }
