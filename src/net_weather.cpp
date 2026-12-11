#include "net_weather.h"
#include "ai_monitor.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "net_tls.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ctime>
#include "app_config.h"
#include "util.h"

WeatherData g_weather;
SemaphoreHandle_t g_weatherMutex = nullptr;
volatile bool g_weatherDirty = false;
volatile bool g_weatherForce = false;
static uint32_t s_lastFetch = 0;

const char* weatherDesc(int code) {
  switch (code) {
    case 0:  return "Despejado";
    case 1:  return "Mayormente despejado";
    case 2:  return "Parcialmente nublado";
    case 3:  return "Nublado";
    case 45: case 48: return "Niebla";
    case 51: return "Llovizna ligera";
    case 53: return "Llovizna";
    case 55: return "Llovizna fuerte";
    case 56: case 57: return "Llovizna helada";
    case 61: return "Lluvia ligera";
    case 63: return "Lluvia";
    case 65: return "Lluvia fuerte";
    case 66: case 67: return "Lluvia helada";
    case 71: return "Nieve ligera";
    case 73: return "Nieve";
    case 75: return "Nieve fuerte";
    case 77: return "Granos de nieve";
    case 80: return "Chubascos ligeros";
    case 81: return "Chubascos";
    case 82: return "Chubascos fuertes";
    case 85: case 86: return "Chubascos de nieve";
    case 95: return "Tormenta";
    case 96: case 99: return "Tormenta con granizo";
    default: return "Sin datos";
  }
}

WIcon weatherIcon(int code, bool day) {
  if (code == 0) return day ? WI_SUN : WI_MOON;
  if (code == 1 || code == 2) return day ? WI_PARTLY : WI_PARTLY_NIGHT;
  if (code == 3) return WI_CLOUD;
  if (code == 45 || code == 48) return WI_FOG;
  if (code >= 51 && code <= 57) return WI_DRIZZLE;
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return WI_RAIN;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WI_SNOW;
  if (code >= 95) return WI_THUNDER;
  return WI_CLOUD;
}

static bool httpGetJson(const String& url, String& payload, int timeoutMs = 12000,
                        uint32_t lockMs = 20000) {
  TlsGuard tls(lockMs);
  if (!tls.ok) {
    Serial.println("[HTTP] TLS ocupado");
    return false;
  }
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(timeoutMs);
  http.setReuse(false);
  if (!http.begin(client, url)) {
    Serial.println("[HTTP] begin fallo");
    return false;
  }
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.addHeader("User-Agent", "MiPanel/1.0 (ESP32-S3)");
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("[HTTP] %s -> %d\n", url.c_str(), code);
    http.end();
    return false;
  }
  payload = http.getString();
  http.end();
  return payload.length() > 0;
}

bool geocodeCity(const String& city, float& lat, float& lon, String& name, String& country) {
  String q = mpUrlEncode(city);
  String url = "https://geocoding-api.open-meteo.com/v1/search?name=" + q +
               "&count=1&language=es&format=json";
  String payload;
  if (!httpGetJson(url, payload, 6000, 5000)) return false;

  DynamicJsonDocument doc(4096);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) return false;
  JsonArray results = doc["results"].as<JsonArray>();
  if (results.size() == 0) return false;
  JsonObject r = results[0];
  lat = r["latitude"].as<float>();
  lon = r["longitude"].as<float>();
  name = r["name"].as<String>();
  country = r["country"].as<String>();
  return true;
}

