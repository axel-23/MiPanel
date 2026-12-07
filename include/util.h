#pragma once
#include <Arduino.h>

String mpRemoveAccents(String s);
String mpFormatMoney(double v, const String& currency);
String mpFormatChange(double v);
String mpHumanBytes(size_t n);
String mpUrlEncode(const String& s);
String mpSanitizeName(const String& name);
bool   mpHasImageExt(const String& name);
String mpTimeHM(time_t epoch, int32_t offsetSec);
String mpDayName(const String& yyyymmdd);
String mpUptime();
const char* mpResetReasonText();
