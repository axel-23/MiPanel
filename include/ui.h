#pragma once
#include <Arduino.h>
#include <lvgl.h>

void uiBegin();
void uiLoop();
void uiImagesChanged();
void uiOpenViewer(int index);
void uiCloseViewer();
bool uiViewerActive();
void uiShowWifi();
void uiShowTab(int n);
void uiSetCryptoRange(int r);
void uiSetTheme(bool light);
void uiToast(const char* msg);
String uiDebugInfo();
