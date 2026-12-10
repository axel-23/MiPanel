#include "app_config.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <math.h>
#include "display.h"

AppConfig g_cfg;
SemaphoreHandle_t g_cfgMutex = nullptr;

void configSetDefaults() {
  g_cfg = AppConfig();
}

static void sanitizeConfig() {
  g_cfg.city.trim();
  if (g_cfg.city.length() == 0) g_cfg.city = DEF_CITY;
  if (g_cfg.city.length() > 40) g_cfg.city = g_cfg.city.substring(0, 40);

  if (isnan(g_cfg.lat) || g_cfg.lat < -90.0f || g_cfg.lat > 90.0f) g_cfg.lat = DEF_LAT;
  if (isnan(g_cfg.lon) || g_cfg.lon < -180.0f || g_cfg.lon > 180.0f) g_cfg.lon = DEF_LON;

  g_cfg.coins.trim();
  g_cfg.coins.toLowerCase();
  String clean;
  for (size_t i = 0; i < g_cfg.coins.length() && clean.length() < 90; i++) {
    char c = g_cfg.coins[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == ',') clean += c;
  }
  while (clean.startsWith(",")) clean.remove(0, 1);
  while (clean.endsWith(",")) clean.remove(clean.length() - 1);
  if (clean.length() == 0) clean = DEF_COINS;
  g_cfg.coins = clean;

  g_cfg.currency.toLowerCase();
  if (g_cfg.currency != "eur" && g_cfg.currency != "usd" && g_cfg.currency != "gbp") {
    g_cfg.currency = DEF_CURRENCY;
  }

  if (g_cfg.weatherMin < 2)  g_cfg.weatherMin = 2;
  if (g_cfg.weatherMin > 60) g_cfg.weatherMin = 60;
  if (g_cfg.cryptoSec < 30)  g_cfg.cryptoSec = 30;
  if (g_cfg.cryptoSec > 600) g_cfg.cryptoSec = 600;
  {
    const uint16_t slideOpts[] = {0, 5, 10, 30, 60, 300};
    const uint16_t screenOpts[] = {0, 15, 30, 60, 300};
    if (g_cfg.slideSec != 0) {
      uint16_t v = g_cfg.slideSec;
      for (int i = 1; i < 6; i++) { if (v <= slideOpts[i]) { v = slideOpts[i]; break; } if (i == 5) v = 300; }
      g_cfg.slideSec = v;
    }
    if (g_cfg.screenSec != 0) {
      uint16_t v = g_cfg.screenSec;
      for (int i = 1; i < 5; i++) { if (v <= screenOpts[i]) { v = screenOpts[i]; break; } if (i == 4) v = 300; }
      g_cfg.screenSec = v;
    }
  }
  if (g_cfg.utcOffset < -12 * 3600 || g_cfg.utcOffset > 14 * 3600) g_cfg.utcOffset = DEF_UTC_OFFSET;
  if (g_cfg.brightness < 5)   g_cfg.brightness = 5;
  if (g_cfg.brightness > 100) g_cfg.brightness = 100;

  g_cfg.aiUrl.trim();
  while (g_cfg.aiUrl.endsWith("/")) g_cfg.aiUrl.remove(g_cfg.aiUrl.length() - 1);
  if (g_cfg.aiUrl.length() > 120) g_cfg.aiUrl = g_cfg.aiUrl.substring(0, 120);
  if (g_cfg.aiUrl.length() && !g_cfg.aiUrl.startsWith("http://") && !g_cfg.aiUrl.startsWith("https://")) {
    g_cfg.aiUrl = String("http://") + g_cfg.aiUrl;
  }
}

bool configLoad() {
  File f = LittleFS.open(CONFIG_FILE, "r");
  if (!f) {
    sanitizeConfig();
    return false;
  }
  DynamicJsonDocument doc(2048);
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("[CFG] JSON error: %s\n", err.c_str());
    sanitizeConfig();
    return false;
  }
  if (doc.containsKey("city"))        g_cfg.city = doc["city"].as<String>();
  if (doc.containsKey("lat"))         g_cfg.lat = doc["lat"].as<float>();
  if (doc.containsKey("lon"))         g_cfg.lon = doc["lon"].as<float>();
  if (doc.containsKey("coins"))       g_cfg.coins = doc["coins"].as<String>();
  if (doc.containsKey("currency"))    g_cfg.currency = doc["currency"].as<String>();
  if (doc.containsKey("weatherMin"))  g_cfg.weatherMin = doc["weatherMin"].as<uint16_t>();
  if (doc.containsKey("cryptoSec"))   g_cfg.cryptoSec = doc["cryptoSec"].as<uint16_t>();
  if (doc.containsKey("slideSec"))    g_cfg.slideSec = doc["slideSec"].as<uint16_t>();
  if (doc.containsKey("screenSec"))   g_cfg.screenSec = doc["screenSec"].as<uint16_t>();
  if (doc.containsKey("utcOffset"))   g_cfg.utcOffset = doc["utcOffset"].as<int32_t>();
  if (doc.containsKey("tzName"))      g_cfg.tzName = doc["tzName"].as<String>();
  if (doc.containsKey("lightTheme"))  g_cfg.lightTheme = doc["lightTheme"].as<bool>();
  if (doc.containsKey("brightness")) g_cfg.brightness = doc["brightness"].as<uint8_t>();
  if (doc.containsKey("aiUrl"))      g_cfg.aiUrl = doc["aiUrl"].as<String>();
  if (doc.containsKey("aiNotify"))   g_cfg.aiNotify = doc["aiNotify"].as<bool>();
  sanitizeConfig();
  return true;
}