static bool fetchWeather(WeatherData& out) {
  String city; float lat, lon;
  configLock();
  city = g_cfg.city;
  lat = g_cfg.lat;
  lon = g_cfg.lon;
  configUnlock();

  char url[320];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,"
           "weather_code,wind_speed_10m"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min"
           "&timezone=auto&forecast_days=4&wind_speed_unit=kmh",
           lat, lon);

  String payload;
  if (!httpGetJson(url, payload)) return false;

  DynamicJsonDocument filter(768);
  filter["utc_offset_seconds"] = true;
  JsonObject fc = filter.createNestedObject("current");
  fc["temperature_2m"] = true;
  fc["relative_humidity_2m"] = true;
  fc["apparent_temperature"] = true;
  fc["is_day"] = true;
  fc["weather_code"] = true;
  fc["wind_speed_10m"] = true;
  JsonObject fd = filter.createNestedObject("daily");
  fd["time"] = true;
  fd["weather_code"] = true;
  fd["temperature_2m_max"] = true;
  fd["temperature_2m_min"] = true;

  DynamicJsonDocument doc(4096);
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("[METEO] JSON error: %s\n", err.c_str());
    return false;
  }

  JsonObject cur = doc["current"];
  out.city = mpRemoveAccents(city);
  out.temp = cur["temperature_2m"].as<float>();
  out.humidity = cur["relative_humidity_2m"].as<int>();
  out.feels = cur["apparent_temperature"].as<float>();
  out.isDay = cur["is_day"].as<int>();
  out.code = cur["weather_code"].as<int>();
  out.wind = cur["wind_speed_10m"].as<float>();
  out.utcOffset = doc["utc_offset_seconds"] | DEF_UTC_OFFSET;
  out.dayCount = 0;
  JsonArray dates = doc["daily"]["time"].as<JsonArray>();
  JsonArray codes = doc["daily"]["weather_code"].as<JsonArray>();
  JsonArray tmax = doc["daily"]["temperature_2m_max"].as<JsonArray>();
  JsonArray tmin = doc["daily"]["temperature_2m_min"].as<JsonArray>();
  // El primer dia de Open-Meteo es hoy; la pantalla muestra los 3 siguientes.
  for (size_t i = 0; i < 3 && (i + 1) < dates.size(); i++) {
    size_t src = i + 1;
    out.days[i].date = dates[src].as<String>();
    out.days[i].code = codes[src].as<int>();
    out.days[i].tmax = tmax[src].as<float>();
    out.days[i].tmin = tmin[src].as<float>();
    out.dayCount++;
  }
  out.valid = true;
  out.error = false;
  out.updated = millis();
  out.epoch = std::time(nullptr);
  if (out.epoch < 1600000000) out.epoch = 0;

  Serial.printf("[METEO] %s %.1f C, %s, hum %d%%, viento %.1f km/h\n",
                out.city.c_str(), out.temp, weatherDesc(out.code), out.humidity, out.wind);
  return true;
}

bool weatherFetchNow() {
  if (WiFi.status() != WL_CONNECTED) return false;
  WeatherData tmp;
  bool ok = fetchWeather(tmp);
  if (ok) {
    weatherLock();
    tmp.utcOffset = (tmp.utcOffset >= -43200 && tmp.utcOffset <= 50400) ? tmp.utcOffset : DEF_UTC_OFFSET;
    g_weather = tmp;
    configLock();
    g_cfg.utcOffset = tmp.utcOffset;
    if (!g_cfg.tzName.length()) g_cfg.tzName = DEF_TZ;
    configUnlock();
    weatherUnlock();
    g_weatherDirty = true;
    s_lastFetch = millis();
  } else {
    weatherLock();
    g_weather.error = true;
    weatherUnlock();
    g_weatherDirty = true;
  }
  return ok;
}

static void weatherTask(void* arg) {
  (void)arg;
  vTaskDelay(pdMS_TO_TICKS(3000));
  for (;;) {
    bool force = g_weatherForce;
    if (force) g_weatherForce = false;

    uint32_t intervalMin = DEF_WEATHER_MIN;
    configLock();
    intervalMin = g_cfg.weatherMin;
    configUnlock();

    bool due = (s_lastFetch == 0) || (millis() - s_lastFetch >= intervalMin * 60000UL);
    if (WiFi.status() == WL_CONNECTED && (due || force)) {
      weatherFetchNow();
    }
    aiMonitorService();
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void weatherBegin() {
  if (!g_weatherMutex) g_weatherMutex = xSemaphoreCreateMutex();
  g_weather.city = DEF_CITY;
  xTaskCreatePinnedToCore(weatherTask, "weather", 8192, nullptr, 1, nullptr, 0);
}
