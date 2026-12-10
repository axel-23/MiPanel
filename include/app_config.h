#pragma once
#include <Arduino.h>
#include "config.h"

struct AppConfig {
  String  city        = DEF_CITY;
  float   lat         = DEF_LAT;
  float   lon         = DEF_LON;
  String  coins       = DEF_COINS;
  String  currency    = DEF_CURRENCY;
  uint16_t weatherMin = DEF_WEATHER_MIN;
  uint16_t cryptoSec  = DEF_CRYPTO_SEC;
  uint16_t slideSec   = DEF_SLIDE_SEC;
  uint16_t screenSec  = DEF_SCREEN_SEC;
  int32_t  utcOffset  = DEF_UTC_OFFSET;
  String  tzName      = DEF_TZ;
  bool     lightTheme = false;
  uint8_t  brightness = 100;
  String   aiUrl;
  bool     aiNotify = true;
};

extern AppConfig g_cfg;
extern SemaphoreHandle_t g_cfgMutex;

void configBegin();
void configSetDefaults();
bool configSave();
String configJson();
bool configApplyJson(const String& json);

inline void configLock()   { if (g_cfgMutex) xSemaphoreTake(g_cfgMutex, portMAX_DELAY); }
inline void configUnlock() { if (g_cfgMutex) xSemaphoreGive(g_cfgMutex); }
