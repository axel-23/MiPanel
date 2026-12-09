#pragma once
#include <Arduino.h>

struct WifiInfo {
  bool    connected = false;
  String  ip        = "0.0.0.0";
  int32_t rssi      = 0;
  String  apSsid;
  String  savedSsid;
};

extern WifiInfo g_wifi;

void wifiBegin();
void wifiLoop();

bool wifiConnect(const String& ssid, const String& pass, bool save);
void wifiForget();
void wifiSave(const String& ssid, const String& pass);

/* Escaneo en una tarea propia: la UI y la web nunca se bloquean. El estado y
   los resultados se cachean en wifi_manager (30 s) para no repetir el corte
   del AP si el cliente pierde la conexion durante la busqueda. */
#define MP_WIFI_SCAN_IDLE     0
#define MP_WIFI_SCAN_DONE     1
#define MP_WIFI_SCAN_RUNNING  (-1)
#define MP_WIFI_SCAN_FAILED   (-2)

bool wifiScanStart();
int  wifiScanState();
void wifiScanService();

bool     wifiScanCacheFresh(uint32_t maxAgeMs = 30000);
uint32_t wifiScanCacheAge();
int      wifiScanCachedCount();
String   wifiScanCachedSSID(int i);
int32_t  wifiScanCachedRSSI(int i);
bool     wifiScanCachedSecure(int i);

String wifiApSsid();
String wifiSavedSsid();
String wifiConnectedSsid();
