#include "wifi_manager.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "config.h"

/* Si la STA no conecta, reintentar con espera creciente. Asi no se compite
   con el AP cada 20 s (cada intento sintoniza canales y corta el trafico
   del punto de acceso, lo que hacia que la web de configuracion fuera lenta). */
#define WIFI_RETRY_MIN_MS 20000
#define WIFI_RETRY_MAX_MS 300000

WifiInfo g_wifi;
static String s_savedSsid;
static String s_savedPass;
static String s_apSsid;
static uint32_t s_lastReconnect = 0;
static uint32_t s_lastCheck = 0;
static uint32_t s_retryDelay = WIFI_RETRY_MIN_MS;

static volatile int s_scanState = MP_WIFI_SCAN_IDLE;
static bool s_scanQueued = false;
static uint32_t s_scanQueuedAt = 0;
static volatile uint32_t s_scanStartedAt = 0;
static uint32_t s_apGraceUntil = 0;
static uint32_t s_lastScanService = 0;

/* Tras un escaneo el AP puede perder clientes unos segundos (la radio recorre
   canales). No se lanza una conexion STA durante ese margen: si no, el AP no
   recupera a los clientes y la web de configuracion queda inaccesible. */
#define WIFI_AP_GRACE_MS 45000
/* Pequena espera antes de tocar la radio: da tiempo a que la respuesta HTTP
   que pidio el escaneo salga antes de que el AP se pause. */
#define WIFI_SCAN_QUEUE_MS 500

#define WIFI_SCAN_CACHE_MAX 24
static String s_cacheSsid[WIFI_SCAN_CACHE_MAX];
static int32_t s_cacheRssi[WIFI_SCAN_CACHE_MAX];
static bool s_cacheSecure[WIFI_SCAN_CACHE_MAX];
static int s_cacheCount = 0;
static uint32_t s_cacheAt = 0;
static SemaphoreHandle_t s_scanMutex = nullptr;

static inline void scanLock() {
  if (s_scanMutex) xSemaphoreTake(s_scanMutex, portMAX_DELAY);
}
static inline void scanUnlock() {
  if (s_scanMutex) xSemaphoreGive(s_scanMutex);
}

static void loadCreds() {
  Preferences p;
  if (p.begin("mipanel", true)) {
    s_savedSsid = p.getString("ssid", "");
    s_savedPass = p.getString("pass", "");
    p.end();
  }
}

void wifiSave(const String& ssid, const String& pass) {
  s_savedSsid = ssid;
  s_savedPass = pass;
  Preferences p;
  if (p.begin("mipanel", false)) {
    p.putString("ssid", ssid);
    p.putString("pass", pass);
    p.end();
  }
  g_wifi.savedSsid = ssid;
}

void wifiForget() {
  s_savedSsid = "";
  s_savedPass = "";
  s_scanState = MP_WIFI_SCAN_IDLE;
  s_scanQueued = false;
  WiFi.scanDelete();
  WiFi.disconnect(false, true);  // corta STA y borra credenciales del driver
  Preferences p;
  if (p.begin("mipanel", false)) {
    p.remove("ssid");
    p.remove("pass");
    p.end();
  }
  g_wifi.savedSsid = "";
  s_retryDelay = WIFI_RETRY_MIN_MS;
}

static void makeApSsid() {
  String mac = WiFi.macAddress();
  String suffix = mac;
  int c1 = mac.lastIndexOf(':');
  if (c1 > 0) {
    int c2 = mac.lastIndexOf(':', c1 - 1);
    if (c2 > 0) suffix = mac.substring(c2 + 1);
    else suffix = mac.substring(c1 + 1);
  }
  suffix.replace(":", "");
  s_apSsid = String(AP_PREFIX) + suffix;
}

