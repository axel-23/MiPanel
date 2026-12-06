#pragma once
#include <Arduino.h>
#include "config.h"

enum WIcon {
  WI_SUN = 0,
  WI_MOON,
  WI_PARTLY,
  WI_PARTLY_NIGHT,
  WI_CLOUD,
  WI_FOG,
  WI_DRIZZLE,
  WI_RAIN,
  WI_SNOW,
  WI_THUNDER
};

struct WeatherDay {
  String date;
  int    code = 0;
  float  tmax = 0;
  float  tmin = 0;
};

struct WeatherData {
  bool     valid  = false;
  bool     error  = false;
  String   city;
  float    temp   = 0;
  float    feels  = 0;
  float    wind   = 0;
  int      humidity = 0;
  int      code   = 0;
  int      isDay  = 1;
  WeatherDay days[3];
  int      dayCount = 0;
  int32_t  utcOffset = DEF_UTC_OFFSET;
  uint32_t updated = 0;   // millis
  time_t   epoch   = 0;   // local fetch time
};

extern WeatherData g_weather;
extern SemaphoreHandle_t g_weatherMutex;
extern volatile bool g_weatherDirty;
extern volatile bool g_weatherForce;

void weatherBegin();
bool weatherFetchNow();
bool geocodeCity(const String& city, float& lat, float& lon, String& name, String& country);
const char* weatherDesc(int code);
WIcon weatherIcon(int code, bool day);

inline void weatherLock()   { if (g_weatherMutex) xSemaphoreTake(g_weatherMutex, portMAX_DELAY); }
inline void weatherUnlock() { if (g_weatherMutex) xSemaphoreGive(g_weatherMutex); }
