#include "wifi_manager.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "config.h"

WifiInfo g_wifi;
static String s_savedSsid;
static String s_savedPass;
static String s_apSsid;
static uint32_t s_lastReconnect = 0;
static uint32_t s_lastCheck = 0;
static uint32_t s_connectDeadline = 0;
static bool     s_staGaveUp = false;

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
  WiFi.disconnect(true, true);  // apaga STA y borra la configuracion del driver
  Preferences p;
  if (p.begin("mipanel", false)) {
    p.remove("ssid");
    p.remove("pass");
    p.end();
  }
  g_wifi.savedSsid = "";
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
  loadCreds();
  WiFi.persistent(true);
  WiFi.setSleep(false);
  WiFi.mode(WIFI_AP_STA);
  makeApSsid();
  bool apOk = WiFi.softAP(s_apSsid.c_str(), AP_PASS);
  delay(100);
  Serial.printf("[WIFI] softAP=%s IP=%s\n", apOk ? "OK" : "ERROR",
                WiFi.softAPIP().toString().c_str());

  // WiFi.begin() sin argumentos usa la ultima red guardada por el driver ESP32.
  WiFi.begin();
  s_connectDeadline = millis() + 30000;
  s_staGaveUp = false;
  WiFi.setAutoReconnect(false);
  WiFi.setHostname("mipanel");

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
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.begin(s.c_str(), pass.c_str());
  s_lastReconnect = millis();
  s_connectDeadline = millis() + 20000;
  s_staGaveUp = false;
  return true;
}

void wifiLoop() {
  uint32_t now = millis();
  if (now - s_lastCheck < 1000) return;
  s_lastCheck = now;

  bool was = g_wifi.connected;
  g_wifi.connected = (WiFi.status() == WL_CONNECTED);
  if (g_wifi.connected) {
    IPAddress ip = WiFi.localIP();
    g_wifi.ip = ip.toString();
    g_wifi.rssi = WiFi.RSSI();
    s_staGaveUp = false;
    if (!was) Serial.printf("[WIFI] conectada IP=%s RSSI=%d\n", g_wifi.ip.c_str(), (int)g_wifi.rssi);
  } else {
    g_wifi.ip = "0.0.0.0";
    g_wifi.rssi = 0;
    if (s_savedSsid.length() > 0 && !s_staGaveUp && s_connectDeadline &&
        (int32_t)(now - s_connectDeadline) >= 0) {
      // Un solo intento: si falla, dejamos el AP estable en vez de escanear en bucle.
      WiFi.disconnect(true, false);
      s_staGaveUp = true;
      s_connectDeadline = 0;
      Serial.println("[WIFI] no se pudo conectar a la red guardada; AP solamente");
    }
  }
  g_wifi.apSsid = s_apSsid;
  g_wifi.savedSsid = wifiSavedSsid();
}

int wifiScan() {
  WiFi.scanDelete();
  int n = WiFi.scanNetworks(false, true);
  return n < 0 ? 0 : n;
}

String wifiScanSSID(int i)  { return WiFi.SSID(i); }
int32_t wifiScanRSSI(int i) { return WiFi.RSSI(i); }
bool wifiScanSecure(int i)  { return WiFi.encryptionType(i) != WIFI_AUTH_OPEN; }
String wifiApSsid()         { return s_apSsid; }
String wifiSavedSsid() {
  if (s_savedSsid.length()) return s_savedSsid;
  if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
  return String("");
}