void wifiBegin() {
  if (!s_scanMutex) s_scanMutex = xSemaphoreCreateMutex();
  loadCreds();
  WiFi.persistent(true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  // La reconexion la gestiona wifiLoop con espera creciente; asi no compite
  // con el AP ni con los escaneos.
  WiFi.setAutoReconnect(false);
  makeApSsid();
  bool apOk = WiFi.softAP(s_apSsid.c_str(), AP_PASS);
  delay(100);
  Serial.printf("[WIFI] softAP=%s IP=%s\n", apOk ? "OK" : "ERROR",
                WiFi.softAPIP().toString().c_str());

  WiFi.setHostname("mipanel");

  // Usar explicitamente las credenciales guardadas; WiFi.begin() sin argumentos
  // depende del estado del driver y tras un OTA no siempre arranca la STA.
  if (s_savedSsid.length()) WiFi.begin(s_savedSsid.c_str(), s_savedPass.c_str());
  else WiFi.begin();
  s_lastReconnect = millis();
  s_retryDelay = WIFI_RETRY_MIN_MS;

  configTime(0, 0, "pool.ntp.org", "time.google.com");

  if (MDNS.begin("mipanel")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("[WIFI] mDNS: http://mipanel.local");
  }

  g_wifi.apSsid = s_apSsid;
  g_wifi.savedSsid = s_savedSsid;
  Serial.printf("[WIFI] AP: %s / %s  -> http://192.168.4.1\n", s_apSsid.c_str(), AP_PASS);
  if (s_savedSsid.length()) Serial.printf("[WIFI] STA guardada: %s\n", s_savedSsid.c_str());
}

bool wifiConnect(const String& ssid, const String& pass, bool save) {
  String s = ssid;
  s.trim();
  if (s.length() == 0) return false;
  if (save) wifiSave(s, pass);
  Serial.printf("[WIFI] conectando a %s\n", s.c_str());
  WiFi.scanDelete();
  s_scanState = MP_WIFI_SCAN_IDLE;
  s_scanQueued = false;
  WiFi.disconnect(false, false);
  delay(50);
  WiFi.begin(s.c_str(), pass.c_str());
  s_lastReconnect = millis();
  s_retryDelay = WIFI_RETRY_MIN_MS;
  return true;
}

bool wifiScanStart() {
  // Se encola: wifiScanService() lanza el escaneo ~500 ms despues para que la
  // respuesta HTTP (o el refresco de LVGL) salga antes de pausar el AP.
  if (s_scanState == MP_WIFI_SCAN_RUNNING) return false;
  s_scanQueued = true;
  s_scanQueuedAt = millis() + WIFI_SCAN_QUEUE_MS;
  s_scanState = MP_WIFI_SCAN_RUNNING;
  s_scanStartedAt = millis();
  return true;
}

int wifiScanState() { return s_scanState; }

static void cacheScanResults(int n) {
  scanLock();
  s_cacheCount = 0;
  for (int i = 0; i < n && s_cacheCount < WIFI_SCAN_CACHE_MAX; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;
    // Un mismo SSID puede salir varias veces (repetidores o malla): una sola
    // entrada con la senal mas fuerte.
    bool dup = false;
    for (int k = 0; k < s_cacheCount; k++) {
      if (s_cacheSsid[k] == ssid) { dup = true; break; }
    }
    if (dup) continue;
    int best = WiFi.RSSI(i);
    bool secure = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    for (int j = i + 1; j < n; j++) {
      if (WiFi.SSID(j) == ssid && WiFi.RSSI(j) > best) {
        best = WiFi.RSSI(j);
        secure = WiFi.encryptionType(j) != WIFI_AUTH_OPEN;
      }
    }
    s_cacheSsid[s_cacheCount] = ssid;
    s_cacheRssi[s_cacheCount] = best;
    s_cacheSecure[s_cacheCount] = secure;
    s_cacheCount++;
  }
  s_cacheAt = millis();
  scanUnlock();
}

static void wifiScanTask(void*) {
  if (s_scanState != MP_WIFI_SCAN_RUNNING) { vTaskDelete(NULL); return; }
  s_scanStartedAt = millis();
  // Un intento de conexion STA en curso hace que esp_wifi_scan_start() falle
  // con ESP_ERR_WIFI_STATE: se aborta antes de escanear. No se reanuda aqui;
  // wifiLoop lo reintenta con espera creciente cuando el AP este estable.
  if (WiFi.status() != WL_CONNECTED && s_savedSsid.length()) {
    WiFi.disconnect(false, false);
    delay(20);
  }
  WiFi.scanDelete();
  // Bloqueante dentro de esta tarea: 150 ms por canal (~2 s) y espera de hasta
  // 10 s. En modo async, scanComplete() declaraba fallo a los 6 s.
  int n = WiFi.scanNetworks(false, true, false, 150);
  if (s_scanState == MP_WIFI_SCAN_RUNNING) {
    if (n >= 0) {
      cacheScanResults(n);
      Serial.printf("[WIFI] escaneo OK: %d redes\n", n);
      s_scanState = MP_WIFI_SCAN_DONE;
    } else {
      Serial.println("[WIFI] escaneo fallido");
      s_scanState = MP_WIFI_SCAN_FAILED;
    }
    WiFi.scanDelete();
    s_apGraceUntil = millis() + WIFI_AP_GRACE_MS;
  }
  vTaskDelete(NULL);
}

void wifiScanService() {
  uint32_t now = millis();
  if (now - s_lastScanService < 100) return;
  s_lastScanService = now;

  if (s_scanQueued) {
    if ((int32_t)(now - s_scanQueuedAt) < 0) return;
    s_scanQueued = false;
    // Tarea propia para que el escaneo bloqueante no pare LVGL ni el servidor
    // web. Da 10 s de margen; scanComplete() en modo async fallaba a los 6 s.
    if (xTaskCreatePinnedToCore(wifiScanTask, "wifi_scan", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
      Serial.println("[WIFI] no se pudo crear la tarea de escaneo");
      s_scanState = MP_WIFI_SCAN_FAILED;
      s_apGraceUntil = now + WIFI_AP_GRACE_MS;
    }
    return;
  }

  // Red de seguridad por si la tarea se quedara colgada.
  if (s_scanState == MP_WIFI_SCAN_RUNNING && s_scanStartedAt &&
      now - s_scanStartedAt > 15000) {
    Serial.println("[WIFI] escaneo agotado");
    s_scanState = MP_WIFI_SCAN_FAILED;
    s_apGraceUntil = now + WIFI_AP_GRACE_MS;
  }
}

bool wifiScanCacheFresh(uint32_t maxAgeMs) {
  return s_cacheAt != 0 && (uint32_t)(millis() - s_cacheAt) <= maxAgeMs;
}

uint32_t wifiScanCacheAge() {
  return s_cacheAt ? (uint32_t)(millis() - s_cacheAt) : 0xFFFFFFFFu;
}

int wifiScanCachedCount() {
  scanLock();
  int n = s_cacheCount;
  scanUnlock();
  return n;
}

String wifiScanCachedSSID(int i) {
  scanLock();
  String ssid = (i >= 0 && i < s_cacheCount) ? s_cacheSsid[i] : String();
  scanUnlock();
  return ssid;
}

int32_t wifiScanCachedRSSI(int i) {
  scanLock();
  int32_t rssi = (i >= 0 && i < s_cacheCount) ? s_cacheRssi[i] : 0;
  scanUnlock();
  return rssi;
}

bool wifiScanCachedSecure(int i) {
  scanLock();
  bool secure = (i >= 0 && i < s_cacheCount) ? s_cacheSecure[i] : false;
  scanUnlock();
  return secure;
}

void wifiLoop() {
  wifiScanService();

  uint32_t now = millis();
  if (now - s_lastCheck < 1000) return;
  s_lastCheck = now;

  bool was = g_wifi.connected;
  g_wifi.connected = (WiFi.status() == WL_CONNECTED);
  if (g_wifi.connected) {
    IPAddress ip = WiFi.localIP();
    g_wifi.ip = ip.toString();
    g_wifi.rssi = WiFi.RSSI();
    s_retryDelay = WIFI_RETRY_MIN_MS;
    if (!was) Serial.printf("[WIFI] conectada IP=%s RSSI=%d\n", g_wifi.ip.c_str(), (int)g_wifi.rssi);
  } else {
    g_wifi.ip = "0.0.0.0";
    g_wifi.rssi = 0;
    // Si hay un cliente conectado al AP (alguien configurando desde el movil),
    // no se intenta la STA: el intento tarda varios segundos, salta de canal y
    // corta la carga del panel web.
    bool apBusy = WiFi.softAPgetStationNum() > 0;
    static bool apBusyPrev = false;
    if (apBusy && !apBusyPrev) {
      // Cancela un intento STA que ya estuviera en curso al entrar el cliente.
      WiFi.disconnect(false, false);
      s_lastReconnect = now;
    }
    apBusyPrev = apBusy;
    if (s_savedSsid.length() > 0 && s_scanState != MP_WIFI_SCAN_RUNNING && !apBusy &&
        (int32_t)(millis() - s_apGraceUntil) >= 0 &&
        now - s_lastReconnect >= s_retryDelay) {
      s_lastReconnect = now;
      Serial.printf("[WIFI] reintentando STA %s (espera %lus)\n",
                    s_savedSsid.c_str(), (unsigned long)(s_retryDelay / 1000));
      WiFi.begin(s_savedSsid.c_str(), s_savedPass.c_str());
      if (s_retryDelay < WIFI_RETRY_MAX_MS) {
        uint32_t next = s_retryDelay * 2;
        s_retryDelay = next > WIFI_RETRY_MAX_MS ? WIFI_RETRY_MAX_MS : next;
      }
    }
  }
  g_wifi.apSsid = s_apSsid;
  g_wifi.savedSsid = wifiSavedSsid();
}

String wifiApSsid()         { return s_apSsid; }
String wifiSavedSsid() {
  if (s_savedSsid.length()) return s_savedSsid;
  if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
  return String("");
}

String wifiConnectedSsid() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
  return String("");
}