void configBegin() {
  if (!g_cfgMutex) g_cfgMutex = xSemaphoreCreateMutex();
  configSetDefaults();
  configLoad();
}

String configJson() {
  configLock();
  DynamicJsonDocument doc(2048);
  doc["city"] = g_cfg.city;
  doc["lat"] = g_cfg.lat;
  doc["lon"] = g_cfg.lon;
  doc["coins"] = g_cfg.coins;
  doc["currency"] = g_cfg.currency;
  doc["weatherMin"] = g_cfg.weatherMin;
  doc["cryptoSec"] = g_cfg.cryptoSec;
  doc["slideSec"] = g_cfg.slideSec;
  doc["screenSec"] = g_cfg.screenSec;
  doc["utcOffset"] = g_cfg.utcOffset;
  doc["tzName"] = g_cfg.tzName;
  doc["lightTheme"] = g_cfg.lightTheme;
  doc["brightness"] = g_cfg.brightness;
  doc["aiUrl"] = g_cfg.aiUrl;
  doc["aiNotify"] = g_cfg.aiNotify;
  String out;
  serializeJson(doc, out);
  configUnlock();
  return out;
}

bool configSave() {
  configLock();
  static bool s_busy = false;
  if (s_busy) { configUnlock(); return false; }
  s_busy = true;
  DynamicJsonDocument doc(2048);
  doc["city"] = g_cfg.city;
  doc["lat"] = g_cfg.lat;
  doc["lon"] = g_cfg.lon;
  doc["coins"] = g_cfg.coins;
  doc["currency"] = g_cfg.currency;
  doc["weatherMin"] = g_cfg.weatherMin;
  doc["cryptoSec"] = g_cfg.cryptoSec;
  doc["slideSec"] = g_cfg.slideSec;
  doc["screenSec"] = g_cfg.screenSec;
  doc["utcOffset"] = g_cfg.utcOffset;
  doc["tzName"] = g_cfg.tzName;
  doc["lightTheme"] = g_cfg.lightTheme;
  doc["brightness"] = g_cfg.brightness;
  doc["aiUrl"] = g_cfg.aiUrl;
  doc["aiNotify"] = g_cfg.aiNotify;
  configUnlock();

  File f = LittleFS.open(CONFIG_FILE, "w");
  if (!f) { s_busy = false; return false; }
  size_t n = serializeJson(doc, f);
  f.close();
  s_busy = false;
  Serial.printf("[CFG] guardado (%u bytes)\n", (unsigned)n);
  return n > 0;
}

bool configApplyJson(const String& json) {
  DynamicJsonDocument doc(2048);
  DeserializationError err = deserializeJson(doc, json);
  if (err) return false;
  configLock();
  if (doc.containsKey("city"))       g_cfg.city = doc["city"].as<String>();
  if (doc.containsKey("lat"))        g_cfg.lat = doc["lat"].as<float>();
  if (doc.containsKey("lon"))        g_cfg.lon = doc["lon"].as<float>();
  if (doc.containsKey("coins"))      g_cfg.coins = doc["coins"].as<String>();
  if (doc.containsKey("currency"))   g_cfg.currency = doc["currency"].as<String>();
  if (doc.containsKey("weatherMin")) g_cfg.weatherMin = doc["weatherMin"].as<uint16_t>();
  if (doc.containsKey("cryptoSec"))  g_cfg.cryptoSec = doc["cryptoSec"].as<uint16_t>();
  if (doc.containsKey("slideSec"))   g_cfg.slideSec = doc["slideSec"].as<uint16_t>();
  if (doc.containsKey("screenSec"))  g_cfg.screenSec = doc["screenSec"].as<uint16_t>();
  if (doc.containsKey("utcOffset"))  g_cfg.utcOffset = doc["utcOffset"].as<int32_t>();
  if (doc.containsKey("tzName"))     g_cfg.tzName = doc["tzName"].as<String>();
  if (doc.containsKey("lightTheme")) g_cfg.lightTheme = doc["lightTheme"].as<bool>();
  if (doc.containsKey("brightness")) g_cfg.brightness = doc["brightness"].as<uint8_t>();
  if (doc.containsKey("aiUrl"))      g_cfg.aiUrl = doc["aiUrl"].as<String>();
  if (doc.containsKey("aiNotify"))   g_cfg.aiNotify = doc["aiNotify"].as<bool>();
  sanitizeConfig();
  uint8_t br = g_cfg.brightness;
  configUnlock();
  displaySetBrightness(br);
  return configSave();
}
