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

int     wifiScan();
String  wifiScanSSID(int i);
int32_t wifiScanRSSI(int i);
bool    wifiScanSecure(int i);

String wifiApSsid();
String wifiSavedSsid();
