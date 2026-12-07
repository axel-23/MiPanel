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

#define HIST_POINTS 64
struct CoinHistory {
  String id;
  int    range = 0;
  bool   valid = false;
  bool   loading = false;
  bool   error = false;
  String errorText;
  int    count = 0;
  float  points[HIST_POINTS];
  float  volumes[HIST_POINTS];
  float  volMax = 0;
  uint32_t firstTs = 0;
  uint32_t lastTs = 0;
  uint32_t fetchedAt = 0;
  float  min = 0;
  float  max = 0;
  float  change = 0;
};

extern CoinData g_coins[MAX_COINS];
extern CoinHistory g_history;
extern CoinHistory g_webHistory;
extern volatile bool g_historyDirty;
extern int      g_coinCount;
extern bool     g_cryptoValid;
extern bool     g_cryptoError;
extern uint32_t g_cryptoUpdated;
extern uint32_t g_cryptoSeq;
extern volatile bool g_cryptoDirty;
extern volatile bool g_cryptoForce;
extern SemaphoreHandle_t g_cryptoMutex;

void cryptoBegin();
bool cryptoFetchNow();
bool cryptoHistoryRequest(const String& id, int range);
void cryptoHistoryGet(CoinHistory& out);
bool cryptoWebHistoryRequest(const String& id, int range);
void cryptoWebHistoryGet(CoinHistory& out);
String coinSymbol(const String& id);
String coinName(const String& id);

inline void cryptoLock()   { if (g_cryptoMutex) xSemaphoreTake(g_cryptoMutex, portMAX_DELAY); }
inline void cryptoUnlock() { if (g_cryptoMutex) xSemaphoreGive(g_cryptoMutex); }
