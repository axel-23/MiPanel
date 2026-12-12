#include "webui.h"
#include <Arduino.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <Esp.h>
#include <esp_heap_caps.h>
#include <time.h>
#include "config.h"
#include "app_config.h"
#include "net_weather.h"
#include "net_crypto.h"
#include "wifi_manager.h"
#include "images.h"
#include "ai_monitor.h"
#include "ui.h"
#include "screenshot.h"
#include "display.h"
#include "util.h"

static WebServer server(80);
static String s_uploadName;
static bool s_uploadOk = false;
static String s_uploadError;
static String s_lastUploadName;
static size_t s_lastUploadSize = 0;
static String s_lastUploadError;
static uint8_t* s_upBuf = nullptr;
static size_t s_upLen = 0;
static size_t s_upCap = 0;
static uint8_t s_writeChunk[4096];

static bool s_fwOk = false;
static String s_fwName;
static String s_fwError;
static size_t s_fwSize = 0;
static size_t s_fwSent = 0;
static uint32_t s_fwRebootAt = 0;

#define MAX_UPLOAD_BYTES (6u * 1024u * 1024u)
#define MAX_FW_BYTES     (3u * 1024u * 1024u)

static void upFree() {
  if (s_upBuf) { free(s_upBuf); s_upBuf = nullptr; }
  s_upLen = 0;
  s_upCap = 0;
}

static bool upReserve(size_t need) {
  if (need <= s_upCap) return true;
  if (need > MAX_UPLOAD_BYTES) return false;
  size_t cap = (need + 262143) & ~((size_t)262143);
  uint8_t* p = (uint8_t*)heap_caps_realloc(s_upBuf, cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) return false;
  s_upBuf = p;
  s_upCap = cap;
  return true;
}

#include "webui_html.h"
#include "webui_css.h"
#include "webui_js.h"

static void sendJson(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handleConfigGet() {
  String j = configJson();
  // add current WiFi SSID (no password)
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, j);
  doc["wifiSsid"] = wifiSavedSsid();
  doc["aiConfigured"] = aiTokenConfigured();
  doc["aiPinConfigured"] = aiPinConfigured();
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleConfigPost() {
  String body = server.arg("plain");
  if (body.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"body vacio\"}"); return; }

  DynamicJsonDocument tokenDoc(512);
  if (!deserializeJson(tokenDoc, body)) {
    if (tokenDoc["aiTokenClear"] | false) {
      aiTokenClear();
    } else if (tokenDoc.containsKey("aiToken")) {
      String token = tokenDoc["aiToken"].as<String>();
      token.trim();
      if (token.length()) aiTokenSet(token);
    }
    if (tokenDoc["aiPinClear"] | false) {
      aiPinClear();
    } else if (tokenDoc.containsKey("aiPin")) {
      String pin = tokenDoc["aiPin"].as<String>();
      pin.trim();
      if (pin.length() && !aiPinSet(pin)) {
        sendJson(400, "{\"ok\":false,\"error\":\"PIN invalido (4-8 digitos)\"}");
        return;
      }
    }
  }

  if (!configApplyJson(body)) {
    sendJson(400, "{\"ok\":false,\"error\":\"JSON invalido\"}");
    return;
  }
  g_weatherForce = true;
  g_cryptoForce = true;
  aiMonitorConfigChanged();
  sendJson(200, "{\"ok\":true}");
}

static void handleGeocode() {
  String city = server.arg("city");
  city.trim();
  if (city.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"ciudad vacia\"}"); return; }
  float lat = 0, lon = 0;
  String name, country;
  bool ok = geocodeCity(city, lat, lon, name, country);
  DynamicJsonDocument doc(512);
  doc["ok"] = ok;
  if (ok) {
    doc["name"] = mpRemoveAccents(name);
    doc["country"] = mpRemoveAccents(country);
    doc["lat"] = lat;
    doc["lon"] = lon;
  } else {
    doc["error"] = "Ciudad no encontrada";
  }
  String out;
  serializeJson(doc, out);
  sendJson(ok ? 200 : 404, out);
}

