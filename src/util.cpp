#include "util.h"
#include <ctime>
#include <esp_system.h>

String mpRemoveAccents(String s) {
  String o;
  o.reserve(s.length());
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if (c == 0xC3 && i + 1 < s.length()) {
      uint8_t d = (uint8_t)s[i + 1];
      char r = 0;
      switch (d) {
        case 0xA1: case 0x81: r = 'a'; break;
        case 0xA9: case 0x89: r = 'e'; break;
        case 0xAD: case 0x8D: r = 'i'; break;
        case 0xB3: case 0x93: r = 'o'; break;
        case 0xBA: case 0x9A: r = 'u'; break;
        case 0xBC: case 0x9C: r = 'u'; break;
        case 0xB1: case 0x91: r = 'n'; break;
        default: break;
      }
      if (r) { o += r; i++; continue; }
    }
    o += (char)c;
  }
  return o;
}

static String groupThousands(const String& digits) {
  String out;
  int n = digits.length();
  for (int i = 0; i < n; i++) {
    if (i > 0 && ((n - i) % 3) == 0) out += ',';
    out += digits[i];
  }
  return out;
}

String mpFormatMoney(double v, const String& currency) {
  char raw[40];
  if (v >= 1000.0) snprintf(raw, sizeof(raw), "%.0f", v);
  else if (v >= 1.0) snprintf(raw, sizeof(raw), "%.2f", v);
  else if (v >= 0.01) snprintf(raw, sizeof(raw), "%.4f", v);
  else snprintf(raw, sizeof(raw), "%.6f", v);

  String s(raw);
  String intPart = s;
  String decPart;
  int dot = s.indexOf('.');
  if (dot >= 0) { intPart = s.substring(0, dot); decPart = s.substring(dot); }
  String grouped = groupThousands(intPart);

  String cur = currency;
  cur.toLowerCase();
  String prefix;
  if (cur == "usd") prefix = "$";
  else if (cur == "eur") prefix = "EUR ";
  else if (cur == "gbp") prefix = "GBP ";
  else { prefix = cur; prefix.toUpperCase(); prefix += " "; }
  return prefix + grouped + decPart;
}

String mpFormatChange(double v) {
  char b[24];
  snprintf(b, sizeof(b), "%+.2f%%", v);
  return String(b);
}

String mpHumanBytes(size_t n) {
  char b[24];
  if (n >= 1024UL * 1024UL) snprintf(b, sizeof(b), "%.1f MB", n / 1048576.0);
  else if (n >= 1024) snprintf(b, sizeof(b), "%.1f KB", n / 1024.0);
  else snprintf(b, sizeof(b), "%u B", (unsigned)n);
  return String(b);
}

String mpUrlEncode(const String& s) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      out += (char)c;
    } else if (c == ' ') {
      out += '+';
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 15];
    }
  }
  return out;
}

String mpSanitizeName(const String& name) {
  String out;
  for (size_t i = 0; i < name.length() && out.length() < 64; i++) {
    char c = name[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' || c == ' ') {
      out += c;
    }
  }
  out.trim();
  while (out.startsWith(".")) out.remove(0, 1);
  return out;
}

static String lowerExt(const String& name) {
  int dot = name.lastIndexOf('.');
  if (dot < 0) return "";
  String e = name.substring(dot + 1);
  e.toLowerCase();
  return e;
}

bool mpHasImageExt(const String& name) {
  String e = lowerExt(name);
  return e == "jpg" || e == "jpeg" || e == "png" || e == "gif";
}

String mpTimeHM(time_t epoch, int32_t offsetSec) {
  if (epoch < 1600000000) return "--:--";
  time_t local = epoch + offsetSec;
  struct tm* tp = std::gmtime(&local);
  if (!tp) return "--:--";
  struct tm tm = *tp;
  char b[8];
  std::strftime(b, sizeof(b), "%H:%M", &tm);
  return String(b);
}

String mpDayName(const String& d) {
  int y = 0, m = 0, day = 0;
  if (sscanf(d.c_str(), "%d-%d-%d", &y, &m, &day) != 3) return d;
  struct tm tm = {};
  tm.tm_year = y - 1900;
  tm.tm_mon = m - 1;
  tm.tm_mday = day;
  tm.tm_hour = 12;
  std::mktime(&tm);
  static const char* names[] = {"Dom", "Lun", "Mar", "Mie", "Jue", "Vie", "Sab"};
  if (tm.tm_wday < 0 || tm.tm_wday > 6) return d;
  return String(names[tm.tm_wday]);
}

String mpUptime() {
  uint32_t s = millis() / 1000;
  char b[32];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu",
           (unsigned long)(s / 86400), (unsigned long)((s / 3600) % 24),
           (unsigned long)((s / 60) % 60), (unsigned long)(s % 60));
  return String(b);
}

const char* mpResetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "poweron";
    case ESP_RST_EXT:     return "reset externo";
    case ESP_RST_SW:      return "software";
    case ESP_RST_PANIC:   return "panic";
    case ESP_RST_INT_WDT: return "watchdog interrupt";
    case ESP_RST_TASK_WDT:return "watchdog tarea";
    case ESP_RST_WDT:     return "watchdog";
    case ESP_RST_BROWNOUT:return "brownout (alimentacion)";
    case ESP_RST_SDIO:    return "sdio";
    default:              return "desconocido";
  }
}
