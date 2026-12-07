#pragma once
#include <lvgl.h>
#include <Arduino.h>
#include "config.h"

struct ImageItem {
  String   name;
  uint32_t size = 0;
};

void imagesBegin();
int  imagesRescan();
int  imagesCount();
ImageItem imagesGet(int i);
bool imagesDelete(const String& name);
size_t imagesTotalBytes();
size_t imagesUsedBytes();

lv_obj_t* imagesCreateCanvas(lv_obj_t* parent);
void imagesAttachViewer(lv_obj_t* canvas, lv_obj_t* nameLabel, lv_obj_t* statusLabel);
void imagesSetActive(bool active);
void imagesSetChromeVisible(bool visible);
bool imagesShow(int index);
bool imagesLastOk();
String imagesLastError();
String imagesLastName();
void imagesNext();
void imagesPrev();
void imagesTogglePlay();
bool imagesIsPlaying();
int  imagesCurrent();
void imagesLoop();
void imagesClose();
void imagesUnload();

extern volatile int g_gifDbgHasT;
extern volatile int g_gifDbgTrans;
extern volatile int g_gifDbgBg;
extern volatile int g_gifDbgDisp;
extern volatile uint16_t g_gifDbgPal0;
extern volatile uint16_t g_gifDbgPalBg;