static void handleStatus() {
  DynamicJsonDocument doc(6144);
  doc["version"] = MP_VERSION;
  doc["uptime"] = mpUptime();
  configLock();
  doc["brightness"] = g_cfg.brightness;
  configUnlock();
  doc["frame_count"] = displayFrameCount();
  doc["heap"] = ESP.getFreeHeap();
  doc["heap_largest"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  doc["psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  doc["ai_push"] = aiMonitorPushConnected();
  doc["ai_push_events"] = aiMonitorPushEvents();
  JsonObject w = doc.createNestedObject("wifi");
  w["connected"] = g_wifi.connected;
  w["ip"] = g_wifi.ip;
  w["rssi"] = g_wifi.rssi;
  w["ssid"] = wifiSavedSsid();
  doc["ap"] = wifiApSsid();
  JsonObject st = doc.createNestedObject("storage");
  st["total"] = LittleFS.totalBytes();
  st["used"] = LittleFS.usedBytes();
  doc["images"] = imagesCount();
  doc["last_upload"] = s_lastUploadName;
  doc["last_upload_size"] = s_lastUploadSize;
  doc["last_upload_error"] = s_lastUploadError;
  doc["upload_psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  doc["shot_size"] = screenshotSize();
  doc["last_image"] = imagesLastName();
  doc["last_image_ok"] = imagesLastOk();
  doc["last_image_error"] = imagesLastError();
  doc["reset_reason"] = (int)esp_reset_reason();
  doc["reset_reason_text"] = mpResetReasonText();
  doc["gif_has_t"] = g_gifDbgHasT;
  doc["gif_trans"] = g_gifDbgTrans;
  doc["gif_bg"] = g_gifDbgBg;
  doc["gif_disp"] = g_gifDbgDisp;
  doc["gif_pal0"] = g_gifDbgPal0;
  doc["gif_palbg"] = g_gifDbgPalBg;
  doc["weather"] = g_weather.valid;
  doc["weather_error"] = g_weather.error;
  {
    JsonObject wd = doc.createNestedObject("weather_now");
    JsonArray days = doc.createNestedArray("weather_days");
    weatherLock();
    wd["city"] = g_weather.city;
    wd["temp"] = g_weather.temp;
    wd["feels"] = g_weather.feels;
    wd["desc"] = weatherDesc(g_weather.code);
    wd["code"] = g_weather.code;
    wd["is_day"] = g_weather.isDay;
    wd["humidity"] = g_weather.humidity;
    wd["wind"] = g_weather.wind;
    uint32_t upd = (uint32_t)g_weather.epoch;
    if (!upd) {
      time_t now = time(nullptr);
      if (now > 1600000000) upd = (uint32_t)now;
    }
    wd["updated"] = upd;
    for (int i = 0; i < g_weather.dayCount && i < 3; i++) {
      JsonObject d = days.createNestedObject();
      d["date"] = g_weather.days[i].date;
      d["code"] = g_weather.days[i].code;
      d["desc"] = weatherDesc(g_weather.days[i].code);
      d["tmax"] = g_weather.days[i].tmax;
      d["tmin"] = g_weather.days[i].tmin;
    }
    weatherUnlock();
  }
  doc["crypto"] = g_cryptoValid;
  doc["crypto_error"] = g_cryptoError;
  doc["crypto_updated"] = g_cryptoUpdated;
  doc["crypto_seq"] = g_cryptoSeq;
  {
    CoinHistory h;
    cryptoHistoryGet(h);
    doc["history_valid"] = h.valid;
    doc["history_loading"] = h.loading;
    doc["history_error"] = h.error;
    doc["history_error_text"] = h.errorText;
    doc["history_count"] = h.count;
    doc["history_range"] = h.range;
    doc["history_change"] = h.change;
  }
  {
    CoinHistory wh;
    cryptoWebHistoryGet(wh);
    doc["web_history_valid"] = wh.valid;
    doc["web_history_loading"] = wh.loading;
    doc["web_history_error"] = wh.error;
    doc["web_history_error_text"] = wh.errorText;
    doc["web_history_count"] = wh.count;
    doc["web_history_range"] = wh.range;
  }
  {
    JsonArray ca = doc.createNestedArray("coins_now");
    cryptoLock();
    for (int i = 0; i < g_coinCount; i++) {
      JsonObject o = ca.createNestedObject();
      o["symbol"] = g_coins[i].symbol;
      o["price"] = g_coins[i].price;
      o["change"] = g_coins[i].change;
    }
    cryptoUnlock();
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleHistory() {
  int range = server.hasArg("r") ? server.arg("r").toInt() : 0;
  if (range < 0) range = 0;
  if (range > 3) range = 3;

  String id = server.arg("id");
  id.trim();
  configLock();
  String currency = g_cfg.currency;
  if (!id.length()) {
    String coins = g_cfg.coins;
    int comma = coins.indexOf(',');
    if (comma >= 0) coins = coins.substring(0, comma);
    id = coins;
    id.trim();
  }
  configUnlock();

  CoinHistory h;
  cryptoWebHistoryGet(h);
  bool fresh = h.fetchedAt && (millis() - h.fetchedAt < 120000);
  bool match = h.valid && h.id == id && h.range == range && fresh;
  bool loading = h.loading && h.id == id && h.range == range;
  bool cooldown = h.error && h.fetchedAt && (millis() - h.fetchedAt < 15000);
  bool requested = true;
  if (!match && !loading && !cooldown) {
    requested = cryptoWebHistoryRequest(id, range);
    cryptoWebHistoryGet(h);
  }

  DynamicJsonDocument doc(16384);
  doc["ok"] = true;
  doc["id"] = id;
  doc["range"] = range;
  doc["currency"] = currency;
  doc["valid"] = match;
  doc["loading"] = h.loading;
  doc["error"] = h.error || !requested;
  doc["error_text"] = requested ? h.errorText : String("Sin WiFi");
  doc["count"] = match ? h.count : 0;
  doc["change"] = match ? h.change : 0;
  doc["min"] = match ? h.min : 0;
  doc["max"] = match ? h.max : 0;
  doc["vol_max"] = match ? h.volMax : 0;
  doc["first_ts"] = match ? h.firstTs : 0;
  doc["last_ts"] = match ? h.lastTs : 0;
  if (match && h.count > 1) {
    doc["start"] = h.points[0];
    doc["last"] = h.points[h.count - 1];
    JsonArray pts = doc.createNestedArray("points");
    JsonArray vols = doc.createNestedArray("volumes");
    for (int i = 0; i < h.count; i++) {
      pts.add(h.points[i]);
      vols.add(h.volumes[i]);
    }
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static const char* imageMime(const String& name) {
  String n = name;
  n.toLowerCase();
  if (n.endsWith(".png")) return "image/png";
  if (n.endsWith(".gif")) return "image/gif";
  if (n.endsWith(".jpg") || n.endsWith(".jpeg")) return "image/jpeg";
  return "application/octet-stream";
}

static void handleImageFile() {
  String name = server.arg("name");
  int n = imagesCount();
  for (int i = 0; i < n; i++) {
    if (imagesGet(i).name != name) continue;
    File f = LittleFS.open(String(IMG_DIR) + "/" + name, "r");
    if (!f) { server.send(404, "text/plain", "Sin imagen"); return; }
    server.sendHeader("Cache-Control", "public, max-age=60");
    server.streamFile(f, imageMime(name));
    f.close();
    return;
  }
  server.send(404, "text/plain", "Sin imagen");
}

static void handleFiles() {
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.createNestedArray("files");
  int n = imagesCount();
  for (int i = 0; i < n; i++) {
    ImageItem it = imagesGet(i);
    JsonObject o = arr.createNestedObject();
    o["name"] = it.name;
    o["size"] = it.size;
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleUploadDone() {
  bool ok = s_uploadOk;
  s_uploadOk = false;
  if (!ok) {
    String err = s_uploadError.length() ? s_uploadError : "Archivo no valido o sin memoria";
    s_lastUploadError = err;
    upFree();
    sendJson(400, "{\"ok\":false,\"error\":\"" + err + "\"}");
    return;
  }
  s_lastUploadError = "";
  imagesRescan();
  uiImagesChanged();
  if (uiViewerActive() && imagesCount() > 0) {
    imagesShow(imagesCurrent() >= 0 ? imagesCurrent() : 0);
  }
  String out = "{\"ok\":true,\"name\":\"" + s_uploadName + "\"}";
  upFree();
  sendJson(200, out);
}

static void handleUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    upFree();
    s_uploadError = "";
    s_uploadName = mpSanitizeName(up.filename);
    s_lastUploadName = s_uploadName;
    s_lastUploadSize = 0;
    s_uploadOk = s_uploadName.length() > 0 && mpHasImageExt(s_uploadName);
    if (!s_uploadOk) {
      s_uploadError = "Nombre o extension no valida (usa JPG, PNG o GIF)";
      s_lastUploadError = s_uploadError;
      Serial.printf("[WEB] upload rechazado: '%s' ext no valida\n", up.filename.c_str());
      return;
    }
    imagesUnload();  // libera el GIF actual para tener PSRAM para el archivo

    int clen = server.clientContentLength();
    bool reserved = false;
    if (clen > 0) {
      if ((size_t)clen > MAX_UPLOAD_BYTES) {
        s_uploadError = "Imagen demasiado grande (max 6 MB)";
        s_lastUploadError = s_uploadError;
        s_uploadOk = false;
        Serial.printf("[WEB] upload demasiado grande: %d bytes\n", clen);
        return;
      }
      reserved = upReserve((size_t)clen);
    } else {
      reserved = upReserve(4096);
    }
    if (!reserved) {
      s_uploadError = "Sin memoria PSRAM para la imagen";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      Serial.printf("[WEB] sin PSRAM: clientLen=%d free=%u\n", clen,
                    (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
      return;
    }
    Serial.printf("[WEB] subiendo a PSRAM: %s clientLen=%d freePSRAM=%u\n",
                  s_uploadName.c_str(), clen,
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!s_uploadOk) return;
    size_t need = s_upLen + up.currentSize;
    if (need > MAX_UPLOAD_BYTES) {
      s_uploadError = "Imagen demasiado grande (max 6 MB)";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      upFree();
      return;
    }
    if (!upReserve(need)) {
      s_uploadError = "Sin memoria PSRAM para la imagen";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      upFree();
      return;
    }
    memcpy(s_upBuf + s_upLen, up.buf, up.currentSize);
    s_upLen = need;
  } else if (up.status == UPLOAD_FILE_END) {
    s_lastUploadName = s_uploadName;
    s_lastUploadSize = s_upLen;
    if (!s_uploadOk || s_upLen == 0) {
      if (!s_uploadOk) s_lastUploadError = s_uploadError.length() ? s_uploadError : "Error de subida";
      else { s_uploadError = "Archivo vacio"; s_lastUploadError = s_uploadError; }
      s_uploadOk = false;
      upFree();
      return;
    }
    uiToast("Guardando imagen...");
    lv_refr_now(NULL);
    delay(120);
    displaySetBacklight(false);
    delay(20);
    LittleFS.mkdir(IMG_DIR);
    String path = String(IMG_DIR) + "/" + s_uploadName;
    bool ok = false;
    File f = LittleFS.open(path, "w");
    if (f) {
      ok = true;
      size_t off = 0;
      int chunks = 0;
      while (off < s_upLen) {
        size_t n = s_upLen - off;
        if (n > sizeof(s_writeChunk)) n = sizeof(s_writeChunk);
        // Copiar a RAM interna ANTES de tocar flash: durante el borrado/escritura
        // de flash la cache/PSRAM puede no estar disponible.
        memcpy(s_writeChunk, s_upBuf + off, n);
        size_t wr = f.write(s_writeChunk, n);
        if (wr != n) { ok = false; break; }
        off += n;
        if (++chunks % 16 == 0) delay(1);  // ceder CPU cada 64 KB
      }
      f.close();
    }
    // Restaurar el brillo configurado (no solo encender al 100 %).
    displaySetBrightness(displayGetBrightness());
    s_uploadOk = ok;
    if (ok) {
      s_lastUploadError = "";
    } else {
      s_uploadError = "Error guardando en LittleFS";
      s_lastUploadError = s_uploadError;
    }
    Serial.printf("[WEB] %s guardado en flash (%u bytes) %s\n",
                  s_uploadName.c_str(), (unsigned)s_upLen, ok ? "OK" : "ERROR");
    upFree();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    s_uploadError = "Subida cancelada";
    s_lastUploadError = s_uploadError;
    upFree();
    s_uploadOk = false;
  }
}

static void handleFirmwareStatus() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  DynamicJsonDocument doc(512);
  doc["version"] = MP_VERSION;
  doc["running"] = running ? running->label : "--";
  doc["next"] = next ? next->label : "--";
  doc["ota_size"] = next ? next->size : 0;
  doc["max"] = MAX_FW_BYTES;
  doc["ok"] = !Update.hasError();
  doc["error"] = s_fwError;
  doc["last_size"] = s_fwSize;
  doc["sent"] = s_fwSent;
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleFirmwareDone() {
  if (s_fwOk) {
    s_fwRebootAt = millis() + 1200;
    sendJson(200, "{\"ok\":true}");
    return;
  }
  DynamicJsonDocument doc(256);
  doc["ok"] = false;
  doc["error"] = s_fwError.length() ? s_fwError : "Error instalando firmware";
  String out;
  serializeJson(doc, out);
  sendJson(400, out);
}

static void handleFirmwareUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    s_fwOk = false;
    s_fwError = "";
    s_fwName = mpSanitizeName(up.filename);
    s_fwSize = up.totalSize;
    s_fwSent = 0;
    s_fwRebootAt = 0;
    if (!up.filename.endsWith(".bin")) {
      s_fwError = "Selecciona un archivo .bin";
      return;
    }
    if (up.totalSize > MAX_FW_BYTES) {
      s_fwError = "Firmware demasiado grande (max 3 MB)";
      return;
    }
    size_t expected = up.totalSize ? up.totalSize : UPDATE_SIZE_UNKNOWN;
    if (!Update.begin(expected)) {
      s_fwError = String("No se pudo iniciar OTA: ") + Update.errorString();
      return;
    }
    Serial.printf("[OTA] inicio %s size=%u heap=%u\n", s_fwName.c_str(),
                  (unsigned)up.totalSize, (unsigned)ESP.getFreeHeap());
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (s_fwError.length()) return;
    size_t wr = Update.write(up.buf, up.currentSize);
    if (wr != up.currentSize) {
      s_fwError = String("Error escribiendo OTA: ") + Update.errorString();
      Update.abort();
      return;
    }
    s_fwSent += wr;
  } else if (up.status == UPLOAD_FILE_END) {
    if (s_fwError.length()) { Update.abort(); return; }
    if (!Update.end(true)) {
      s_fwError = String("Error finalizando OTA: ") + Update.errorString();
      return;
    }
    s_fwOk = true;
    Serial.printf("[OTA] OK %s %u bytes\n", s_fwName.c_str(), (unsigned)s_fwSent);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    s_fwError = "Subida cancelada";
  }
}

static void handleScreenshot() {
  bool ok = screenshotSave();
  DynamicJsonDocument doc(256);
  doc["ok"] = ok;
  doc["url"] = "/screenshot.bmp";
  String out;
  serializeJson(doc, out);
  sendJson(ok ? 200 : 500, out);
}

static void handleScreenshotFile() {
  if (!screenshotSave()) { server.send(500, "text/plain", "No se pudo capturar"); return; }
  const uint8_t* data = screenshotData();
  size_t len = screenshotSize();
  if (!data || len == 0) { server.send(404, "text/plain", "Sin captura"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "image/bmp", (PGM_P)data, len);
}

static void handleWifiScreen() {
  uiShowWifi();
  sendJson(200, "{\"ok\":true}");
}

static void handleTheme() {
  bool light = server.arg("light").toInt() != 0;
  uiSetTheme(light);
  sendJson(200, light ? "{\"ok\":true,\"theme\":\"light\"}" : "{\"ok\":true,\"theme\":\"dark\"}");
}

static void handleTab() {
  int n = server.arg("n").toInt();
  uiShowTab(n);
  if (server.hasArg("r")) uiSetCryptoRange(server.arg("r").toInt());
  sendJson(200, "{\"ok\":true}");
}

static void handleShow() {
  String name = server.arg("name");
  int n = imagesCount();
  for (int i = 0; i < n; i++) {
    if (imagesGet(i).name == name) {
      uiOpenViewer(i);
      DynamicJsonDocument doc(512);
      doc["ok"] = imagesLastOk();
      doc["name"] = imagesLastName();
      doc["error"] = imagesLastError();
      doc["index"] = i;
      String out;
      serializeJson(doc, out);
      sendJson(200, out);
      return;
    }
  }
  sendJson(404, "{\"ok\":false,\"error\":\"imagen no encontrada\"}");
}

static void handleNext() {
  imagesNext();
  sendJson(200, "{\"ok\":true}");
}

static void handlePrev() {
  imagesPrev();
  sendJson(200, "{\"ok\":true}");
}

static void handleCloseViewer() {
  uiCloseViewer();
  sendJson(200, "{\"ok\":true}");
}

static void handleDelete() {
  String name = server.arg("name");
  name = mpSanitizeName(name);
  if (name.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"nombre invalido\"}"); return; }
  bool ok = imagesDelete(name);
  uiImagesChanged();
  sendJson(ok ? 200 : 404, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"no existe\"}");
}

static void sendWifiScanCache() {
  DynamicJsonDocument doc(4096);
  doc["ok"] = true;
  doc["running"] = false;
  doc["age_ms"] = wifiScanCacheAge();
  JsonArray arr = doc.createNestedArray("networks");
  int n = wifiScanCachedCount();
  for (int i = 0; i < n; i++) {
    JsonObject o = arr.createNestedObject();
    o["ssid"] = wifiScanCachedSSID(i);
    o["rssi"] = wifiScanCachedRSSI(i);
    o["secure"] = wifiScanCachedSecure(i);
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleWifiScan() {
  // El escaneo pausa el AP unos segundos y puede perder la conexion HTTP que
  // lo pidio. Por eso se inicia en segundo plano y la web consulta despues.
  bool force = server.hasArg("force");
  if (!force && wifiScanCacheFresh(120000)) {
    sendWifiScanCache();
    return;
  }
  if (wifiScanState() != MP_WIFI_SCAN_RUNNING) {
    if (!wifiScanStart()) {
      sendJson(503, "{\"ok\":false,\"error\":\"No se pudo iniciar la busqueda.\"}");
      return;
    }
  }
  sendJson(200, "{\"ok\":true,\"running\":true}");
}

static void handleWifiScanResult() {
  int st = wifiScanState();
  if (st == MP_WIFI_SCAN_RUNNING) {
    sendJson(200, "{\"ok\":true,\"running\":true}");
    return;
  }
  if (st == MP_WIFI_SCAN_FAILED) {
    sendJson(503, "{\"ok\":false,\"error\":\"No se pudo buscar redes. Reintenta.\"}");
    return;
  }
  if (wifiScanCacheFresh(120000)) {
    sendWifiScanCache();
    return;
  }
  if (!wifiScanStart()) {
    sendJson(503, "{\"ok\":false,\"error\":\"No se pudo iniciar la busqueda.\"}");
    return;
  }
  sendJson(200, "{\"ok\":true,\"running\":true}");
}

static void handleBrightness() {
  int v = server.arg("v").toInt();
  if (v < 5) v = 5;
  if (v > 100) v = 100;
  displaySetBrightness((uint8_t)v);
  configLock();
  g_cfg.brightness = (uint8_t)v;
  configUnlock();
  if (server.hasArg("save") && server.arg("save").toInt() != 0) configSave();
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  doc["brightness"] = v;
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleWifiPost() {
  String body = server.arg("plain");
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, body)) { sendJson(400, "{\"ok\":false,\"error\":\"JSON invalido\"}"); return; }
  if (doc["forget"] | false) {
    wifiForget();
    sendJson(200, "{\"ok\":true}");
    return;
  }
  String ssid = doc["ssid"] | "";
  String pass = doc["pass"] | "";
  if (ssid.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"SSID vacio\"}"); return; }
  bool ok = wifiConnect(ssid, pass, true);
  sendJson(ok ? 200 : 400, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"no se pudo iniciar\"}");
}

static void handleReboot() {
  sendJson(200, "{\"ok\":true}");
  delay(300);
  ESP.restart();
}

static void handleNotFound() {
  server.send(404, "text/plain", "No encontrado");
}

static void handleAiPush() {
  char out[160];
  uint32_t last = aiMonitorPushLastMs();
  uint32_t age = last ? (uint32_t)(millis() - last) : 0;
  snprintf(out, sizeof(out),
           "{\"ok\":true,\"push\":%s,\"events\":%u,\"age\":%u,\"heap\":%u}",
           aiMonitorPushConnected() ? "true" : "false",
           (unsigned)aiMonitorPushEvents(), (unsigned)age,
           (unsigned)ESP.getFreeHeap());
  server.send(200, "application/json", out);
}

void webuiBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/style.css", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/css", WEB_CSS);
  });
  server.on("/app.js", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "application/javascript", WEB_JS);
  });
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  server.on("/api/geocode", HTTP_GET, handleGeocode);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/ai-push", HTTP_GET, handleAiPush);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/firmware", HTTP_GET, handleFirmwareStatus);
  server.on("/firmware", HTTP_POST, handleFirmwareDone, handleFirmwareUpload);
  server.on("/api/files", HTTP_GET, handleFiles);
  server.on("/api/image", HTTP_GET, handleImageFile);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUpload);
  server.on("/delete", HTTP_POST, handleDelete);
  server.on("/api/delete", HTTP_POST, handleDelete);
  server.on("/api/show", HTTP_GET, handleShow);
  server.on("/api/close", HTTP_GET, handleCloseViewer);
  server.on("/api/next", HTTP_GET, handleNext);
  server.on("/api/prev", HTTP_GET, handlePrev);
  server.on("/api/screenshot", HTTP_GET, handleScreenshot);
  server.on("/screenshot.bmp", HTTP_GET, handleScreenshotFile);
  server.on("/api/wifiscreen", HTTP_GET, handleWifiScreen);
  server.on("/api/tab", HTTP_GET, handleTab);
  server.on("/api/theme", HTTP_GET, handleTheme);
  server.on("/api/wifi", HTTP_POST, handleWifiPost);
  server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi/scan/result", HTTP_GET, handleWifiScanResult);
  server.on("/api/brightness", HTTP_GET, handleBrightness);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[WEB] servidor iniciado en puerto 80");
}

void webuiLoop() {
  server.handleClient();
  if (s_fwRebootAt && (int32_t)(millis() - s_fwRebootAt) >= 0) {
    s_fwRebootAt = 0;
    Serial.println("[OTA] reiniciando...");
    ESP.restart();
  }
}
