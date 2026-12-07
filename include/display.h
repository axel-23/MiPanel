#pragma once
#include <stdint.h>

void displayDrawBitmap(int x, int y, int w, int h, const uint16_t* data);
uint32_t displayFrameCount();
void displaySetBrightness(uint8_t percent);
uint8_t displayGetBrightness();
void displaySetBacklight(bool on);
