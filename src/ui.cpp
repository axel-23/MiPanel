#include "ui.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <Esp.h>
#include <esp_heap_caps.h>
#include <ctime>
#include "config.h"
#include "app_config.h"
#include "wifi_manager.h"
#include "net_weather.h"
#include "net_crypto.h"
#include "images.h"
#include "ai_monitor.h"
#include "util.h"
#include "display.h"

/* ---------------- colours ---------------- */
static bool     s_lightTheme = false;
static uint32_t C_BG     = 0x0B0F14;
static uint32_t C_PANEL  = 0x141B24;
static uint32_t C_PANEL2 = 0x1B2633;
static uint32_t C_TEXT   = 0xE5E7EB;
static uint32_t C_MUTED  = 0x94A3B8;
static uint32_t C_LINE   = 0x263244;
static uint32_t C_ACCENT = 0x22D3EE;
static uint32_t C_GREEN  = 0x22C55E;
static uint32_t C_RED    = 0xEF4444;
static uint32_t C_YELLOW = 0xFBBF24;
static uint32_t C_BLUE   = 0x60A5FA;

static void paletteApply() {
  if (s_lightTheme) {
    C_BG     = 0xF3F7FC;
    C_PANEL  = 0xFFFFFF;
    C_PANEL2 = 0xEAF2FB;
    C_TEXT   = 0x0F172A;
    C_MUTED  = 0x5B6B82;
    C_LINE   = 0xD6E2EE;
    C_ACCENT = 0x0891B2;
    C_GREEN  = 0x059669;
    C_RED    = 0xE11D48;
    C_YELLOW = 0xF59E0B;
    C_BLUE   = 0x2563EB;
  } else {
    C_BG     = 0x0B0F14;
    C_PANEL  = 0x141B24;
    C_PANEL2 = 0x1B2633;
    C_TEXT   = 0xE5E7EB;
    C_MUTED  = 0x94A3B8;
    C_LINE   = 0x263244;
    C_ACCENT = 0x22D3EE;
    C_GREEN  = 0x22C55E;
    C_RED    = 0xEF4444;
    C_YELLOW = 0xFBBF24;
    C_BLUE   = 0x60A5FA;
  }
}

/* ---------------- objects ---------------- */
static lv_obj_t* scrMain = nullptr;
static lv_obj_t* scrViewer = nullptr;
static lv_obj_t* scrWifi = nullptr;

static lv_obj_t* pageWeather = nullptr;
static lv_obj_t* pageCrypto = nullptr;
static lv_obj_t* pageImages = nullptr;
static lv_obj_t* pageSettings = nullptr;
static lv_obj_t* dockBtn[5] = {nullptr};
static lv_obj_t* dockIcon[5] = {nullptr};
static lv_obj_t* dockText[5] = {nullptr};
static lv_obj_t* settingsWifi = nullptr;
static lv_obj_t* settingsIp = nullptr;
static lv_obj_t* settingsVersion = nullptr;
static lv_obj_t* settingsScreen = nullptr;
static lv_obj_t* settingsSlide = nullptr;
static lv_obj_t* settingsTheme = nullptr;
static lv_obj_t* settingsBrightness = nullptr;
static lv_obj_t* settingsBrightVal = nullptr;
static int       s_curTab = 0;
static bool      s_autoViewer = false;
static int       s_nextImage = 0;
static uint32_t  s_screenAt = 0;

static lv_obj_t* timeLabel = nullptr;
static lv_obj_t* wifiArc = nullptr;
static lv_obj_t* wifiBars[4] = {nullptr};

static lv_obj_t* wxCity = nullptr;
static lv_obj_t* wxTemp = nullptr;
static lv_obj_t* wxDesc = nullptr;
static lv_obj_t* wxFeels = nullptr;
static lv_obj_t* wxHum = nullptr;
static lv_obj_t* wxWind = nullptr;
static lv_obj_t* wxUpdated = nullptr;
static lv_obj_t* wxIcon = nullptr;
static lv_obj_t* wxDayName[3] = {nullptr};
static lv_obj_t* wxDayIcon[3] = {nullptr};
static lv_obj_t* wxDayTemp[3] = {nullptr};
static lv_obj_t* wxDayDesc[3] = {nullptr};

static lv_obj_t* coinBox = nullptr;
static lv_obj_t* coinUpdated = nullptr;
static lv_obj_t* coinSingle = nullptr;
static lv_obj_t* coinSingleSym = nullptr;
static lv_obj_t* coinSingleName = nullptr;
static lv_obj_t* coinSinglePrice = nullptr;
static lv_obj_t* coinSingleChange = nullptr;
static lv_obj_t* coinCanvas = nullptr;
static lv_obj_t* coinChartMsg = nullptr;
static lv_obj_t* coinAxisMax = nullptr;
static lv_obj_t* coinAxisMid = nullptr;
static lv_obj_t* coinAxisMin = nullptr;
static lv_color_t* s_chartBuf = nullptr;
static lv_obj_t* coinRangeBtn[4] = {nullptr};
static lv_obj_t* coinStatMax = nullptr;
static lv_obj_t* coinStatMin = nullptr;
static lv_obj_t* coinStatChg = nullptr;
static lv_obj_t* coinBackBtn = nullptr;
static int s_detailIndex = -1;
static int s_histRange = 0;
static uint32_t s_histRequestAt = 0;

#define CHART_W 432
#define CHART_H 120
#define CHART_PAD_R 58
#define CHART_PRICE_TOP 4
#define CHART_PRICE_BOTTOM 92
#define CHART_VOL_TOP 98
#define CHART_VOL_BOTTOM 118
#define CHART_PLOT_W (CHART_W - CHART_PAD_R - 1)

static lv_obj_t* imgCount = nullptr;
static lv_obj_t* imgList = nullptr;

static lv_obj_t* viewerCanvas = nullptr;
static lv_obj_t* viewerName = nullptr;
static lv_obj_t* viewerIndex = nullptr;
static lv_obj_t* viewerInfo = nullptr;
static lv_obj_t* viewerPlay = nullptr;
static lv_obj_t* viewerTop = nullptr;
static lv_obj_t* viewerBot = nullptr;
static uint32_t  viewerControlsAt = 0;
static bool      viewerControlsVisible = true;

static lv_obj_t* wifiStatus = nullptr;
static lv_obj_t* wifiList = nullptr;
static lv_obj_t* wifiPass = nullptr;
static lv_obj_t* wifiKb = nullptr;
static lv_obj_t* wifiSelected = nullptr;
static lv_obj_t* wifiConnectBtn = nullptr;
static lv_obj_t* wifiSuccess = nullptr;
static lv_obj_t* wifiSuccessDetail = nullptr;
static String    s_selSsid;
static String    s_scanSsid[16];
static int       s_scanCount = 0;
static bool      s_scanPolling = false;
static uint32_t  s_statusHoldUntil = 0;

enum WifiUiState { WIFI_UI_IDLE, WIFI_UI_CONNECTING, WIFI_UI_SUCCESS, WIFI_UI_ERROR };
static WifiUiState s_wifiUiState = WIFI_UI_IDLE;
static uint32_t    s_wifiConnectAt = 0;
static String      s_wifiPendingSsid;

/* ---------------- AI monitor ---------------- */
static lv_obj_t* pageAi = nullptr;
static lv_obj_t* aiScroll = nullptr;
static lv_obj_t* aiStatusPill = nullptr;
static lv_obj_t* aiStatus = nullptr;
#define AI_MAX_CHIPS 3
static lv_obj_t* aiSessions = nullptr;
static lv_obj_t* aiChip[AI_MAX_CHIPS] = {nullptr};
static lv_obj_t* aiChipDot[AI_MAX_CHIPS] = {nullptr};
static lv_obj_t* aiChipLabel[AI_MAX_CHIPS] = {nullptr};
static int       s_aiChipMap[AI_MAX_CHIPS] = {-1, -1, -1};
static lv_obj_t* aiListBtn = nullptr;
static lv_obj_t* aiRefreshBtn = nullptr;
static lv_obj_t* aiPendingBanner = nullptr;
static lv_obj_t* aiPendingBannerIcon = nullptr;
static lv_obj_t* aiPendingBannerTitle = nullptr;
static lv_obj_t* aiPendingBannerText = nullptr;
static lv_obj_t* aiReviewBtn = nullptr;
static lv_obj_t* aiSessionCard = nullptr;
static lv_obj_t* aiSessionTitle = nullptr;
static lv_obj_t* aiSessionStatus = nullptr;
static lv_obj_t* aiSessionMeta = nullptr;
static lv_obj_t* aiPhaseDot = nullptr;
static lv_obj_t* aiPhase = nullptr;
static lv_obj_t* aiPreviewBox = nullptr;
static lv_obj_t* aiPreviewTag = nullptr;
static lv_obj_t* aiPreview = nullptr;
static lv_obj_t* aiSessionStats = nullptr;
static lv_obj_t* aiSessionMoreBtn = nullptr;
static lv_obj_t* aiActivityCard = nullptr;
static lv_obj_t* aiEventDot[AI_MAX_EVENTS] = {nullptr};
static lv_obj_t* aiEventText[AI_MAX_EVENTS] = {nullptr};
static lv_obj_t* aiEventAge[AI_MAX_EVENTS] = {nullptr};
static lv_obj_t* aiInfoCard = nullptr;
static lv_obj_t* aiInfoTitle = nullptr;
static lv_obj_t* aiInfoText = nullptr;
static lv_obj_t* aiModal = nullptr;
static lv_obj_t* aiModalList = nullptr;
static lv_obj_t* aiModalBtn[AI_MAX_SESSIONS] = {nullptr};
static lv_obj_t* aiModalDot[AI_MAX_SESSIONS] = {nullptr};
static lv_obj_t* aiModalLabel[AI_MAX_SESSIONS] = {nullptr};
static lv_obj_t* aiModalSub[AI_MAX_SESSIONS] = {nullptr};
static lv_obj_t* aiModalState[AI_MAX_SESSIONS] = {nullptr};
static lv_obj_t* aiModalAge[AI_MAX_SESSIONS] = {nullptr};
static int       s_aiListMap[AI_MAX_SESSIONS] = {-1, -1, -1, -1, -1};
static lv_obj_t* aiDetailModal = nullptr;
static lv_obj_t* aiDetailKind = nullptr;
static lv_obj_t* aiDetailState = nullptr;
static lv_obj_t* aiDetailTitle = nullptr;
static lv_obj_t* aiDetailMeta = nullptr;
static lv_obj_t* aiDetailStats = nullptr;
static lv_obj_t* aiDetailTag = nullptr;
static lv_obj_t* aiDetailText = nullptr;
static String    s_aiDetailId;
static uint32_t  s_aiDetailAt = 0;
static String    s_aiDetailShown;
static lv_obj_t* aiReqModal = nullptr;
static lv_obj_t* aiReqKind = nullptr;
static lv_obj_t* aiReqSession = nullptr;
static lv_obj_t* aiReqTitle = nullptr;
static lv_obj_t* aiReqRiskPill = nullptr;
static lv_obj_t* aiReqRisk = nullptr;
static lv_obj_t* aiReqTextBox = nullptr;
static lv_obj_t* aiReqText = nullptr;
static lv_obj_t* aiReqOptions = nullptr;
static lv_obj_t* aiReqOptionBtn[AI_MAX_OPTIONS] = {nullptr};
static lv_obj_t* aiReqOptionLabel[AI_MAX_OPTIONS] = {nullptr};
static lv_obj_t* aiReqOtherBtn = nullptr;
static lv_obj_t* aiPermitBtn = nullptr;
static lv_obj_t* aiAlwaysBtn = nullptr;
static lv_obj_t* aiDenyBtn = nullptr;
static lv_obj_t* aiKbModal = nullptr;
static lv_obj_t* aiKbTitle = nullptr;
static lv_obj_t* aiKbText = nullptr;
static lv_obj_t* aiKb = nullptr;
static lv_obj_t* aiBadge = nullptr;
static lv_obj_t* aiPinModal = nullptr;
static lv_obj_t* aiPinDots = nullptr;
static lv_obj_t* aiPinMsg = nullptr;
static lv_obj_t* aiPinMatrix = nullptr;
static AiState    s_ai;
static uint32_t   s_aiVersion = 0;
static bool       s_aiBuilt = false;
static bool       s_aiUnlocked = false;
static bool       s_aiPinEnabled = false;
static String     s_aiPinBuf;
static String     s_aiSelectedId;
static String     s_aiAnswerKey;
static String     s_aiActionId;
static String     s_aiShownReqId;
static String     s_aiDismissedId;
static uint16_t   s_aiPendingSeen = 0;
static String     s_aiErrorShown;
static uint32_t   s_aiActionAt = 0;
static bool       s_aiBusy = false;
static bool       s_aiKbRemove = false;
static bool       s_aiAlwaysArmed = false;
static uint32_t   s_aiAlwaysAt = 0;

static lv_obj_t* toast = nullptr;
static uint32_t  toastUntil = 0;

/* ---------------- helpers ---------------- */
static lv_obj_t* mkLabel(lv_obj_t* parent, const char* text, const lv_font_t* font,
                         uint32_t color, int x, int y, int w, int h,
                         lv_text_align_t align = LV_TEXT_ALIGN_LEFT) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_size(l, w, h);
  lv_obj_set_style_text_align(l, align, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

static lv_obj_t* mkPanel(lv_obj_t* parent, int x, int y, int w, int h,
                         uint32_t color, int radius) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_border_color(o, lv_color_hex(C_LINE), 0);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

static lv_obj_t* mkButton(lv_obj_t* parent, const char* text, int x, int y, int w, int h,
                          lv_event_cb_t cb, void* user, bool primary = false) {
  lv_obj_t* b = lv_btn_create(parent);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_radius(b, 9, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(primary ? C_ACCENT : C_PANEL2), 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, lv_color_hex(primary ? C_ACCENT : C_LINE), 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(primary ? 0x06222A : C_TEXT), 0);
  lv_obj_center(l);
  if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  return b;
}

static uint32_t themeQ(uint32_t hex) {
  return lv_color_to32(lv_color_hex(hex));
}

static uint32_t themeMap(uint32_t c) {
  struct Pair { uint32_t dark, light; };
  static const Pair pairs[] = {
    {0x0B0F14, 0xF3F7FC}, {0x141B24, 0xFFFFFF}, {0x1B2633, 0xEAF2FB},
    {0xE5E7EB, 0x0F172A}, {0x94A3B8, 0x5B6B82}, {0x263244, 0xD6E2EE},
    {0x22D3EE, 0x0891B2}, {0x22C55E, 0x059669}, {0xEF4444, 0xE11D48},
    {0xFBBF24, 0xF59E0B}, {0x60A5FA, 0x2563EB},
  };
  for (const Pair& p : pairs) {
    if (c == themeQ(p.dark) || c == themeQ(p.light)) {
      return themeQ(s_lightTheme ? p.light : p.dark);
    }
  }
  return c;
}

static void themeApplyObj(lv_obj_t* obj) {
  if (!obj) return;
  const lv_part_t parts[2] = {LV_PART_MAIN, LV_PART_ITEMS};
  for (int pi = 0; pi < 2; pi++) {
    lv_part_t part = parts[pi];
    if (lv_obj_get_style_bg_opa(obj, part) > LV_OPA_TRANSP) {
      uint32_t c = lv_color_to32(lv_obj_get_style_bg_color(obj, part));
      uint32_t n = themeMap(c);
      if (n != c) lv_obj_set_style_bg_color(obj, lv_color_hex(n), part);
    }
    uint32_t t = lv_color_to32(lv_obj_get_style_text_color(obj, part));
    uint32_t tn = themeMap(t);
    if (tn != t) lv_obj_set_style_text_color(obj, lv_color_hex(tn), part);
    if (lv_obj_get_style_border_width(obj, part) > 0) {
      uint32_t b = lv_color_to32(lv_obj_get_style_border_color(obj, part));
      uint32_t bn = themeMap(b);
      if (bn != b) lv_obj_set_style_border_color(obj, lv_color_hex(bn), part);
    }
  }
  uint32_t n = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < n; i++) themeApplyObj(lv_obj_get_child(obj, i));
}

static void addCircle(lv_obj_t* p, int x, int y, int d, uint32_t color) {
  lv_obj_t* o = lv_obj_create(p);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, d, d);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static void addRect(lv_obj_t* p, int x, int y, int w, int h, uint32_t color, int radius = 3) {
  lv_obj_t* o = lv_obj_create(p);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static void cloud(lv_obj_t* p, int ox, int oy, float s, uint32_t color) {
  addCircle(p, ox + (int)(14 * s), oy + (int)(34 * s), (int)(34 * s), color);
  addCircle(p, ox + (int)(34 * s), oy + (int)(22 * s), (int)(44 * s), color);
  addCircle(p, ox + (int)(60 * s), oy + (int)(36 * s), (int)(30 * s), color);
  addRect(p, ox + (int)(14 * s), oy + (int)(48 * s), (int)(76 * s), (int)(24 * s), color, (int)(12 * s));
}

static void buildWeatherIcon(lv_obj_t* parent, WIcon icon, int size) {
  if (!parent) return;
  lv_obj_clean(parent);
  float s = size / 100.0f;
  switch (icon) {
    case WI_SUN:
      addCircle(parent, (int)(20 * s), (int)(20 * s), (int)(60 * s), C_YELLOW);
      for (int i = 0; i < 4; i++) {
        int x = (int)((i == 0 ? 46 : i == 1 ? 46 : i == 2 ? 8 : 84) * s);
        int y = (int)((i == 0 ? 4 : i == 1 ? 88 : i == 2 ? 46 : 46) * s);
        int w = (i < 2) ? (int)(8 * s) : (int)(8 * s);
        int h = (i < 2) ? (int)(10 * s) : (int)(10 * s);
        addRect(parent, x, y, w, h, C_YELLOW, 2);
      }
      break;
    case WI_MOON:
      addCircle(parent, (int)(24 * s), (int)(20 * s), (int)(56 * s), C_YELLOW);
      addCircle(parent, (int)(34 * s), (int)(34 * s), (int)(10 * s), 0xD97706);
      addCircle(parent, (int)(52 * s), (int)(28 * s), (int)(7 * s), 0xD97706);
      addCircle(parent, (int)(46 * s), (int)(54 * s), (int)(12 * s), 0xD97706);
      break;
    case WI_CLOUD:
      cloud(parent, 0, (int)(12 * s), s, C_TEXT);
      break;
    case WI_PARTLY:
      addCircle(parent, (int)(12 * s), (int)(10 * s), (int)(42 * s), C_YELLOW);
      cloud(parent, (int)(10 * s), (int)(32 * s), s * 0.86f, C_TEXT);
      break;
    case WI_PARTLY_NIGHT:
      addCircle(parent, (int)(16 * s), (int)(8 * s), (int)(40 * s), C_YELLOW);
      addCircle(parent, (int)(28 * s), (int)(20 * s), (int)(7 * s), 0xD97706);
      cloud(parent, (int)(12 * s), (int)(34 * s), s * 0.86f, C_TEXT);
      break;
    case WI_FOG:
      addRect(parent, (int)(10 * s), (int)(30 * s), (int)(80 * s), (int)(8 * s), C_MUTED, (int)(4 * s));
      addRect(parent, (int)(18 * s), (int)(46 * s), (int)(66 * s), (int)(8 * s), C_MUTED, (int)(4 * s));
      addRect(parent, (int)(10 * s), (int)(62 * s), (int)(80 * s), (int)(8 * s), C_MUTED, (int)(4 * s));
      break;
    case WI_DRIZZLE:
      cloud(parent, 0, (int)(6 * s), s * 0.9f, C_TEXT);
      addRect(parent, (int)(26 * s), (int)(72 * s), (int)(5 * s), (int)(10 * s), C_BLUE, 2);
      addRect(parent, (int)(46 * s), (int)(76 * s), (int)(5 * s), (int)(10 * s), C_BLUE, 2);
      addRect(parent, (int)(66 * s), (int)(72 * s), (int)(5 * s), (int)(10 * s), C_BLUE, 2);
      break;
    case WI_RAIN:
      cloud(parent, 0, (int)(2 * s), s * 0.9f, C_TEXT);
      for (int i = 0; i < 3; i++) addRect(parent, (int)((24 + i * 20) * s), (int)(70 * s), (int)(6 * s), (int)(18 * s), C_BLUE, 2);
      break;
    case WI_SNOW:
      cloud(parent, 0, (int)(2 * s), s * 0.9f, C_TEXT);
      addCircle(parent, (int)(24 * s), (int)(74 * s), (int)(8 * s), C_TEXT);
      addCircle(parent, (int)(44 * s), (int)(78 * s), (int)(8 * s), C_TEXT);
      addCircle(parent, (int)(64 * s), (int)(74 * s), (int)(8 * s), C_TEXT);
      break;
    case WI_THUNDER:
      cloud(parent, 0, (int)(2 * s), s * 0.9f, C_TEXT);
      addRect(parent, (int)(50 * s), (int)(64 * s), (int)(11 * s), (int)(20 * s), C_YELLOW, 2);
      addRect(parent, (int)(42 * s), (int)(78 * s), (int)(12 * s), (int)(8 * s), C_YELLOW, 2);
      break;
  }
}

static void styleTab(lv_obj_t* tab) {
  lv_obj_set_style_bg_opa(tab, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(tab, 0, 0);
  lv_obj_set_style_pad_all(tab, 0, 0);
}

/* ---------------- viewer callbacks ---------------- */
static void cbBackViewer(lv_event_t*) { uiCloseViewer(); }
static void cbViewerTap(lv_event_t*);
static void showViewerControls();
static void cbPrev(lv_event_t*) { imagesPrev(); showViewerControls(); }
static void cbNext(lv_event_t*) { imagesNext(); showViewerControls(); }
static void cbPlay(lv_event_t*) {
  imagesTogglePlay();
  showViewerControls();
  if (viewerPlay) {
    lv_obj_t* l = lv_obj_get_child(viewerPlay, 0);
    if (l) lv_label_set_text(l, imagesIsPlaying() ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
  }
}

/* ---------------- images callbacks ---------------- */
static void cbImageOpen(lv_event_t* e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  uiOpenViewer(idx);
}

static void cbImagesRefresh(lv_event_t*) {
  imagesRescan();
  uiImagesChanged();
}

static void cbOpenFirst(lv_event_t*) {
  if (imagesCount() == 0) { uiToast("No hay imagenes"); return; }
  uiOpenViewer(imagesCurrent() >= 0 ? imagesCurrent() : 0);
}

static void wifiSetStatus(const char* text, uint32_t color) {
  if (!wifiStatus) return;
  lv_label_set_text(wifiStatus, text);
  lv_obj_set_style_text_color(wifiStatus, lv_color_hex(color), 0);
}

static void wifiSetConnectBtn(const char* text, bool disabled) {
  if (!wifiConnectBtn) return;
  lv_obj_t* l = lv_obj_get_child(wifiConnectBtn, 0);
  if (l) lv_label_set_text(l, text);
  if (disabled) lv_obj_add_state(wifiConnectBtn, LV_STATE_DISABLED);
  else lv_obj_clear_state(wifiConnectBtn, LV_STATE_DISABLED);
}

static void wifiShowSuccess() {
  if (wifiKb) lv_obj_add_flag(wifiKb, LV_OBJ_FLAG_HIDDEN);
  if (wifiSuccess) {
    lv_obj_clear_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wifiSuccess);
  }
  if (wifiPass) lv_textarea_set_text(wifiPass, "");
  if (wifiSuccessDetail) {
    String ssid = s_wifiPendingSsid.length() ? s_wifiPendingSsid : wifiSavedSsid();
    lv_label_set_text_fmt(wifiSuccessDetail, "%s\nIP %s  -  %d dBm",
                          ssid.c_str(), g_wifi.ip.c_str(), (int)g_wifi.rssi);
  }
}

static void wifiShowKeyboard() {
  if (!wifiKb || !wifiPass) return;
  if (wifiSuccess) lv_obj_add_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(wifiKb, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(wifiKb);
  lv_keyboard_set_textarea(wifiKb, wifiPass);
  lv_obj_add_state(wifiPass, LV_STATE_FOCUSED);
  lv_obj_add_state(wifiKb, LV_STATE_FOCUSED);
  lv_obj_invalidate(wifiKb);
}

static void cbWifiPass(lv_event_t*) {
  if (s_wifiUiState == WIFI_UI_SUCCESS) {
    s_wifiUiState = WIFI_UI_IDLE;
    wifiSetConnectBtn("Conectar", false);
    wifiSetStatus("Escribe la contrasena de la nueva red.", C_MUTED);
    s_statusHoldUntil = millis() + 3000;
  }
  wifiShowKeyboard();
}

static void cbWifiNet(lv_event_t* e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  if (idx < 0 || idx >= s_scanCount) return;
  s_selSsid = s_scanSsid[idx];
  s_wifiUiState = WIFI_UI_IDLE;
  s_wifiPendingSsid = s_selSsid;
  if (wifiSelected) lv_label_set_text_fmt(wifiSelected, "Red: %s", s_selSsid.c_str());
  if (wifiPass) lv_textarea_set_text(wifiPass, "");
  wifiSetConnectBtn("Conectar", false);
  wifiSetStatus((String("Red: ") + s_selSsid + "\nEscribe la contrasena.").c_str(), C_MUTED);
  s_statusHoldUntil = millis() + 4000;
  wifiShowKeyboard();
}

static void cbWifiScan(lv_event_t*);

static void cbWifiConnect(lv_event_t*) {
  if (s_wifiUiState == WIFI_UI_CONNECTING) return;
  if (s_selSsid.length() == 0) { uiToast("Elige una red"); return; }
  String pass = wifiPass ? String(lv_textarea_get_text(wifiPass)) : String();
  s_wifiPendingSsid = s_selSsid;
  s_wifiUiState = WIFI_UI_CONNECTING;
  s_wifiConnectAt = millis();
  if (wifiSuccess) lv_obj_add_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
  wifiSetConnectBtn("Conectando...", true);
  wifiSetStatus((String("Conectando a ") + s_selSsid + "...").c_str(), C_YELLOW);
  uiToast("Conectando WiFi...");
  if (!wifiConnect(s_selSsid, pass, true)) {
    s_wifiUiState = WIFI_UI_ERROR;
    wifiSetConnectBtn("Conectar", false);
    wifiSetStatus("No se pudo iniciar la conexion.", C_RED);
  }
}

static void cbWifiKbCancel(lv_event_t*) {
  // La tecla con el icono de teclado de LVGL emite CANCEL; aqui la usamos
  // para ocultar el teclado. Se vuelve a mostrar al tocar la contrasena.
  if (wifiKb) lv_obj_add_flag(wifiKb, LV_OBJ_FLAG_HIDDEN);
}

static void cbWifiKbReady(lv_event_t*) {
  cbWifiConnect(nullptr);
}

static void cbWifiForget(lv_event_t*) {
  wifiForget();
  s_wifiUiState = WIFI_UI_IDLE;
  s_wifiPendingSsid = "";
  s_selSsid = "";
  if (wifiSelected) lv_label_set_text(wifiSelected, "Red: --");
  if (wifiPass) lv_textarea_set_text(wifiPass, "");
  if (wifiSuccess) lv_obj_add_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
  wifiSetConnectBtn("Conectar", false);
  wifiSetStatus("Red olvidada. Elige una red y escribe la contrasena.", C_MUTED);
  s_statusHoldUntil = millis() + 4000;
  wifiShowKeyboard();
}

static void cbWifiClose(lv_event_t*) {
  s_scanPolling = false;
  s_screenAt = millis();
  if (scrMain) lv_scr_load_anim(scrMain, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false);
}

/* ---------------- build weather tab ---------------- */
static void buildWeatherTab(lv_obj_t* tab) {
  styleTab(tab);
  wxCity = mkLabel(tab, "San Salvador", &lv_font_montserrat_20, C_TEXT, 0, 6, 480, 26, LV_TEXT_ALIGN_CENTER);
  wxIcon = lv_obj_create(tab);
  lv_obj_set_pos(wxIcon, 18, 40);
  lv_obj_set_size(wxIcon, 104, 104);
  lv_obj_set_style_bg_opa(wxIcon, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(wxIcon, 0, 0);
  lv_obj_set_style_pad_all(wxIcon, 0, 0);
  lv_obj_clear_flag(wxIcon, LV_OBJ_FLAG_SCROLLABLE);

  wxTemp = mkLabel(tab, "--", &lv_font_montserrat_48, C_TEXT, 132, 36, 330, 62);
  wxDesc = mkLabel(tab, "Esperando datos", &lv_font_montserrat_20, C_MUTED, 132, 96, 330, 28);
  wxFeels = mkLabel(tab, "Sensacion --", &lv_font_montserrat_16, C_MUTED, 132, 128, 330, 22);

  lv_obj_t* h = mkPanel(tab, 16, 160, 216, 56, C_PANEL, 10);
  mkLabel(h, "HUMEDAD", &lv_font_montserrat_14, C_MUTED, 10, 5, 196, 18);
  wxHum = mkLabel(h, "--", &lv_font_montserrat_18, C_TEXT, 10, 24, 196, 26);

  lv_obj_t* w = mkPanel(tab, 248, 160, 216, 56, C_PANEL, 10);
  mkLabel(w, "VIENTO", &lv_font_montserrat_14, C_MUTED, 10, 5, 196, 18);
  wxWind = mkLabel(w, "--", &lv_font_montserrat_18, C_TEXT, 10, 24, 196, 26);

  mkLabel(tab, "Proximos 3 dias", &lv_font_montserrat_16, C_MUTED, 16, 230, 448, 18);

  for (int i = 0; i < 3; i++) {
    int x = 16 + i * 156;
    lv_obj_t* card = mkPanel(tab, x, 252, 136, 104, C_PANEL, 12);
    wxDayName[i] = mkLabel(card, "--", &lv_font_montserrat_16, C_TEXT, 8, 3, 120, 20);
    wxDayIcon[i] = lv_obj_create(card);
    lv_obj_set_pos(wxDayIcon[i], 48, 18);
    lv_obj_set_size(wxDayIcon[i], 40, 40);
    lv_obj_set_style_bg_opa(wxDayIcon[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wxDayIcon[i], 0, 0);
    lv_obj_set_style_pad_all(wxDayIcon[i], 0, 0);
    lv_obj_clear_flag(wxDayIcon[i], LV_OBJ_FLAG_SCROLLABLE);
    wxDayTemp[i] = mkLabel(card, "--/--", &lv_font_montserrat_18, C_TEXT, 8, 58, 120, 24, LV_TEXT_ALIGN_CENTER);
    wxDayDesc[i] = mkLabel(card, "", &lv_font_montserrat_14, C_MUTED, 4, 82, 128, 18, LV_TEXT_ALIGN_CENTER);
  }
  wxUpdated = mkLabel(tab, "", &lv_font_montserrat_14, C_MUTED, 16, 358, 448, 18, LV_TEXT_ALIGN_RIGHT);
}

/* ---------------- build crypto tab ---------------- */
static void cbCryptoRefresh(lv_event_t*) {
  g_cryptoForce = true;
  if (coinUpdated) lv_label_set_text(coinUpdated, "Actualizando...");
}

static void updateCrypto();
static void cbRange(lv_event_t* e) {
  s_histRange = (int)(intptr_t)lv_event_get_user_data(e);
  s_histRequestAt = 0;
  updateCrypto();
}
static void cbCoinBack(lv_event_t*) {
  s_detailIndex = -1;
  s_histRange = 0;
  updateCrypto();
}
static void cbCoinDetail(lv_event_t* e) {
  s_detailIndex = (int)(intptr_t)lv_event_get_user_data(e);
  s_histRange = 0;
  s_histRequestAt = 0;
  updateCrypto();
}

static inline uint16_t chart565(uint32_t hex) {
  return lv_color_hex(hex).full;
}

static inline uint16_t chartBlend(uint16_t fg, uint16_t bg, uint8_t a) {
  uint16_t fr = (fg >> 11) & 0x1F, fgc = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  uint16_t br = (bg >> 11) & 0x1F, bgc = (bg >> 5) & 0x3F, bb = bg & 0x1F;
  uint16_t r = (fr * a + br * (255 - a)) / 255;
  uint16_t g = (fgc * a + bgc * (255 - a)) / 255;
  uint16_t b = (fb * a + bb * (255 - a)) / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static String chartAxisText(float v) {
  char b[20];
  if (v >= 1e9f) snprintf(b, sizeof(b), "%.1fB", v / 1e9f);
  else if (v >= 1e6f) snprintf(b, sizeof(b), "%.1fM", v / 1e6f);
  else if (v >= 1e3f) snprintf(b, sizeof(b), "%.2fK", v / 1e3f);
  else snprintf(b, sizeof(b), "%.0f", v);
  return String(b);
}

static void chartSetPx(int x, int y, uint16_t color) {
  if (x < 0 || x >= CHART_W || y < 0 || y >= CHART_H) return;
  s_chartBuf[y * CHART_W + x].full = color;
}

static void drawHistoryChart(const CoinHistory& h) {
  if (!coinCanvas || !s_chartBuf || h.count < 2) return;
  const uint16_t bg = chart565(C_PANEL);
  const uint16_t line = chart565(h.change >= 0 ? C_GREEN : C_RED);
  const uint16_t grid = chart565(s_lightTheme ? 0xD6E2EE : 0x334155);
  const uint16_t muted = chart565(C_MUTED);
  const uint16_t gray = chart565(s_lightTheme ? 0x64748B : 0x94A3B8);

  for (int i = 0; i < CHART_W * CHART_H; i++) s_chartBuf[i].full = bg;

  float lo = h.min, hi = h.max;
  if (hi <= lo) hi = lo + 1;
  float pad = (hi - lo) * 0.08f;
  lo -= pad;
  hi += pad;
  const int plotW = CHART_PLOT_W;

  auto px = [&](int i) { return i * (plotW - 1) / (h.count - 1); };
  auto py = [&](float v) {
    int y = CHART_PRICE_BOTTOM - (int)((v - lo) / (hi - lo) * (CHART_PRICE_BOTTOM - CHART_PRICE_TOP));
    if (y < CHART_PRICE_TOP) y = CHART_PRICE_TOP;
    if (y > CHART_PRICE_BOTTOM) y = CHART_PRICE_BOTTOM;
    return y;
  };

  /* Area gradient: a soft fill from the price line down to the baseline. */
  for (int x = 0; x < plotW; x++) {
    float t = (float)x * (h.count - 1) / (plotW - 1);
    int i = (int)t;
    if (i >= h.count - 1) i = h.count - 2;
    float f = t - i;
    float v = h.points[i] + (h.points[i + 1] - h.points[i]) * f;
    int y = py(v);
    int span = CHART_PRICE_BOTTOM - y;
    if (span < 1) span = 1;
    for (int yy = y; yy <= CHART_PRICE_BOTTOM; yy++) {
      uint8_t a = (uint8_t)((1.0f - (float)(yy - y) / span) * 58.0f);
      int idx = yy * CHART_W + 1 + x;
      s_chartBuf[idx].full = chartBlend(line, s_chartBuf[idx].full, a);
    }
  }

  /* Faint dashed grid. */
  for (int k = 0; k <= 3; k++) {
    int y = CHART_PRICE_TOP + k * (CHART_PRICE_BOTTOM - CHART_PRICE_TOP) / 3;
    for (int x = 0; x < plotW; x += 7) {
      for (int d = 0; d < 3 && x + d < plotW; d++) {
        int idx = y * CHART_W + 1 + x + d;
        s_chartBuf[idx].full = chartBlend(grid, s_chartBuf[idx].full, 70);
      }
    }
  }

  /* Volume bars in the lower band. */
  if (h.volMax > 0) {
    int bw = plotW / h.count;
    if (bw < 2) bw = 2;
    if (bw > 9) bw = 9;
    for (int i = 0; i < h.count; i++) {
      int bh = (int)(h.volumes[i] / h.volMax * (CHART_VOL_BOTTOM - CHART_VOL_TOP));
      if (bh < 1) bh = 1;
      int x0 = px(i) - bw / 2;
      for (int x = x0; x < x0 + bw; x++) {
        for (int y = CHART_VOL_BOTTOM - bh; y <= CHART_VOL_BOTTOM; y++) {
          if (x < 0 || x >= plotW) continue;
          int idx = y * CHART_W + 1 + x;
          s_chartBuf[idx].full = chartBlend(gray, s_chartBuf[idx].full, 72);
        }
      }
    }
  }

  /* Dashed reference line at the first price of the period. */
  int sy = py(h.points[0]);
  for (int x = 0; x < plotW; x += 8) {
    for (int d = 0; d < 4 && x + d < plotW; d++) {
      int idx = sy * CHART_W + 1 + x + d;
      s_chartBuf[idx].full = chartBlend(muted, s_chartBuf[idx].full, 150);
    }
  }

  /* Price line, 2 px thick. */
  for (int i = 0; i < h.count - 1; i++) {
    int x0 = px(i), x1 = px(i + 1);
    int y0 = py(h.points[i]), y1 = py(h.points[i + 1]);
    for (int x = x0; x <= x1; x++) {
      float t = (x1 == x0) ? 0.0f : (float)(x - x0) / (x1 - x0);
      int y = y0 + (int)((y1 - y0) * t);
      chartSetPx(1 + x, y, line);
      chartSetPx(1 + x, y + 1, line);
    }
  }

  /* Last point marker. */
  int lx = px(h.count - 1), ly = py(h.points[h.count - 1]);
  for (int dx = -2; dx <= 2; dx++)
    for (int dy = -2; dy <= 2; dy++)
      if (dx * dx + dy * dy <= 5) chartSetPx(1 + lx + dx, ly + dy, line);

  if (coinAxisMax) {
    lv_obj_clear_flag(coinAxisMax, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(coinAxisMax, chartAxisText(hi).c_str());
  }
  if (coinAxisMid) {
    lv_obj_clear_flag(coinAxisMid, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(coinAxisMid, chartAxisText((lo + hi) / 2).c_str());
  }
  if (coinAxisMin) {
    lv_obj_clear_flag(coinAxisMin, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(coinAxisMin, chartAxisText(lo).c_str());
  }
  lv_obj_invalidate(coinCanvas);
}

static void buildCryptoTab(lv_obj_t* tab) {
  styleTab(tab);
  mkLabel(tab, "Criptomonedas", &lv_font_montserrat_20, C_TEXT, 16, 8, 220, 26);
  coinBackBtn = mkButton(tab, "<", 244, 6, 70, 30, cbCoinBack, nullptr);
  lv_obj_add_flag(coinBackBtn, LV_OBJ_FLAG_HIDDEN);
  mkButton(tab, "Actualizar", 340, 6, 124, 30, cbCryptoRefresh, nullptr);
  coinUpdated = mkLabel(tab, "Esperando datos...", &lv_font_montserrat_14, C_MUTED, 16, 38, 448, 18);

  coinBox = lv_obj_create(tab);
  lv_obj_set_pos(coinBox, 12, 62);
  lv_obj_set_size(coinBox, 456, 308);
  lv_obj_set_style_bg_opa(coinBox, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(coinBox, 0, 0);
  lv_obj_set_style_pad_all(coinBox, 0, 0);
  lv_obj_set_style_pad_row(coinBox, 8, 0);
  lv_obj_set_flex_flow(coinBox, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(coinBox, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(coinBox, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(coinBox, LV_SCROLLBAR_MODE_AUTO);

  coinSingle = mkPanel(tab, 12, 62, 456, 300, C_PANEL, 14);
  coinSingleSym = mkLabel(coinSingle, "BTC", &lv_font_montserrat_20, C_ACCENT, 12, 8, 100, 26);
  coinSingleName = mkLabel(coinSingle, "Bitcoin", &lv_font_montserrat_14, C_MUTED, 12, 34, 220, 20);
  coinSingleChange = mkLabel(coinSingle, "", &lv_font_montserrat_16, C_GREEN, 260, 8, 184, 22, LV_TEXT_ALIGN_RIGHT);
  coinSinglePrice = mkLabel(coinSingle, "--", &lv_font_montserrat_28, C_TEXT, 12, 54, 432, 38);
  const char* rlabels[4] = {"24H", "7D", "30D", "1A"};
  for (int i = 0; i < 4; i++) {
    coinRangeBtn[i] = mkButton(coinSingle, rlabels[i], 12 + i * 108, 96, 100, 26, cbRange, (void*)(intptr_t)i);
  }
  coinCanvas = lv_canvas_create(coinSingle);
  lv_obj_set_pos(coinCanvas, 12, 126);
  lv_obj_set_size(coinCanvas, CHART_W, CHART_H);
  lv_obj_set_style_bg_opa(coinCanvas, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(coinCanvas, 0, 0);
  lv_obj_set_style_pad_all(coinCanvas, 0, 0);
  lv_obj_clear_flag(coinCanvas, LV_OBJ_FLAG_SCROLLABLE);
  s_chartBuf = (lv_color_t*)heap_caps_malloc(
      CHART_W * CHART_H * sizeof(lv_color_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (s_chartBuf) {
    for (int i = 0; i < CHART_W * CHART_H; i++) s_chartBuf[i].full = chart565(C_PANEL);
    lv_canvas_set_buffer(coinCanvas, s_chartBuf, CHART_W, CHART_H, LV_IMG_CF_TRUE_COLOR);
  }
  lv_obj_add_flag(coinCanvas, LV_OBJ_FLAG_HIDDEN);
  coinAxisMax = mkLabel(coinSingle, "--", &lv_font_montserrat_12, C_MUTED,
                        390, 128, 54, 16, LV_TEXT_ALIGN_RIGHT);
  coinAxisMid = mkLabel(coinSingle, "--", &lv_font_montserrat_12, C_MUTED,
                        390, 166, 54, 16, LV_TEXT_ALIGN_RIGHT);
  coinAxisMin = mkLabel(coinSingle, "--", &lv_font_montserrat_12, C_MUTED,
                        390, 206, 54, 16, LV_TEXT_ALIGN_RIGHT);
  lv_obj_add_flag(coinAxisMax, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(coinAxisMid, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(coinAxisMin, LV_OBJ_FLAG_HIDDEN);
  coinChartMsg = mkLabel(coinSingle, "Cargando historico...", &lv_font_montserrat_14,
                         C_MUTED, 12, 176, 432, 20, LV_TEXT_ALIGN_CENTER);
  coinStatMax = mkLabel(coinSingle, "Max --", &lv_font_montserrat_12, C_MUTED, 12, 252, 140, 18);
  coinStatMin = mkLabel(coinSingle, "Min --", &lv_font_montserrat_12, C_MUTED, 160, 252, 140, 18);
  coinStatChg = mkLabel(coinSingle, "Cambio --", &lv_font_montserrat_12, C_MUTED, 308, 252, 136, 18);
  lv_obj_add_flag(coinSingle, LV_OBJ_FLAG_HIDDEN);
}

/* ---------------- build images tab ---------------- */
static void buildImagesTab(lv_obj_t* tab) {
  styleTab(tab);
  mkLabel(tab, "Imagenes en flash", &lv_font_montserrat_20, C_TEXT, 16, 8, 300, 26);
  imgCount = mkLabel(tab, "0 imagenes", &lv_font_montserrat_14, C_MUTED, 16, 38, 448, 18);
  mkButton(tab, "Abrir visor", 16, 62, 150, 38, cbOpenFirst, nullptr, true);
  mkButton(tab, "Actualizar", 178, 62, 120, 38, cbImagesRefresh, nullptr);
  mkLabel(tab, "Sube por la web", &lv_font_montserrat_14, C_MUTED, 310, 68, 154, 26);

  imgList = lv_obj_create(tab);
  lv_obj_set_pos(imgList, 16, 108);
  lv_obj_set_size(imgList, 448, 226);
  lv_obj_set_style_bg_opa(imgList, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(imgList, 0, 0);
  lv_obj_set_style_pad_all(imgList, 0, 0);
  lv_obj_set_style_pad_row(imgList, 4, 0);
  lv_obj_set_flex_flow(imgList, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(imgList, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(imgList, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(imgList, LV_SCROLLBAR_MODE_AUTO);

  mkLabel(tab, "Formatos: JPG, JPEG, PNG y GIF. Recomendado 480x480.",
          &lv_font_montserrat_14, C_MUTED, 16, 342, 448, 32);
}

/* ---------------- settings page ---------------- */
static void cbWifiSettings(lv_event_t*) { uiShowWifi(); }
static void cbReboot(lv_event_t*) {
  uiToast("Reiniciando...");
  delay(400);
  ESP.restart();
}
static void updateSettings();

static const uint16_t kScreenOpts[] = {0, 15, 30, 60, 300};
static const uint16_t kSlideOpts[] = {0, 5, 10, 30, 60, 300};

static String fmtSec(uint16_t v) {
  if (v == 0) return "Off";
  if (v >= 60) return String(v / 60) + " min";
  return String(v) + " s";
}

static uint16_t nextSec(const uint16_t* opts, int n, uint16_t cur) {
  int idx = 0;
  for (int i = 0; i < n; i++) if (opts[i] <= cur) idx = i;
  return opts[(idx + 1) % n];
}

static void cbCycleScreen(lv_event_t*) {
  configLock();
  g_cfg.screenSec = nextSec(kScreenOpts, 5, g_cfg.screenSec);
  uint16_t v = g_cfg.screenSec;
  configUnlock();
  configSave();
  s_screenAt = millis();
  updateSettings();
  uiToast((String("Pantallas: ") + fmtSec(v)).c_str());
}

static void cbCycleSlide(lv_event_t*) {
  configLock();
  g_cfg.slideSec = nextSec(kSlideOpts, 6, g_cfg.slideSec);
  uint16_t v = g_cfg.slideSec;
  configUnlock();
  configSave();
  updateSettings();
  uiToast((String("Imagenes: ") + fmtSec(v)).c_str());
}

static void cbTheme(lv_event_t* e);
static void cbBrightness(lv_event_t* e) {
  if (!settingsBrightness) return;
  int v = lv_slider_get_value(settingsBrightness);
  displaySetBrightness((uint8_t)v);
  if (settingsBrightVal) lv_label_set_text_fmt(settingsBrightVal, "%d%%", v);
  if (lv_event_get_code(e) == LV_EVENT_RELEASED) {
    configLock();
    g_cfg.brightness = (uint8_t)v;
    configUnlock();
    configSave();
  }
}

static void buildSettingsPage(lv_obj_t* page) {
  styleTab(page);
  mkLabel(page, "Ajustes", &lv_font_montserrat_20, C_TEXT, 16, 8, 300, 26);

  lv_obj_t* wifi = mkPanel(page, 16, 42, 448, 66, C_PANEL, 14);
  mkLabel(wifi, "WiFi", &lv_font_montserrat_16, C_TEXT, 12, 6, 200, 20);
  settingsWifi = mkLabel(wifi, "--", &lv_font_montserrat_14, C_MUTED, 12, 28, 290, 20);
  mkButton(wifi, "Configurar", 320, 16, 116, 34, cbWifiSettings, nullptr);

  lv_obj_t* rot = mkPanel(page, 16, 116, 448, 82, C_PANEL, 14);
  mkLabel(rot, "Rotacion", &lv_font_montserrat_16, C_TEXT, 12, 4, 200, 20);
  mkLabel(rot, "Pantallas", &lv_font_montserrat_14, C_MUTED, 12, 28, 140, 20);
  settingsScreen = mkButton(rot, "30 s", 300, 22, 130, 30, cbCycleScreen, nullptr);
  mkLabel(rot, "Imagenes", &lv_font_montserrat_14, C_MUTED, 12, 54, 140, 20);
  settingsSlide = mkButton(rot, "10 s", 300, 48, 130, 30, cbCycleSlide, nullptr);

  lv_obj_t* sys = mkPanel(page, 16, 206, 448, 60, C_PANEL, 14);
  mkLabel(sys, "Sistema", &lv_font_montserrat_16, C_TEXT, 12, 4, 200, 20);
  settingsIp = mkLabel(sys, "IP --", &lv_font_montserrat_14, C_MUTED, 12, 24, 424, 18);
  settingsVersion = mkLabel(sys, "Firmware --", &lv_font_montserrat_12, C_MUTED, 12, 42, 424, 18);

  lv_obj_t* act = mkPanel(page, 16, 274, 448, 96, C_PANEL, 14);
  mkLabel(act, "Interfaz", &lv_font_montserrat_16, C_TEXT, 12, 4, 200, 20);
  settingsTheme = mkButton(act, "Tema: Oscuro", 12, 26, 200, 30, cbTheme, nullptr);
  mkButton(act, "Reiniciar", 236, 26, 200, 30, cbReboot, nullptr);

  mkLabel(act, "Brillo", &lv_font_montserrat_14, C_TEXT, 12, 68, 60, 20);
  settingsBrightVal = mkLabel(act, "100%", &lv_font_montserrat_12, C_MUTED, 386, 68, 50, 20, LV_TEXT_ALIGN_RIGHT);

  // Track fino decorativo; el slider va encima con el fondo transparente y
  // padding vertical para que el relleno tambien mida 6 px.
  lv_obj_t* btrack = lv_obj_create(act);
  lv_obj_set_pos(btrack, 78, 75);
  lv_obj_set_size(btrack, 300, 6);
  lv_obj_set_style_bg_color(btrack, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_bg_opa(btrack, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(btrack, 0, 0);
  lv_obj_set_style_radius(btrack, 99, 0);
  lv_obj_set_style_pad_all(btrack, 0, 0);
  lv_obj_clear_flag(btrack, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(btrack, LV_OBJ_FLAG_CLICKABLE);

  settingsBrightness = lv_slider_create(act);
  lv_obj_set_pos(settingsBrightness, 78, 72);
  lv_obj_set_size(settingsBrightness, 300, 12);
  lv_slider_set_range(settingsBrightness, 5, 100);
  lv_obj_set_style_bg_opa(settingsBrightness, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(settingsBrightness, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(settingsBrightness, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_top(settingsBrightness, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_bottom(settingsBrightness, 3, LV_PART_MAIN);
  lv_obj_set_style_bg_color(settingsBrightness, lv_color_hex(C_ACCENT), LV_PART_INDICATOR);
  lv_obj_set_style_radius(settingsBrightness, 99, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(settingsBrightness, lv_color_hex(C_ACCENT), LV_PART_KNOB);
  lv_obj_set_style_border_width(settingsBrightness, 0, LV_PART_KNOB);
  configLock();
  uint8_t initialBr = g_cfg.brightness;
  configUnlock();
  lv_slider_set_value(settingsBrightness, initialBr, LV_ANIM_OFF);
  lv_label_set_text_fmt(settingsBrightVal, "%d%%", initialBr);
  lv_obj_add_event_cb(settingsBrightness, cbBrightness, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(settingsBrightness, cbBrightness, LV_EVENT_RELEASED, nullptr);
}

/* ---------------- AI monitor page ---------------- */

static void cbAiRefresh(lv_event_t*);
static void cbAiChip(lv_event_t*);
static void cbAiListRow(lv_event_t*);
static void cbAiList(lv_event_t*);
static void cbAiSessionDetail(lv_event_t*);
static void cbAiDetailClose(lv_event_t*);
static void aiUpdateDetailModal();
static void cbAiReview(lv_event_t*);
static void cbAiReqClose(lv_event_t*);
static void cbAiPermit(lv_event_t*);
static void cbAiOption(lv_event_t*);
static void cbAiOther(lv_event_t*);
static void cbAiModalClose(lv_event_t*);
static void cbAiKbSend(lv_event_t*);
static void cbAiKbCancel(lv_event_t*);
static void updateAiPage();
static void aiShowRequestModal();

static String aiClip(const String& text, size_t limit) {
  if (text.length() <= limit) return text;
  if (limit < 3) return text.substring(0, limit);
  return text.substring(0, limit - 2) + "..";
}

static void aiSetLabel(lv_obj_t* label, const String& text, uint32_t color) {
  if (!label) return;
  lv_label_set_text(label, text.c_str());
  lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
}

static void aiPaintButton(lv_obj_t* btn, uint32_t bg, uint32_t fg) {
  if (!btn) return;
  lv_obj_set_style_bg_color(btn, lv_color_hex(bg), 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(bg), 0);
  lv_obj_t* label = lv_obj_get_child(btn, 0);
  if (label) lv_obj_set_style_text_color(label, lv_color_hex(fg), 0);
}

static void aiEnableButton(lv_obj_t* btn, bool enabled) {
  if (!btn) return;
  if (enabled) lv_obj_clear_state(btn, LV_STATE_DISABLED);
  else lv_obj_add_state(btn, LV_STATE_DISABLED);
}

static void aiSetPill(lv_obj_t* pill, lv_obj_t* label, const char* text, uint32_t color) {
  if (!pill || !label) return;
  lv_label_set_text(label, text);
  lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
  lv_obj_set_style_bg_color(pill, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(pill, LV_OPA_20, 0);
  lv_obj_set_style_border_color(pill, lv_color_hex(color), 0);
}

static lv_obj_t* aiMakeCard(lv_obj_t* parent, int h, uint32_t border) {
  lv_obj_t* card = lv_obj_create(parent);
  lv_obj_set_width(card, 456);
  lv_obj_set_height(card, h);
  lv_obj_set_style_bg_color(card, lv_color_hex(C_PANEL), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(border), 0);
  lv_obj_set_style_radius(card, 14, 0);
  lv_obj_set_style_pad_all(card, 0, 0);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  return card;
}

static lv_obj_t* aiMakeDot(lv_obj_t* parent, int x, int y, int d, uint32_t color) {
  lv_obj_t* dot = lv_obj_create(parent);
  lv_obj_set_pos(dot, x, y);
  lv_obj_set_size(dot, d, d);
  lv_obj_set_style_radius(dot, 99, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(dot, 0, 0);
  lv_obj_set_style_pad_all(dot, 0, 0);
  lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
  return dot;
}

static int aiSelectedIndex() {
  for (int i = 0; i < s_ai.sessionCount; i++) {
    if (s_ai.sessions[i].id == s_aiSelectedId) return i;
  }
  return -1;
}

static int aiPendingSessionIndex() {
  String sid;
  if (s_ai.pendingKind == 1) sid = s_ai.permission.sessionID;
  else if (s_ai.pendingKind == 2) sid = s_ai.form.sessionID;
  if (!sid.length()) return -1;
  for (int i = 0; i < s_ai.sessionCount; i++) {
    if (s_ai.sessions[i].id == sid) return i;
  }
  return -1;
}

// Pending first, then the selected session, then the most recent activity.
static int aiBuildSessionOrder(int* out) {
  int count = 0;
  int pending = aiPendingSessionIndex();
  int selected = aiSelectedIndex();
  if (pending >= 0) out[count++] = pending;
  if (selected >= 0 && selected != pending) out[count++] = selected;

  int rest[AI_MAX_SESSIONS];
  int restCount = 0;
  for (int i = 0; i < s_ai.sessionCount; i++) {
    bool used = false;
    for (int j = 0; j < count; j++) {
      if (out[j] == i) {
        used = true;
        break;
      }
    }
    if (!used) rest[restCount++] = i;
  }
  for (int i = 1; i < restCount; i++) {
    int key = rest[i];
    int j = i - 1;
    while (j >= 0 &&
           s_ai.sessions[rest[j]].lastEventAt < s_ai.sessions[key].lastEventAt) {
      rest[j + 1] = rest[j];
      j--;
    }
    rest[j + 1] = key;
  }
  for (int i = 0; i < restCount && count < AI_MAX_SESSIONS; i++) {
    out[count++] = rest[i];
  }
  return count;
}

static String aiPendingId() {
  if (s_ai.pendingKind == 1) return s_ai.permission.id;
  if (s_ai.pendingKind == 2) return s_ai.form.id;
  return String();
}

static String aiAgeText(uint32_t age) {
  if (age < 5) return String("ahora");
  if (age < 60) return String((unsigned long)age) + " s";
  if (age < 3600) return String((unsigned long)(age / 60)) + " min";
  return String((unsigned long)(age / 3600)) + " h";
}

static String aiDurationText(uint32_t seconds) {
  if (seconds < 60) return String((unsigned long)seconds) + " s";
  uint32_t minutes = seconds / 60;
  uint32_t rest = seconds % 60;
  if (minutes < 60) {
    return rest ? String((unsigned long)minutes) + " min " + String((unsigned long)rest) + " s"
                : String((unsigned long)minutes) + " min";
  }
  uint32_t hours = minutes / 60;
  uint32_t mins = minutes % 60;
  return mins ? String((unsigned long)hours) + " h " + String((unsigned long)mins) + " min"
              : String((unsigned long)hours) + " h";
}

static String aiTokensText(uint32_t tokens) {
  char buf[20];
  if (tokens >= 1000000UL) {
    snprintf(buf, sizeof(buf), "%.1fM", tokens / 1000000.0);
  } else if (tokens >= 1000UL) {
    snprintf(buf, sizeof(buf), "%.1fk", tokens / 1000.0);
  } else {
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)tokens);
  }
  return String(buf);
}

static String aiRateText(float rate) {
  char buf[24];
  snprintf(buf, sizeof(buf), "%.1f tok/s", (double)rate);
  return String(buf);
}

static const char* aiPhaseName(const String& phase, const String& status, const String& outcome) {
  if (phase == "thinking") return "Pensando";
  if (phase == "responding") return "Respondiendo";
  if (phase == "executing") return "Ejecutando";
  if (phase == "tool") return "Herramienta";
  if (phase == "decision") return "Decidido";
  if (phase == "done") return outcome == "failed" ? "Fallida" : "Completada";
  if (phase == "waiting") return "Esperando";
  if (status == "running") return "En curso";
  return "En reposo";
}

static uint32_t aiPhaseColor(const String& phase, const String& outcome) {
  if (phase == "done") return outcome == "failed" ? C_RED : C_GREEN;
  if (phase == "decision") return C_GREEN;
  if (phase == "executing" || phase == "tool" || phase == "responding") return C_BLUE;
  if (phase == "waiting") return C_YELLOW;
  return C_ACCENT;
}

static const char* aiPreviewName(const String& kind, bool done) {
  if (kind == "think") return "PENSAMIENTO";
  if (kind == "tool") return "COMANDO";
  if (done) return "RESPUESTA FINAL";
  return "RESPUESTA";
}

static uint32_t aiPreviewColor(const String& kind) {
  if (kind == "think") return C_ACCENT;
  if (kind == "tool") return C_BLUE;
  return C_GREEN;
}

static int aiRiskLevelFromName(const String& name) {
  if (name == "high") return 2;
  if (name == "medium") return 1;
  if (name == "low") return 0;
  return -1;
}

static uint32_t aiEventColor(const String& text) {
  String s = text;
  s.toLowerCase();
  if (s.indexOf("permiso") >= 0) return C_YELLOW;
  if (s.indexOf("pregunta") >= 0) return C_ACCENT;
  if (s.indexOf("error") >= 0 || s.indexOf("failed") >= 0) return C_RED;
  if (s.indexOf("tool") >= 0 || s.indexOf("job") >= 0 || s.indexOf("herramienta") >= 0) return C_BLUE;
  if (s.indexOf("reposo") >= 0 || s.indexOf("idle") >= 0) return C_MUTED;
  return C_GREEN;
}

static int aiRiskLevel(const String& action, const String& detail) {
  String s = action;
  s += " ";
  s += detail;
  s.toLowerCase();
  if (s.indexOf("rm -rf") >= 0 || s.indexOf("sudo ") >= 0 || s.indexOf("mkfs") >= 0 ||
      s.indexOf("format ") >= 0 || s.indexOf("shutdown") >= 0 || s.indexOf("reboot") >= 0 ||
      s.indexOf("dd if=") >= 0 || s.indexOf("chmod 777") >= 0 || s.indexOf("diskutil") >= 0) {
    return 2;
  }
  if (s.indexOf("bash") >= 0 || s.indexOf("shell") >= 0 || s.indexOf("write") >= 0 ||
      s.indexOf("edit") >= 0 || s.indexOf("delete") >= 0 || s.indexOf("patch") >= 0 ||
      s.indexOf("install") >= 0) {
    return 1;
  }
  return 0;
}

static void aiRiskStyle(int level, const char** text, uint32_t* color) {
  if (level >= 2) {
    *text = "RIESGO ALTO";
    *color = C_RED;
  } else if (level == 1) {
    *text = "RIESGO MEDIO";
    *color = C_YELLOW;
  } else {
    *text = "RIESGO BAJO";
    *color = C_GREEN;
  }
}

static void aiShowRequestModal() {
  if (!aiReqModal) return;
  lv_obj_clear_flag(aiReqModal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(aiReqModal);
}

static void aiHideRequestModal() {
  if (aiReqModal) lv_obj_add_flag(aiReqModal, LV_OBJ_FLAG_HIDDEN);
  s_aiAlwaysArmed = false;
}

static void aiShowSessionList(bool scrollToSelected = true) {
  if (!aiModal || !aiModalList) return;
  int order[AI_MAX_SESSIONS];
  int orderCount = aiBuildSessionOrder(order);
  int pendingIdx = aiPendingSessionIndex();
  int selected = aiSelectedIndex();
  int selectedSlot = -1;

  for (int slot = 0; slot < AI_MAX_SESSIONS; slot++) {
    if (!aiModalBtn[slot]) continue;
    if (slot < orderCount) {
      int idx = order[slot];
      s_aiListMap[slot] = idx;
      AiSessionInfo& info = s_ai.sessions[idx];
      lv_label_set_text(aiModalLabel[slot], aiClip(info.title, 40).c_str());
      String sub = info.agent.length() ? info.agent : "OpenCode";
      if (aiModalSub[slot]) lv_label_set_text(aiModalSub[slot], sub.c_str());

      bool pending = (idx == pendingIdx);
      const char* stateText = pending ? "PENDIENTE"
                                      : (info.status == "running" ? "EN CURSO" : "EN REPOSO");
      uint32_t stateColor = pending ? C_YELLOW
                                    : (info.status == "running" ? C_GREEN : C_MUTED);
      if (aiModalState[slot]) {
        lv_label_set_text(aiModalState[slot], stateText);
        lv_obj_set_style_text_color(aiModalState[slot], lv_color_hex(stateColor), 0);
      }
      if (aiModalAge[slot]) {
        lv_label_set_text(aiModalAge[slot], info.lastEventAt ? aiAgeText(info.lastEventAge).c_str() : "sin act.");
      }
      lv_obj_set_style_bg_color(aiModalDot[slot], lv_color_hex(stateColor), 0);

      bool on = (idx == selected);
      lv_obj_set_style_border_color(aiModalBtn[slot], lv_color_hex(on ? C_ACCENT : C_LINE), 0);
      lv_obj_set_style_bg_color(aiModalBtn[slot], lv_color_hex(on ? C_PANEL : C_PANEL2), 0);
      lv_obj_clear_flag(aiModalBtn[slot], LV_OBJ_FLAG_HIDDEN);
      if (on) selectedSlot = slot;
    } else {
      s_aiListMap[slot] = -1;
      lv_obj_add_flag(aiModalBtn[slot], LV_OBJ_FLAG_HIDDEN);
    }
  }
  lv_obj_clear_flag(aiModal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(aiModal);
  if (scrollToSelected && selectedSlot >= 0) {
    lv_obj_scroll_to_view(aiModalBtn[selectedSlot], LV_ANIM_OFF);
  }
}

static void aiEnsureKeyboard() {
  if (aiKb || !aiKbModal) return;
  aiKb = lv_keyboard_create(aiKbModal);
  lv_obj_set_size(aiKb, 480, 180);
  // lv_keyboard nace alineado abajo; set_pos suma el offset y lo saca del modal.
  lv_obj_align(aiKb, LV_ALIGN_TOP_LEFT, 0, 190);
  lv_keyboard_set_textarea(aiKb, aiKbText);
  lv_obj_set_style_bg_color(aiKb, lv_color_hex(C_PANEL), 0);
  lv_obj_set_style_bg_opa(aiKb, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(aiKb, 0, 0);
  lv_obj_set_style_pad_all(aiKb, 4, 0);
  lv_obj_set_style_bg_color(aiKb, lv_color_hex(C_PANEL2), LV_PART_ITEMS);
  lv_obj_set_style_text_color(aiKb, lv_color_hex(C_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_border_color(aiKb, lv_color_hex(C_LINE), LV_PART_ITEMS);
  lv_obj_set_style_border_width(aiKb, 1, LV_PART_ITEMS);
  lv_obj_set_style_radius(aiKb, 6, LV_PART_ITEMS);
  lv_obj_add_event_cb(aiKb, cbAiKbSend, LV_EVENT_READY, nullptr);
  lv_obj_add_event_cb(aiKb, cbAiKbCancel, LV_EVENT_CANCEL, nullptr);
}

static void aiShowKeyboard(const AiFormField& field) {
  if (!aiKbModal || !aiKbText) return;
  aiEnsureKeyboard();
  s_aiAnswerKey = field.key;
  String title = field.title;
  if (field.description.length()) title += String("\n") + field.description;
  aiSetLabel(aiKbTitle, title, C_TEXT);
  lv_textarea_set_text(aiKbText, "");
  lv_obj_clear_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(aiKbModal);
  lv_keyboard_set_textarea(aiKb, aiKbText);
  lv_obj_add_state(aiKbText, LV_STATE_FOCUSED);
  lv_obj_add_state(aiKb, LV_STATE_FOCUSED);
  lv_obj_move_foreground(aiKb);
  lv_obj_invalidate(aiKb);
  s_aiKbRemove = false;
}

static void cbAiRefresh(lv_event_t*) {
  aiMonitorForceRefresh();
  uiToast("Actualizando IA...");
}

static void aiSelectSessionIndex(int idx) {
  if (idx < 0 || idx >= s_ai.sessionCount) return;
  s_aiSelectedId = s_ai.sessions[idx].id;
  updateAiPage();
  if (aiModal) lv_obj_add_flag(aiModal, LV_OBJ_FLAG_HIDDEN);
}

static void cbAiChip(lv_event_t* e) {
  int slot = (int)(intptr_t)lv_event_get_user_data(e);
  if (slot < 0 || slot >= AI_MAX_CHIPS) return;
  aiSelectSessionIndex(s_aiChipMap[slot]);
}

static void cbAiListRow(lv_event_t* e) {
  int slot = (int)(intptr_t)lv_event_get_user_data(e);
  if (slot < 0 || slot >= AI_MAX_SESSIONS) return;
  aiSelectSessionIndex(s_aiListMap[slot]);
}

static void cbAiList(lv_event_t*) {
  aiShowSessionList();
}

static void cbAiDetailClose(lv_event_t*) {
  s_aiDetailAt = 0;
  if (aiDetailModal) lv_obj_add_flag(aiDetailModal, LV_OBJ_FLAG_HIDDEN);
  aiMonitorClearDetail();
}

static bool aiHex6(const String& text, uint32_t& value) {
  if (text.length() != 6) return false;
  value = 0;
  for (size_t i = 0; i < 6; i++) {
    char c = text[i];
    int digit;
    if (c >= '0' && c <= '9') digit = c - '0';
    else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
    else return false;
    value = (value << 4) | (uint32_t)digit;
  }
  return true;
}

static void aiAddDetailSpan(const String& text, uint32_t color) {
  if (!aiDetailText || !text.length()) return;
  if (lv_spangroup_get_child_cnt(aiDetailText) >= 64) {
    lv_span_t* last = lv_spangroup_get_child(aiDetailText, -1);
    if (last) {
      String merged = String(last->txt ? last->txt : "") + text;
      lv_span_set_text(last, merged.c_str());
    }
    return;
  }
  lv_span_t* span = lv_spangroup_new_span(aiDetailText);
  if (!span) return;
  lv_span_set_text(span, text.c_str());
  lv_style_set_text_font(&span->style, &lv_font_montserrat_12);
  lv_style_set_text_color(&span->style, lv_color_hex(color));
}

static void aiSetDetailRich(const String& text) {
  if (!aiDetailText) return;
  if (s_aiDetailShown == text) return;
  s_aiDetailShown = text;

  while (lv_spangroup_get_child_cnt(aiDetailText) > 0) {
    lv_spangroup_del_span(aiDetailText, lv_spangroup_get_child(aiDetailText, 0));
  }

  uint32_t color = C_TEXT;
  bool inColor = false;
  String part;
  String carry;
  part.reserve(text.length());
  auto flushPart = [&](uint32_t col, bool keepTrailing) {
    String merged = carry + part;
    carry = "";
    part = "";
    if (!merged.length()) return;
    int cut = (int)merged.length();
    if (keepTrailing) {
      while (cut > 0 && merged[cut - 1] == '\n') cut--;
      if (cut < (int)merged.length()) carry = merged.substring(cut);
    }
    if (cut > 0) aiAddDetailSpan(merged.substring(0, cut), col);
  };
  for (size_t i = 0; i < text.length(); i++) {
    char c = text[i];
    if (c == '#') {
      if (i + 1 < text.length() && text[i + 1] == '#') {
        part += '#';
        i++;
        continue;
      }
      if (!inColor && i + 7 < text.length() && text[i + 7] == ' ') {
        String hex = text.substring(i + 1, i + 7);
        uint32_t value = 0;
        if (aiHex6(hex, value)) {
          flushPart(color, true);
          color = value;
          inColor = true;
          i += 7;
          continue;
        }
      }
      if (inColor) {
        flushPart(color, true);
        color = C_TEXT;
        inColor = false;
        continue;
      }
      part += '#';
    } else {
      part += c;
    }
  }
  flushPart(color, false);
  if (lv_spangroup_get_child_cnt(aiDetailText) == 0) {
    aiAddDetailSpan("Sin detalle reciente.", C_MUTED);
  }
  int lineBreaks = 0;
  for (size_t i = 0; i < text.length(); i++) {
    if (text[i] == '\n') lineBreaks++;
  }
  int approxLines = 1 + lineBreaks + (int)(text.length() / 42);
  int height = 20 + approxLines * 18;
  if (height < 40) height = 40;
  if (height > 2000) height = 2000;
  lv_obj_t* box = lv_obj_get_parent(aiDetailText);
  int scrollY = box ? lv_obj_get_scroll_y(box) : 0;
  lv_obj_set_height(aiDetailText, height);
  if (box && scrollY <= 4) lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
}

static void aiUpdateDetailModal() {
  if (!aiDetailModal || lv_obj_has_flag(aiDetailModal, LV_OBJ_FLAG_HIDDEN)) return;
  int selected = aiSelectedIndex();
  if (selected < 0) {
    lv_obj_add_flag(aiDetailModal, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  AiSessionInfo& info = s_ai.sessions[selected];
  bool done = (info.phase == "done");
  if (!done && millis() - s_aiDetailAt >= 4000) {
    s_aiDetailAt = millis();
    aiMonitorRequestDetail(info.id, true);
  }
  aiSetLabel(aiDetailKind, done ? "RESUMEN" : "SESION", done ? C_ACCENT : C_MUTED);

  const char* stateText = "EN REPOSO";
  uint32_t stateColor = C_MUTED;
  if (done) {
    stateText = (info.outcome == "failed") ? "FALLIDA" : "COMPLETADA";
    stateColor = (info.outcome == "failed") ? C_RED : C_GREEN;
  } else if (info.phase == "waiting") {
    stateText = "EN ESPERA";
    stateColor = C_YELLOW;
  } else if (info.status == "running") {
    stateText = "EN CURSO";
    stateColor = C_GREEN;
  }
  aiSetLabel(aiDetailState, stateText, stateColor);
  aiSetLabel(aiDetailTitle, info.title, C_TEXT);

  String meta = info.project.length() ? info.project : "OpenCode";
  String agents = info.agents.length() ? info.agents : info.agent;
  if (agents.length()) {
    meta += "  ";
    meta += agents;
  }
  if (info.model.length()) {
    meta += "  ";
    meta += info.model;
  }
  aiSetLabel(aiDetailMeta, meta, C_MUTED);

  String stats;
  if (info.elapsed) stats += aiDurationText(info.elapsed);
  if (info.tokens) {
    if (stats.length()) stats += "  ";
    stats += aiTokensText(info.tokens);
    stats += " tok";
  }
  if (info.tokPerSec > 0.0f) {
    if (stats.length()) stats += "  ";
    stats += aiRateText(info.tokPerSec);
  }
  aiSetLabel(aiDetailStats, stats.length() ? stats : "Sin datos de la tarea", C_MUTED);

  bool ready = aiMonitorDetailReady(info.id);
  String kind = ready ? aiMonitorDetailKind() : info.previewKind;
  String text = ready ? aiMonitorDetailText() : info.preview;
  if (!ready) text.replace("#", "##");
  if (!text.length()) text = "Sin detalle reciente.";
  aiSetLabel(aiDetailTag, aiPreviewName(kind, done), aiPreviewColor(kind));
  aiSetDetailRich(text);
}

static void cbAiSessionDetail(lv_event_t*) {
  int selected = aiSelectedIndex();
  if (selected < 0) return;
  s_aiDetailId = s_ai.sessions[selected].id;
  s_aiDetailAt = millis();
  aiMonitorRequestDetail(s_aiDetailId, true);
  aiUpdateDetailModal();
  if (aiDetailModal) {
    lv_obj_clear_flag(aiDetailModal, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(aiDetailModal);
  }
  if (aiDetailText) {
    lv_obj_t* box = lv_obj_get_parent(aiDetailText);
    if (box) lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
  }
}

static void cbAiReview(lv_event_t*) {
  s_aiDismissedId = "";
  aiShowRequestModal();
  updateAiPage();
}

static void cbAiReqClose(lv_event_t*) {
  s_aiDismissedId = aiPendingId();
  aiHideRequestModal();
  if (aiKbModal) {
    lv_obj_add_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
    s_aiKbRemove = true;
  }
  updateAiPage();
}

static void cbAiPermit(lv_event_t* e) {
  const char* raw = (const char*)lv_event_get_user_data(e);
  if (s_ai.pendingKind != 1 || !raw || s_ai.permission.id.length() == 0) return;
  String decision(raw);
  if (decision == "always") {
    if (!s_aiAlwaysArmed) {
      s_aiAlwaysArmed = true;
      s_aiAlwaysAt = millis();
      updateAiPage();
      return;
    }
    if (millis() - s_aiAlwaysAt > 3000) {
      s_aiAlwaysArmed = false;
      updateAiPage();
      return;
    }
  }
  if (aiMonitorReplyPermission(s_ai.permission.id, decision.c_str())) {
    s_aiBusy = true;
    s_aiActionAt = millis();
    s_aiActionId = s_ai.permission.id;
    s_aiAlwaysArmed = false;
    updateAiPage();
  } else {
    uiToast("No se pudo enviar la respuesta");
  }
}

static void cbAiOption(lv_event_t* e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  if (s_ai.pendingKind != 2 || s_ai.form.fieldCount != 1) return;
  AiFormField& field = s_ai.form.fields[0];
  DynamicJsonDocument doc(256);
  if (field.type == "boolean") {
    doc[field.key] = (idx == 0);
  } else if (field.type == "multiselect") {
    if (idx < 0 || idx >= field.optionCount) return;
    JsonArray arr = doc.createNestedArray(field.key);
    arr.add(field.options[idx].value);
  } else {
    if (idx < 0 || idx >= field.optionCount) return;
    doc[field.key] = field.options[idx].value;
  }
  String answer;
  serializeJson(doc, answer);
  if (aiMonitorReplyForm(s_ai.form.id, answer)) {
    s_aiBusy = true;
    s_aiActionAt = millis();
    s_aiActionId = s_ai.form.id;
    updateAiPage();
  } else {
    uiToast("No se pudo enviar la respuesta");
  }
}

static void cbAiOther(lv_event_t*) {
  if (s_ai.pendingKind != 2 || s_ai.form.fieldCount != 1) return;
  aiShowKeyboard(s_ai.form.fields[0]);
}

static void cbAiModalClose(lv_event_t*) {
  if (aiModal) lv_obj_add_flag(aiModal, LV_OBJ_FLAG_HIDDEN);
}

static void cbAiKbSend(lv_event_t*) {
  if (s_ai.pendingKind != 2 || s_ai.form.fieldCount != 1) {
    if (aiKbModal) lv_obj_add_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
    s_aiKbRemove = true;
    return;
  }
  AiFormField& field = s_ai.form.fields[0];
  String text = aiKbText ? String(lv_textarea_get_text(aiKbText)) : String();
  DynamicJsonDocument doc(256);
  if (field.type == "number") doc[field.key] = text.toFloat();
  else if (field.type == "integer") doc[field.key] = text.toInt();
  else if (field.type == "boolean") doc[field.key] = (text == "true" || text == "1" || text == "si");
  else if (field.type == "multiselect") {
    JsonArray arr = doc.createNestedArray(field.key);
    arr.add(text);
  } else doc[field.key] = text;
  String answer;
  serializeJson(doc, answer);
  if (aiMonitorReplyForm(s_ai.form.id, answer)) {
    s_aiBusy = true;
    s_aiActionAt = millis();
    s_aiActionId = s_ai.form.id;
  } else {
    uiToast("No se pudo enviar la respuesta");
  }
  if (aiKbModal) lv_obj_add_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
  s_aiKbRemove = true;
  updateAiPage();
}

static void cbAiKbCancel(lv_event_t*) {
  if (aiKbModal) lv_obj_add_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
  s_aiKbRemove = true;
}

static void aiPinUpdate() {
  if (!aiPinDots) return;
  String dots;
  for (size_t i = 0; i < s_aiPinBuf.length(); i++) dots += "*";
  if (!dots.length()) dots = "----";
  lv_label_set_text(aiPinDots, dots.c_str());
  if (aiPinMsg) lv_label_set_text(aiPinMsg, "");
}

static void cbAiPinKey(lv_event_t*) {
  if (!aiPinMatrix) return;
  uint16_t id = lv_btnmatrix_get_selected_btn(aiPinMatrix);
  const char* text = lv_btnmatrix_get_btn_text(aiPinMatrix, id);
  if (!text) return;
  if (strcmp(text, "Borrar") == 0) {
    if (s_aiPinBuf.length()) s_aiPinBuf.remove(s_aiPinBuf.length() - 1);
    aiPinUpdate();
    return;
  }
  if (strcmp(text, "OK") == 0) {
    if (s_aiPinBuf.length() < 4) {
      if (aiPinMsg) lv_label_set_text(aiPinMsg, "Minimo 4 digitos");
      return;
    }
    if (aiPinVerify(s_aiPinBuf)) {
      s_aiUnlocked = true;
      s_aiPinBuf = "";
      if (aiPinModal) lv_obj_add_flag(aiPinModal, LV_OBJ_FLAG_HIDDEN);
      aiMonitorForceRefresh();
      updateAiPage();
    } else {
      s_aiPinBuf = "";
      aiPinUpdate();
      if (aiPinMsg) lv_label_set_text(aiPinMsg, "PIN incorrecto");
    }
    return;
  }
  if (text[0] >= '0' && text[0] <= '9' && s_aiPinBuf.length() < 8) {
    s_aiPinBuf += text[0];
    aiPinUpdate();
  }
}

static void aiPinRefresh() {
  if (!aiPinModal) return;
  s_aiPinEnabled = aiPinConfigured();
  bool locked = s_aiPinEnabled && !s_aiUnlocked;
  if (locked) {
    s_aiPinBuf = "";
    if (aiPinMsg) lv_label_set_text(aiPinMsg, "");
    aiPinUpdate();
    lv_obj_clear_flag(aiPinModal, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(aiPinModal);
  } else {
    lv_obj_add_flag(aiPinModal, LV_OBJ_FLAG_HIDDEN);
  }
}

static void buildAiTab(lv_obj_t* page) {
  mkLabel(page, "Monitor IA", &lv_font_montserrat_20, C_TEXT, 16, 4, 180, 28);
  aiStatusPill = mkPanel(page, 196, 6, 110, 24, C_PANEL2, 12);
  lv_obj_set_style_border_width(aiStatusPill, 1, 0);
  aiStatus = mkLabel(aiStatusPill, "Sin configurar", &lv_font_montserrat_12, C_RED, 6, 3, 98, 18, LV_TEXT_ALIGN_CENTER);
  aiListBtn = mkButton(page, "Lista", 312, 4, 72, 28, cbAiList, nullptr);
  aiRefreshBtn = mkButton(page, "Act.", 392, 4, 72, 28, cbAiRefresh, nullptr);

  aiSessions = lv_obj_create(page);
  lv_obj_set_pos(aiSessions, 16, 40);
  lv_obj_set_size(aiSessions, 448, 32);
  lv_obj_set_style_bg_opa(aiSessions, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(aiSessions, 0, 0);
  lv_obj_set_style_pad_all(aiSessions, 0, 0);
  lv_obj_set_style_pad_column(aiSessions, 6, 0);
  lv_obj_set_flex_flow(aiSessions, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(aiSessions, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(aiSessions, LV_DIR_NONE);
  lv_obj_clear_flag(aiSessions, LV_OBJ_FLAG_SCROLLABLE);

  for (int i = 0; i < AI_MAX_CHIPS; i++) {
    lv_obj_t* chip = lv_btn_create(aiSessions);
    aiChip[i] = chip;
    lv_obj_set_size(chip, 144, 28);
    lv_obj_set_style_radius(chip, 9, 0);
    lv_obj_set_style_bg_color(chip, lv_color_hex(C_PANEL2), 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(chip, 1, 0);
    lv_obj_set_style_border_color(chip, lv_color_hex(C_LINE), 0);
    lv_obj_set_style_shadow_width(chip, 0, 0);
    lv_obj_set_style_pad_all(chip, 0, 0);
    aiChipDot[i] = aiMakeDot(chip, 8, 10, 8, C_MUTED);
    lv_obj_t* label = lv_label_create(chip);
    aiChipLabel[i] = label;
    lv_obj_set_pos(label, 22, 4);
    lv_obj_set_size(label, 116, 20);
    lv_label_set_text(label, "");
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(C_TEXT), 0);
    lv_obj_add_event_cb(chip, cbAiChip, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    lv_obj_add_flag(chip, LV_OBJ_FLAG_HIDDEN);
  }

  aiScroll = lv_obj_create(page);
  lv_obj_set_pos(aiScroll, 0, 76);
  lv_obj_set_size(aiScroll, 480, 304);
  lv_obj_set_style_bg_opa(aiScroll, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(aiScroll, 0, 0);
  lv_obj_set_style_pad_all(aiScroll, 12, 0);
  lv_obj_set_style_pad_row(aiScroll, 10, 0);
  lv_obj_set_flex_flow(aiScroll, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(aiScroll, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(aiScroll, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(aiScroll, LV_SCROLLBAR_MODE_OFF);

  aiPendingBanner = aiMakeCard(aiScroll, 54, C_YELLOW);
  lv_obj_add_flag(aiPendingBanner, LV_OBJ_FLAG_HIDDEN);
  aiPendingBannerIcon = mkLabel(aiPendingBanner, LV_SYMBOL_BELL, &lv_font_montserrat_16, C_YELLOW, 12, 14, 24, 24);
  aiPendingBannerTitle = mkLabel(aiPendingBanner, "Permiso pendiente", &lv_font_montserrat_14, C_TEXT, 40, 8, 290, 20);
  aiPendingBannerText = mkLabel(aiPendingBanner, "", &lv_font_montserrat_12, C_MUTED, 40, 28, 290, 18);
  lv_label_set_long_mode(aiPendingBannerText, LV_LABEL_LONG_DOT);
  aiReviewBtn = mkButton(aiPendingBanner, "Revisar", 344, 10, 100, 34, cbAiReview, nullptr);
  aiPaintButton(aiReviewBtn, C_ACCENT, 0x06222A);

  aiSessionCard = aiMakeCard(aiScroll, 156, C_LINE);
  aiSessionTitle = mkLabel(aiSessionCard, "Sin sesiones activas", &lv_font_montserrat_18, C_TEXT, 12, 6, 300, 26);
  lv_label_set_long_mode(aiSessionTitle, LV_LABEL_LONG_DOT);
  aiSessionStatus = mkLabel(aiSessionCard, "", &lv_font_montserrat_12, C_GREEN, 320, 8, 124, 20, LV_TEXT_ALIGN_RIGHT);
  aiSessionMeta = mkLabel(aiSessionCard, "", &lv_font_montserrat_12, C_MUTED, 12, 34, 432, 18);
  lv_label_set_long_mode(aiSessionMeta, LV_LABEL_LONG_DOT);
  aiPhaseDot = aiMakeDot(aiSessionCard, 14, 58, 8, C_ACCENT);
  aiPhase = mkLabel(aiSessionCard, "En reposo", &lv_font_montserrat_14, C_TEXT, 30, 52, 410, 20);
  lv_label_set_long_mode(aiPhase, LV_LABEL_LONG_DOT);

  aiPreviewBox = lv_obj_create(aiSessionCard);
  lv_obj_set_pos(aiPreviewBox, 12, 76);
  lv_obj_set_size(aiPreviewBox, 432, 46);
  lv_obj_set_style_bg_color(aiPreviewBox, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_bg_opa(aiPreviewBox, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(aiPreviewBox, 0, 0);
  lv_obj_set_style_radius(aiPreviewBox, 8, 0);
  lv_obj_set_style_pad_all(aiPreviewBox, 0, 0);
  lv_obj_clear_flag(aiPreviewBox, LV_OBJ_FLAG_SCROLLABLE);
  aiPreviewTag = mkLabel(aiPreviewBox, "RESPUESTA", &lv_font_montserrat_12, C_GREEN, 8, 3, 300, 14);
  aiPreview = mkLabel(aiPreviewBox, "Sin detalle reciente", &lv_font_montserrat_12, C_TEXT, 8, 17, 416, 26);
  lv_label_set_long_mode(aiPreview, LV_LABEL_LONG_DOT);

  aiSessionStats = mkLabel(aiSessionCard, "", &lv_font_montserrat_12, C_MUTED, 12, 126, 432, 18);
  lv_label_set_long_mode(aiSessionStats, LV_LABEL_LONG_DOT);
  aiSessionMoreBtn = mkButton(aiPreviewBox, "Ver", 380, 1, 44, 16, cbAiSessionDetail, nullptr);
  if (aiSessionMoreBtn) {
    lv_obj_t* moreLabel = lv_obj_get_child(aiSessionMoreBtn, 0);
    if (moreLabel) lv_obj_set_style_text_font(moreLabel, &lv_font_montserrat_12, 0);
    lv_obj_set_style_radius(aiSessionMoreBtn, 7, 0);
  }
  aiPaintButton(aiSessionMoreBtn, C_PANEL2, C_TEXT);

  aiActivityCard = aiMakeCard(aiScroll, 98, C_LINE);
  mkLabel(aiActivityCard, "Actividad", &lv_font_montserrat_14, C_TEXT, 12, 8, 200, 20);
  for (int i = 0; i < AI_MAX_EVENTS; i++) {
    aiEventDot[i] = aiMakeDot(aiActivityCard, 12, 34 + i * 22, 6, C_ACCENT);
    aiEventText[i] = mkLabel(aiActivityCard, "", &lv_font_montserrat_12, C_MUTED, 26, 28 + i * 22, 350, 18);
    lv_label_set_long_mode(aiEventText[i], LV_LABEL_LONG_DOT);
    aiEventAge[i] = mkLabel(aiActivityCard, "", &lv_font_montserrat_12, C_MUTED, 382, 28 + i * 22, 62, 18, LV_TEXT_ALIGN_RIGHT);
  }

  aiInfoCard = aiMakeCard(aiScroll, 88, C_LINE);
  lv_obj_add_flag(aiInfoCard, LV_OBJ_FLAG_HIDDEN);
  aiInfoTitle = mkLabel(aiInfoCard, "Sin conexion", &lv_font_montserrat_16, C_TEXT, 12, 10, 432, 24);
  aiInfoText = mkLabel(aiInfoCard, "", &lv_font_montserrat_12, C_MUTED, 12, 38, 432, 42);

  // Session list sheet.
  aiModal = lv_obj_create(page);
  lv_obj_set_pos(aiModal, 0, 0);
  lv_obj_set_size(aiModal, 480, 380);
  lv_obj_set_style_bg_color(aiModal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(aiModal, LV_OPA_70, 0);
  lv_obj_set_style_border_width(aiModal, 0, 0);
  lv_obj_set_style_pad_all(aiModal, 0, 0);
  lv_obj_clear_flag(aiModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(aiModal, LV_OBJ_FLAG_HIDDEN);
  mkPanel(aiModal, 16, 40, 448, 300, C_PANEL, 14);
  mkLabel(aiModal, "Sesiones", &lv_font_montserrat_16, C_TEXT, 34, 52, 300, 24);
  mkButton(aiModal, "Cerrar", 376, 52, 64, 28, cbAiModalClose, nullptr);
  aiModalList = lv_obj_create(aiModal);
  lv_obj_set_pos(aiModalList, 34, 92);
  lv_obj_set_size(aiModalList, 412, 236);
  lv_obj_set_style_bg_opa(aiModalList, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(aiModalList, 0, 0);
  lv_obj_set_style_pad_all(aiModalList, 0, 0);
  lv_obj_set_style_pad_row(aiModalList, 6, 0);
  lv_obj_set_flex_flow(aiModalList, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(aiModalList, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(aiModalList, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(aiModalList, LV_SCROLLBAR_MODE_OFF);
  for (int i = 0; i < AI_MAX_SESSIONS; i++) {
    lv_obj_t* btn = lv_btn_create(aiModalList);
    aiModalBtn[i] = btn;
    lv_obj_set_width(btn, 402);
    lv_obj_set_height(btn, 46);
    lv_obj_set_style_radius(btn, 9, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(C_PANEL2), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(C_LINE), 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    aiModalDot[i] = aiMakeDot(btn, 12, 18, 8, C_MUTED);
    lv_obj_t* label = lv_label_create(btn);
    aiModalLabel[i] = label;
    lv_obj_set_pos(label, 28, 4);
    lv_obj_set_size(label, 288, 20);
    lv_label_set_text(label, "");
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(C_TEXT), 0);
    lv_obj_t* sub = lv_label_create(btn);
    aiModalSub[i] = sub;
    lv_obj_set_pos(sub, 28, 23);
    lv_obj_set_size(sub, 288, 16);
    lv_label_set_text(sub, "");
    lv_label_set_long_mode(sub, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(sub, lv_color_hex(C_MUTED), 0);
    lv_obj_t* state = lv_label_create(btn);
    aiModalState[i] = state;
    lv_obj_set_pos(state, 322, 4);
    lv_obj_set_size(state, 74, 18);
    lv_label_set_text(state, "");
    lv_obj_set_style_text_font(state, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(state, lv_color_hex(C_MUTED), 0);
    lv_obj_set_style_text_align(state, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_t* age = lv_label_create(btn);
    aiModalAge[i] = age;
    lv_obj_set_pos(age, 322, 23);
    lv_obj_set_size(age, 74, 16);
    lv_label_set_text(age, "");
    lv_label_set_long_mode(age, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(age, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(age, lv_color_hex(C_MUTED), 0);
    lv_obj_set_style_text_align(age, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_add_event_cb(btn, cbAiListRow, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_HIDDEN);
  }

  // Session detail sheet.
  aiDetailModal = lv_obj_create(page);
  lv_obj_set_pos(aiDetailModal, 0, 0);
  lv_obj_set_size(aiDetailModal, 480, 380);
  lv_obj_set_style_bg_color(aiDetailModal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(aiDetailModal, LV_OPA_70, 0);
  lv_obj_set_style_border_width(aiDetailModal, 0, 0);
  lv_obj_set_style_pad_all(aiDetailModal, 0, 0);
  lv_obj_clear_flag(aiDetailModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(aiDetailModal, LV_OBJ_FLAG_HIDDEN);
  mkPanel(aiDetailModal, 8, 8, 464, 364, C_PANEL, 16);
  aiDetailKind = mkLabel(aiDetailModal, "SESION", &lv_font_montserrat_12, C_ACCENT, 20, 20, 100, 20);
  aiDetailState = mkLabel(aiDetailModal, "", &lv_font_montserrat_12, C_MUTED, 120, 20, 250, 20);
  mkButton(aiDetailModal, "Cerrar", 388, 16, 64, 28, cbAiDetailClose, nullptr);
  aiDetailTitle = mkLabel(aiDetailModal, "", &lv_font_montserrat_20, C_TEXT, 20, 48, 432, 28);
  lv_label_set_long_mode(aiDetailTitle, LV_LABEL_LONG_DOT);
  aiDetailMeta = mkLabel(aiDetailModal, "", &lv_font_montserrat_12, C_MUTED, 20, 80, 432, 18);
  lv_label_set_long_mode(aiDetailMeta, LV_LABEL_LONG_DOT);
  aiDetailStats = mkLabel(aiDetailModal, "", &lv_font_montserrat_12, C_MUTED, 20, 100, 432, 18);
  aiDetailTag = mkLabel(aiDetailModal, "RESPUESTA", &lv_font_montserrat_12, C_GREEN, 20, 124, 300, 16);
  lv_obj_t* detailBox = lv_obj_create(aiDetailModal);
  lv_obj_set_pos(detailBox, 20, 144);
  lv_obj_set_size(detailBox, 440, 208);
  lv_obj_set_style_bg_color(detailBox, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_bg_opa(detailBox, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(detailBox, 1, 0);
  lv_obj_set_style_border_color(detailBox, lv_color_hex(C_LINE), 0);
  lv_obj_set_style_radius(detailBox, 10, 0);
  lv_obj_set_style_pad_all(detailBox, 8, 0);
  lv_obj_set_scroll_dir(detailBox, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(detailBox, LV_SCROLLBAR_MODE_AUTO);
  aiDetailText = lv_spangroup_create(detailBox);
  lv_obj_set_width(aiDetailText, 420);
  lv_obj_set_height(aiDetailText, 2000);
  lv_spangroup_set_mode(aiDetailText, LV_SPAN_MODE_BREAK);
  lv_spangroup_set_overflow(aiDetailText, LV_SPAN_OVERFLOW_CLIP);
  lv_spangroup_set_align(aiDetailText, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_style_pad_top(aiDetailText, 2, 0);
  lv_obj_set_style_text_font(aiDetailText, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(aiDetailText, lv_color_hex(C_TEXT), 0);

  // Approval / question modal.
  aiReqModal = lv_obj_create(page);
  lv_obj_set_pos(aiReqModal, 0, 0);
  lv_obj_set_size(aiReqModal, 480, 380);
  lv_obj_set_style_bg_color(aiReqModal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(aiReqModal, LV_OPA_70, 0);
  lv_obj_set_style_border_width(aiReqModal, 0, 0);
  lv_obj_set_style_pad_all(aiReqModal, 0, 0);
  lv_obj_clear_flag(aiReqModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(aiReqModal, LV_OBJ_FLAG_HIDDEN);
  mkPanel(aiReqModal, 8, 8, 464, 364, C_PANEL, 16);
  aiReqKind = mkLabel(aiReqModal, "PERMISO", &lv_font_montserrat_12, C_YELLOW, 20, 20, 100, 20);
  aiReqSession = mkLabel(aiReqModal, "", &lv_font_montserrat_12, C_MUTED, 120, 20, 250, 20);
  lv_label_set_long_mode(aiReqSession, LV_LABEL_LONG_DOT);
  mkButton(aiReqModal, "Luego", 388, 16, 64, 28, cbAiReqClose, nullptr);
  aiReqTitle = mkLabel(aiReqModal, "", &lv_font_montserrat_20, C_TEXT, 20, 48, 432, 30);
  lv_label_set_long_mode(aiReqTitle, LV_LABEL_LONG_DOT);
  aiReqRiskPill = mkPanel(aiReqModal, 20, 82, 132, 22, C_PANEL2, 11);
  lv_obj_set_style_border_width(aiReqRiskPill, 1, 0);
  aiReqRisk = mkLabel(aiReqRiskPill, "", &lv_font_montserrat_12, C_RED, 4, 2, 124, 18, LV_TEXT_ALIGN_CENTER);

  aiReqTextBox = lv_obj_create(aiReqModal);
  lv_obj_set_pos(aiReqTextBox, 20, 112);
  lv_obj_set_size(aiReqTextBox, 440, 90);
  lv_obj_set_style_bg_color(aiReqTextBox, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_bg_opa(aiReqTextBox, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(aiReqTextBox, 1, 0);
  lv_obj_set_style_border_color(aiReqTextBox, lv_color_hex(C_LINE), 0);
  lv_obj_set_style_radius(aiReqTextBox, 10, 0);
  lv_obj_set_style_pad_all(aiReqTextBox, 8, 0);
  lv_obj_set_scroll_dir(aiReqTextBox, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(aiReqTextBox, LV_SCROLLBAR_MODE_AUTO);
  aiReqText = lv_label_create(aiReqTextBox);
  lv_obj_set_width(aiReqText, 416);
  lv_label_set_text(aiReqText, "");
  lv_obj_set_style_text_font(aiReqText, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(aiReqText, lv_color_hex(C_TEXT), 0);
  lv_label_set_long_mode(aiReqText, LV_LABEL_LONG_WRAP);

  aiReqOptions = lv_obj_create(aiReqModal);
  lv_obj_set_pos(aiReqOptions, 20, 208);
  lv_obj_set_size(aiReqOptions, 440, 116);
  lv_obj_set_style_bg_opa(aiReqOptions, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(aiReqOptions, 0, 0);
  lv_obj_set_style_pad_all(aiReqOptions, 0, 0);
  lv_obj_set_style_pad_row(aiReqOptions, 4, 0);
  lv_obj_set_flex_flow(aiReqOptions, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(aiReqOptions, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(aiReqOptions, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(aiReqOptions, LV_SCROLLBAR_MODE_OFF);
  lv_obj_add_flag(aiReqOptions, LV_OBJ_FLAG_HIDDEN);
  for (int i = 0; i < AI_MAX_OPTIONS; i++) {
    lv_obj_t* btn = lv_btn_create(aiReqOptions);
    aiReqOptionBtn[i] = btn;
    lv_obj_set_width(btn, 426);
    lv_obj_set_height(btn, 34);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(C_PANEL2), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(C_LINE), 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_t* label = lv_label_create(btn);
    aiReqOptionLabel[i] = label;
    lv_obj_set_size(label, 410, 20);
    lv_label_set_text(label, "");
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(C_TEXT), 0);
    lv_obj_center(label);
    lv_obj_add_event_cb(btn, cbAiOption, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_HIDDEN);
  }

  aiReqOtherBtn = mkButton(aiReqModal, "Responder", 20, 332, 440, 36, cbAiOther, nullptr);
  aiPaintButton(aiReqOtherBtn, C_ACCENT, 0x06222A);
  lv_obj_add_flag(aiReqOtherBtn, LV_OBJ_FLAG_HIDDEN);
  aiPermitBtn = mkButton(aiReqModal, "Permitir", 20, 296, 140, 44, cbAiPermit, (void*)"once");
  aiPaintButton(aiPermitBtn, C_GREEN, 0x06222A);
  lv_obj_add_flag(aiPermitBtn, LV_OBJ_FLAG_HIDDEN);
  aiAlwaysBtn = mkButton(aiReqModal, "Siempre", 170, 296, 140, 44, cbAiPermit, (void*)"always");
  aiPaintButton(aiAlwaysBtn, C_ACCENT, 0x06222A);
  lv_obj_add_flag(aiAlwaysBtn, LV_OBJ_FLAG_HIDDEN);
  aiDenyBtn = mkButton(aiReqModal, "Denegar", 320, 296, 140, 44, cbAiPermit, (void*)"reject");
  aiPaintButton(aiDenyBtn, C_RED, 0xFFFFFF);
  lv_obj_add_flag(aiDenyBtn, LV_OBJ_FLAG_HIDDEN);

  // Free-text modal.
  aiKbModal = lv_obj_create(page);
  lv_obj_set_pos(aiKbModal, 0, 0);
  lv_obj_set_size(aiKbModal, 480, 380);
  lv_obj_set_style_bg_color(aiKbModal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(aiKbModal, LV_OPA_70, 0);
  lv_obj_set_style_border_width(aiKbModal, 0, 0);
  lv_obj_set_style_pad_all(aiKbModal, 0, 0);
  lv_obj_clear_flag(aiKbModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN);
  mkPanel(aiKbModal, 8, 8, 464, 364, C_PANEL, 16);
  aiKbTitle = mkLabel(aiKbModal, "", &lv_font_montserrat_14, C_TEXT, 24, 24, 432, 44);
  aiKbText = lv_textarea_create(aiKbModal);
  lv_obj_set_pos(aiKbText, 24, 76);
  lv_obj_set_size(aiKbText, 432, 42);
  lv_textarea_set_one_line(aiKbText, true);
  lv_textarea_set_placeholder_text(aiKbText, "Respuesta");
  lv_obj_set_style_bg_color(aiKbText, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_text_color(aiKbText, lv_color_hex(C_TEXT), 0);
  lv_obj_set_style_border_color(aiKbText, lv_color_hex(C_LINE), 0);
  lv_obj_set_style_border_width(aiKbText, 1, 0);
  lv_obj_set_style_radius(aiKbText, 8, 0);
  lv_obj_set_style_text_font(aiKbText, &lv_font_montserrat_16, 0);
  mkButton(aiKbModal, "Enviar", 24, 130, 200, 40, cbAiKbSend, nullptr, true);
  mkButton(aiKbModal, "Cancelar", 256, 130, 200, 40, cbAiKbCancel, nullptr);

  // PIN de acceso a la pagina IA.
  aiPinModal = lv_obj_create(page);
  lv_obj_set_pos(aiPinModal, 0, 0);
  lv_obj_set_size(aiPinModal, 480, 380);
  lv_obj_set_style_bg_color(aiPinModal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(aiPinModal, LV_OPA_80, 0);
  lv_obj_set_style_border_width(aiPinModal, 0, 0);
  lv_obj_set_style_pad_all(aiPinModal, 0, 0);
  lv_obj_clear_flag(aiPinModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(aiPinModal, LV_OBJ_FLAG_HIDDEN);
  mkPanel(aiPinModal, 8, 8, 464, 364, C_PANEL, 16);
  mkLabel(aiPinModal, "PIN de IA", &lv_font_montserrat_20, C_TEXT, 24, 20, 432, 28);
  mkLabel(aiPinModal, "Ingresa el PIN para acceder", &lv_font_montserrat_12, C_MUTED, 24, 54, 432, 20);
  aiPinDots = mkLabel(aiPinModal, "----", &lv_font_montserrat_28, C_ACCENT, 24, 86, 432, 36, LV_TEXT_ALIGN_CENTER);
  aiPinMsg = mkLabel(aiPinModal, "", &lv_font_montserrat_12, C_RED, 24, 126, 432, 20, LV_TEXT_ALIGN_CENTER);
  aiPinMatrix = lv_btnmatrix_create(aiPinModal);
  lv_obj_set_pos(aiPinMatrix, 60, 160);
  lv_obj_set_size(aiPinMatrix, 360, 190);
  static const char* pinMap[] = {
    "1", "2", "3", "\n",
    "4", "5", "6", "\n",
    "7", "8", "9", "\n",
    "Borrar", "0", "OK", ""
  };
  lv_btnmatrix_set_map(aiPinMatrix, pinMap);
  lv_obj_set_style_bg_color(aiPinMatrix, lv_color_hex(C_PANEL2), LV_PART_MAIN);
  lv_obj_set_style_border_width(aiPinMatrix, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(aiPinMatrix, 6, 0);
  lv_obj_set_style_bg_color(aiPinMatrix, lv_color_hex(C_PANEL), LV_PART_ITEMS);
  lv_obj_set_style_border_width(aiPinMatrix, 1, LV_PART_ITEMS);
  lv_obj_set_style_border_color(aiPinMatrix, lv_color_hex(C_LINE), LV_PART_ITEMS);
  lv_obj_set_style_radius(aiPinMatrix, 8, LV_PART_ITEMS);
  lv_obj_set_style_text_color(aiPinMatrix, lv_color_hex(C_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_text_font(aiPinMatrix, &lv_font_montserrat_16, LV_PART_ITEMS);
  lv_obj_add_event_cb(aiPinMatrix, cbAiPinKey, LV_EVENT_VALUE_CHANGED, nullptr);

  updateAiPage();
}

static void updateAiPage() {
  if (!aiStatusPill || !aiSessionCard) return;

  const char* statusText = "Conectado";
  uint32_t statusColor = C_GREEN;
  if (!s_ai.configured) { statusText = "Sin configurar"; statusColor = C_RED; }
  else if (!s_ai.online) { statusText = "Sin conexion"; statusColor = C_RED; }
  else if (!s_ai.opencode && !s_ai.claude) { statusText = "Sin OpenCode"; statusColor = C_YELLOW; }
  aiSetPill(aiStatusPill, aiStatus, statusText, statusColor);

  int selected = aiSelectedIndex();
  if (selected < 0 && s_ai.sessionCount > 0) {
    selected = 0;
    s_aiSelectedId = s_ai.sessions[0].id;
  }
  if (selected < 0) s_aiSelectedId = "";

  int chipOrder[AI_MAX_SESSIONS];
  int chipOrderCount = aiBuildSessionOrder(chipOrder);
  for (int slot = 0; slot < AI_MAX_CHIPS; slot++) {
    if (!aiChip[slot]) continue;
    if (slot < chipOrderCount) {
      int idx = chipOrder[slot];
      s_aiChipMap[slot] = idx;
      AiSessionInfo& info = s_ai.sessions[idx];
      lv_label_set_text(aiChipLabel[slot], aiClip(info.title, 18).c_str());
      lv_obj_clear_flag(aiChip[slot], LV_OBJ_FLAG_HIDDEN);
      bool on = (idx == selected);
      lv_obj_set_style_bg_color(aiChip[slot], lv_color_hex(on ? C_ACCENT : C_PANEL2), 0);
      lv_obj_set_style_bg_opa(aiChip[slot], LV_OPA_COVER, 0);
      lv_obj_set_style_border_color(aiChip[slot], lv_color_hex(on ? C_ACCENT : C_LINE), 0);
      if (aiChipLabel[slot]) lv_obj_set_style_text_color(aiChipLabel[slot], lv_color_hex(on ? 0x06222A : C_TEXT), 0);
      if (aiChipDot[slot]) lv_obj_set_style_bg_color(aiChipDot[slot], lv_color_hex(info.status == "running" ? C_GREEN : C_MUTED), 0);
    } else {
      s_aiChipMap[slot] = -1;
      lv_obj_add_flag(aiChip[slot], LV_OBJ_FLAG_HIDDEN);
    }
  }

  if (aiListBtn) {
    lv_obj_t* listLabel = lv_obj_get_child(aiListBtn, 0);
    if (listLabel) {
      String listText = "Lista";
      if (s_ai.sessionCount) {
        listText += " ";
        listText += String((unsigned int)s_ai.sessionCount);
      }
      lv_label_set_text(listLabel, listText.c_str());
    }
  }

  bool connected = s_ai.configured && s_ai.online;
  bool hasSessions = connected && s_ai.sessionCount > 0;
  if (!hasSessions) {
    if (aiSessionCard) lv_obj_add_flag(aiSessionCard, LV_OBJ_FLAG_HIDDEN);
    if (aiActivityCard) lv_obj_add_flag(aiActivityCard, LV_OBJ_FLAG_HIDDEN);
    if (aiInfoCard) lv_obj_clear_flag(aiInfoCard, LV_OBJ_FLAG_HIDDEN);
    if (!s_ai.configured) {
      aiSetLabel(aiInfoTitle, "Sin configurar", C_TEXT);
      aiSetLabel(aiInfoText, "Configura la URL y el token del puente en Ajustes web.", C_MUTED);
    } else if (!s_ai.online) {
      aiSetLabel(aiInfoTitle, "Sin conexion al puente", C_TEXT);
      aiSetLabel(aiInfoText, s_ai.error.length() ? s_ai.error : "Revisa la URL y que el puente este arrancado.", C_MUTED);
    } else if (!s_ai.opencode && !s_ai.claude) {
      aiSetLabel(aiInfoTitle, "OpenCode/Claude no disponible", C_TEXT);
      aiSetLabel(aiInfoText, "El puente responde, pero no hay agentes activos.", C_MUTED);
    } else {
      aiSetLabel(aiInfoTitle, "Sin sesiones activas", C_TEXT);
      aiSetLabel(aiInfoText, "Abre una sesion en OpenCode o Claude y se reflejara aqui.", C_MUTED);
    }
  } else {
    if (aiInfoCard) lv_obj_add_flag(aiInfoCard, LV_OBJ_FLAG_HIDDEN);
    if (aiSessionCard) lv_obj_clear_flag(aiSessionCard, LV_OBJ_FLAG_HIDDEN);
    if (aiActivityCard) lv_obj_clear_flag(aiActivityCard, LV_OBJ_FLAG_HIDDEN);
    AiSessionInfo& info = s_ai.sessions[selected];
    aiSetLabel(aiSessionTitle, info.title, C_TEXT);

    bool done = (info.phase == "done");
    bool running = (info.status == "running");
    const char* sessionState = "EN REPOSO";
    uint32_t sessionStateColor = C_MUTED;
    if (done) {
      sessionState = (info.outcome == "failed") ? "FALLIDA" : "COMPLETADA";
      sessionStateColor = (info.outcome == "failed") ? C_RED : C_GREEN;
    } else if (info.phase == "waiting") {
      sessionState = "EN ESPERA";
      sessionStateColor = C_YELLOW;
    } else if (running) {
      sessionState = "EN CURSO";
      sessionStateColor = C_GREEN;
    }
    aiSetLabel(aiSessionStatus, sessionState, sessionStateColor);

    String meta = info.project.length() ? info.project : "OpenCode";
    String agents = info.agents.length() ? info.agents : info.agent;
    if (agents.length()) {
      meta += "  ";
      meta += agents;
    }
    if (info.model.length()) {
      meta += "  ";
      meta += info.model;
    }
    aiSetLabel(aiSessionMeta, meta, C_MUTED);

    String phaseLine = aiPhaseName(info.phase, info.status, info.outcome);
    if ((info.phase == "executing" || info.phase == "tool") && info.task.length()) {
      phaseLine += "  ";
      phaseLine += info.task;
    }
    aiSetLabel(aiPhase, phaseLine, C_TEXT);
    if (aiPhaseDot) {
      lv_obj_set_style_bg_color(aiPhaseDot, lv_color_hex(aiPhaseColor(info.phase, info.outcome)), 0);
    }

    String previewText = info.preview.length() ? info.preview
                         : (info.task.length() ? info.task : "Sin detalle reciente");
    aiSetLabel(aiPreviewTag, aiPreviewName(info.previewKind, done), aiPreviewColor(info.previewKind));
    aiSetLabel(aiPreview, previewText, C_TEXT);

    String stats;
    if (info.elapsed) stats += aiDurationText(info.elapsed);
    if (info.tokens) {
      if (stats.length()) stats += "  ";
      stats += aiTokensText(info.tokens);
      stats += " tok";
    }
    if (info.tokPerSec > 0.0f) {
      if (stats.length()) stats += "  ";
      stats += aiRateText(info.tokPerSec);
    }
    if (agents.length()) {
      if (stats.length()) stats += "  ";
      stats += agents;
    }
    aiSetLabel(aiSessionStats, stats.length() ? stats : "Sin datos de la tarea", C_MUTED);
    for (int i = 0; i < AI_MAX_EVENTS; i++) {
      if (!aiEventText[i]) continue;
      if (i < s_ai.eventCount) {
        lv_label_set_text(aiEventText[i], s_ai.events[i].text.c_str());
        lv_label_set_text(aiEventAge[i], aiAgeText(s_ai.events[i].age).c_str());
        lv_obj_clear_flag(aiEventDot[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(aiEventText[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(aiEventAge[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(aiEventDot[i], lv_color_hex(aiEventColor(s_ai.events[i].text)), 0);
        lv_obj_set_style_text_color(aiEventText[i], lv_color_hex(C_TEXT), 0);
      } else {
        lv_obj_add_flag(aiEventDot[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(aiEventAge[i], LV_OBJ_FLAG_HIDDEN);
        if (i == 0 && s_ai.eventCount == 0) {
          lv_label_set_text(aiEventText[i], "Sin actividad reciente");
          lv_obj_set_style_text_color(aiEventText[i], lv_color_hex(C_MUTED), 0);
          lv_obj_clear_flag(aiEventText[i], LV_OBJ_FLAG_HIDDEN);
        } else {
          lv_obj_add_flag(aiEventText[i], LV_OBJ_FLAG_HIDDEN);
        }
      }
    }
  }

  if (s_ai.pendingKind) {
    if (aiPendingBanner) lv_obj_clear_flag(aiPendingBanner, LV_OBJ_FLAG_HIDDEN);
    bool perm = (s_ai.pendingKind == 1);
    uint32_t color = perm ? C_YELLOW : C_ACCENT;
    if (aiPendingBanner) lv_obj_set_style_border_color(aiPendingBanner, lv_color_hex(color), 0);
    if (aiPendingBannerIcon) lv_obj_set_style_text_color(aiPendingBannerIcon, lv_color_hex(color), 0);
    aiSetLabel(aiPendingBannerTitle, perm ? "Permiso pendiente" : "Pregunta pendiente", C_TEXT);
    String detail = perm ? s_ai.permission.sessionTitle + " - " + s_ai.permission.action
                         : s_ai.form.sessionTitle + " - " + s_ai.form.title;
    aiSetLabel(aiPendingBannerText, detail, C_MUTED);
  } else {
    if (aiPendingBanner) lv_obj_add_flag(aiPendingBanner, LV_OBJ_FLAG_HIDDEN);
  }

  String pid = aiPendingId();
  if (!pid.length()) {
    aiHideRequestModal();
    s_aiShownReqId = "";
    s_aiDismissedId = "";
    s_aiAlwaysArmed = false;
  } else {
    if (pid != s_aiShownReqId) {
      s_aiAlwaysArmed = false;
      s_aiShownReqId = pid;
      if (pid != s_aiDismissedId) aiShowRequestModal();
    }
    bool perm = (s_ai.pendingKind == 1);
    aiSetLabel(aiReqKind, perm ? "PERMISO" : "PREGUNTA", perm ? C_YELLOW : C_ACCENT);
    aiSetLabel(aiReqSession, perm ? s_ai.permission.sessionTitle : s_ai.form.sessionTitle, C_MUTED);
    if (perm) {
      AiPendingPermission& p = s_ai.permission;
      aiSetLabel(aiReqTitle, p.action, C_TEXT);
      String detail;
      for (int i = 0; i < p.resourceCount; i++) {
        if (detail.length()) detail += "\n";
        detail += p.resources[i];
      }
      if (p.message.length()) {
        if (detail.length()) detail += "\n\n";
        detail += p.message;
      }
      aiSetLabel(aiReqText, detail.length() ? detail : "Sin detalle del comando.", C_TEXT);
      int level = aiRiskLevelFromName(p.risk);
      if (level < 0) level = aiRiskLevel(p.action, detail);
      const char* riskText = "RIESGO BAJO";
      uint32_t riskColor = C_GREEN;
      aiRiskStyle(level, &riskText, &riskColor);
      if (aiReqRiskPill) lv_obj_clear_flag(aiReqRiskPill, LV_OBJ_FLAG_HIDDEN);
      aiSetPill(aiReqRiskPill, aiReqRisk, riskText, riskColor);
      if (aiReqOptions) lv_obj_add_flag(aiReqOptions, LV_OBJ_FLAG_HIDDEN);
      if (aiReqOtherBtn) lv_obj_add_flag(aiReqOtherBtn, LV_OBJ_FLAG_HIDDEN);
      if (aiPermitBtn) lv_obj_clear_flag(aiPermitBtn, LV_OBJ_FLAG_HIDDEN);
      if (aiAlwaysBtn) {
        if (p.canAlways) lv_obj_clear_flag(aiAlwaysBtn, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(aiAlwaysBtn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t* l = lv_obj_get_child(aiAlwaysBtn, 0);
        if (l) lv_label_set_text(l, s_aiAlwaysArmed ? "Confirmar" : "Siempre");
      }
      if (aiDenyBtn) lv_obj_clear_flag(aiDenyBtn, LV_OBJ_FLAG_HIDDEN);
    } else {
      AiPendingForm& f = s_ai.form;
      aiSetLabel(aiReqTitle, f.title.length() ? f.title : "Pregunta", C_TEXT);
      if (aiReqRiskPill) lv_obj_add_flag(aiReqRiskPill, LV_OBJ_FLAG_HIDDEN);
      if (aiPermitBtn) lv_obj_add_flag(aiPermitBtn, LV_OBJ_FLAG_HIDDEN);
      if (aiAlwaysBtn) lv_obj_add_flag(aiAlwaysBtn, LV_OBJ_FLAG_HIDDEN);
      if (aiDenyBtn) lv_obj_add_flag(aiDenyBtn, LV_OBJ_FLAG_HIDDEN);
      if (f.fieldCount != 1) {
        aiSetLabel(aiReqText, String((unsigned long)f.fieldCount) + " campos. Responde este formulario en el PC.", C_MUTED);
        if (aiReqOptions) lv_obj_add_flag(aiReqOptions, LV_OBJ_FLAG_HIDDEN);
        if (aiReqOtherBtn) lv_obj_add_flag(aiReqOtherBtn, LV_OBJ_FLAG_HIDDEN);
      } else {
        AiFormField& field = f.fields[0];
        String detail = field.title;
        if (field.description.length()) detail += String("\n") + field.description;
        aiSetLabel(aiReqText, detail.length() ? detail : "Responde a la pregunta.", C_TEXT);
        int options = field.optionCount;
        if (field.type == "boolean") options = 2;
        if (options > 0) {
          if (aiReqOptions) lv_obj_clear_flag(aiReqOptions, LV_OBJ_FLAG_HIDDEN);
          for (int i = 0; i < AI_MAX_OPTIONS; i++) {
            if (!aiReqOptionBtn[i]) continue;
            if (i < options) {
              String label;
              if (field.type == "boolean") label = (i == 0) ? "Si" : "No";
              else label = field.options[i].label;
              lv_label_set_text(aiReqOptionLabel[i], label.c_str());
              lv_obj_clear_flag(aiReqOptionBtn[i], LV_OBJ_FLAG_HIDDEN);
            } else {
              lv_obj_add_flag(aiReqOptionBtn[i], LV_OBJ_FLAG_HIDDEN);
            }
          }
        } else if (aiReqOptions) {
          lv_obj_add_flag(aiReqOptions, LV_OBJ_FLAG_HIDDEN);
        }
        if (aiReqOtherBtn) {
          if (options == 0 || field.custom) {
            lv_obj_clear_flag(aiReqOtherBtn, LV_OBJ_FLAG_HIDDEN);
            lv_obj_t* l = lv_obj_get_child(aiReqOtherBtn, 0);
            if (l) lv_label_set_text(l, options ? "Otra respuesta" : "Responder");
          } else {
            lv_obj_add_flag(aiReqOtherBtn, LV_OBJ_FLAG_HIDDEN);
          }
        }
      }
    }
    if (s_aiBusy) {
      bool same = ((s_ai.pendingKind == 1 && s_ai.permission.id == s_aiActionId) ||
                   (s_ai.pendingKind == 2 && s_ai.form.id == s_aiActionId));
      if (!same || millis() - s_aiActionAt > 3000) s_aiBusy = false;
    }
    bool busy = s_aiBusy;
    aiEnableButton(aiPermitBtn, !busy);
    aiEnableButton(aiAlwaysBtn, !busy);
    aiEnableButton(aiDenyBtn, !busy);
    aiEnableButton(aiReqOtherBtn, !busy);
    for (int i = 0; i < AI_MAX_OPTIONS; i++) aiEnableButton(aiReqOptionBtn[i], !busy);
  }

  aiUpdateDetailModal();

  if (s_ai.error.length() && s_ai.error != s_aiErrorShown) {
    s_aiErrorShown = s_ai.error;
    String msg = String("IA: ") + s_ai.error;
    if (msg.length() > 80) msg = msg.substring(0, 77) + "...";
    uiToast(msg.c_str());
  } else if (!s_ai.error.length()) {
    s_aiErrorShown = "";
  }

  bool listOpen = aiModal && !lv_obj_has_flag(aiModal, LV_OBJ_FLAG_HIDDEN);
  bool reqOpen = aiReqModal && !lv_obj_has_flag(aiReqModal, LV_OBJ_FLAG_HIDDEN);
  if (listOpen && !reqOpen) aiShowSessionList(false);

  if (aiPinModal && s_aiPinEnabled && !s_aiUnlocked) {
    lv_obj_clear_flag(aiPinModal, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(aiPinModal);
  }
}

static void uiSetAiBadge(bool on) {
  if (!aiBadge) return;
  if (on) lv_obj_clear_flag(aiBadge, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(aiBadge, LV_OBJ_FLAG_HIDDEN);
}

static void aiResetObjects() {
  for (int i = 0; i < AI_MAX_CHIPS; i++) {
    aiChip[i] = nullptr;
    aiChipDot[i] = nullptr;
    aiChipLabel[i] = nullptr;
    s_aiChipMap[i] = -1;
  }
  for (int i = 0; i < AI_MAX_SESSIONS; i++) {
    aiModalBtn[i] = nullptr;
    aiModalDot[i] = nullptr;
    aiModalLabel[i] = nullptr;
    aiModalSub[i] = nullptr;
    aiModalState[i] = nullptr;
    aiModalAge[i] = nullptr;
    s_aiListMap[i] = -1;
  }
  for (int i = 0; i < AI_MAX_OPTIONS; i++) {
    aiReqOptionBtn[i] = nullptr;
    aiReqOptionLabel[i] = nullptr;
  }
  for (int i = 0; i < AI_MAX_EVENTS; i++) {
    aiEventDot[i] = nullptr;
    aiEventText[i] = nullptr;
    aiEventAge[i] = nullptr;
  }
  aiScroll = nullptr;
  aiStatusPill = nullptr;
  aiStatus = nullptr;
  aiSessions = nullptr;
  aiListBtn = nullptr;
  aiRefreshBtn = nullptr;
  aiPendingBanner = nullptr;
  aiPendingBannerIcon = nullptr;
  aiPendingBannerTitle = nullptr;
  aiPendingBannerText = nullptr;
  aiReviewBtn = nullptr;
  aiSessionCard = nullptr;
  aiSessionTitle = nullptr;
  aiSessionStatus = nullptr;
  aiSessionMeta = nullptr;
  aiPhaseDot = nullptr;
  aiPhase = nullptr;
  aiPreviewBox = nullptr;
  aiPreviewTag = nullptr;
  aiPreview = nullptr;
  aiSessionStats = nullptr;
  aiSessionMoreBtn = nullptr;
  aiActivityCard = nullptr;
  aiInfoCard = nullptr;
  aiInfoTitle = nullptr;
  aiInfoText = nullptr;
  aiModal = nullptr;
  aiModalList = nullptr;
  aiDetailModal = nullptr;
  aiDetailKind = nullptr;
  aiDetailState = nullptr;
  aiDetailTitle = nullptr;
  aiDetailMeta = nullptr;
  aiDetailStats = nullptr;
  aiDetailTag = nullptr;
  aiDetailText = nullptr;
  s_aiDetailId = "";
  s_ai.sessionCount = 0;
  for (int i = 0; i < AI_MAX_SESSIONS; i++) s_ai.sessions[i] = AiSessionInfo();
  s_ai.eventCount = 0;
  for (int i = 0; i < AI_MAX_EVENTS; i++) s_ai.events[i] = AiEventInfo();
  s_ai.lastEvent = "";
  s_aiDetailAt = 0;
  s_aiDetailShown = "";
  aiReqModal = nullptr;
  aiReqKind = nullptr;
  aiReqSession = nullptr;
  aiReqTitle = nullptr;
  aiReqRiskPill = nullptr;
  aiReqRisk = nullptr;
  aiReqTextBox = nullptr;
  aiReqText = nullptr;
  aiReqOptions = nullptr;
  aiReqOtherBtn = nullptr;
  aiPermitBtn = nullptr;
  aiAlwaysBtn = nullptr;
  aiDenyBtn = nullptr;
  aiKbModal = nullptr;
  aiKbTitle = nullptr;
  aiKbText = nullptr;
  aiKb = nullptr;
  aiPinModal = nullptr;
  aiPinDots = nullptr;
  aiPinMsg = nullptr;
  aiPinMatrix = nullptr;
  s_aiUnlocked = false;
  s_aiPinEnabled = false;
  s_aiPinBuf = "";
  s_aiKbRemove = false;
  s_aiBusy = false;
  s_aiAlwaysArmed = false;
  s_aiShownReqId = "";
  s_aiBuilt = false;
}

/* ---------------- bottom dock ---------------- */

static void cbDock(lv_event_t* e) {
  uiShowTab((int)(intptr_t)lv_event_get_user_data(e));
}

static void dockSetActive(int n) {
  for (int i = 0; i < 5; i++) {
    if (!dockBtn[i]) continue;
    bool on = (i == n);
    lv_obj_set_style_bg_opa(dockBtn[i], on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(dockBtn[i], lv_color_hex(C_ACCENT), 0);
    uint32_t fg = on ? 0x04222A : C_MUTED;
    if (dockIcon[i]) lv_obj_set_style_text_color(dockIcon[i], lv_color_hex(fg), 0);
    if (dockText[i]) lv_obj_set_style_text_color(dockText[i], lv_color_hex(fg), 0);
  }
}

static void buildDock() {
  lv_obj_t* dock = mkPanel(scrMain, 12, 420, 456, 52, C_PANEL, 16);
  lv_obj_set_style_bg_opa(dock, LV_OPA_90, 0);
  const char* icons[5] = {LV_SYMBOL_TINT, "$", LV_SYMBOL_IMAGE, LV_SYMBOL_LIST, LV_SYMBOL_SETTINGS};
  const char* labels[5] = {"Clima", "Cripto", "Imagenes", "IA", "Ajustes"};
  for (int i = 0; i < 5; i++) {
    lv_obj_t* b = lv_btn_create(dock);
    dockBtn[i] = b;
    lv_obj_set_pos(b, 4 + i * 90, 4);
    lv_obj_set_size(b, 86, 44);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(b, 0, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    dockIcon[i] = lv_label_create(b);
    lv_label_set_text(dockIcon[i], icons[i]);
    lv_obj_set_style_text_font(dockIcon[i], &lv_font_montserrat_14, 0);
    lv_obj_align(dockIcon[i], LV_ALIGN_TOP_MID, 0, 3);
    dockText[i] = lv_label_create(b);
    lv_label_set_text(dockText[i], labels[i]);
    lv_obj_set_style_text_font(dockText[i], &lv_font_montserrat_12, 0);
    lv_obj_align(dockText[i], LV_ALIGN_BOTTOM_MID, 0, -3);
    lv_obj_add_event_cb(b, cbDock, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    if (i == 3) {
      aiBadge = lv_obj_create(b);
      lv_obj_set_size(aiBadge, 8, 8);
      lv_obj_set_pos(aiBadge, 74, 3);
      lv_obj_set_style_bg_color(aiBadge, lv_color_hex(C_RED), 0);
      lv_obj_set_style_bg_opa(aiBadge, LV_OPA_COVER, 0);
      lv_obj_set_style_border_width(aiBadge, 0, 0);
      lv_obj_set_style_radius(aiBadge, 99, 0);
      lv_obj_clear_flag(aiBadge, LV_OBJ_FLAG_SCROLLABLE);
      lv_obj_clear_flag(aiBadge, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_flag(aiBadge, LV_OBJ_FLAG_HIDDEN);
    }
  }
  dockSetActive(0);
}

static void updateSettings() {
  if (!settingsWifi) return;
  String ssid = wifiSavedSsid();
  if (g_wifi.connected) {
    lv_label_set_text_fmt(settingsWifi, "%s  %d dBm", ssid.c_str(), g_wifi.rssi);
  } else {
    lv_label_set_text(settingsWifi, ssid.length() ? (ssid + " (sin conexion)").c_str() : "Sin WiFi configurada");
  }
  String ip = g_wifi.connected ? g_wifi.ip : String("--");
  lv_label_set_text_fmt(settingsIp, "IP %s  -  AP %s", ip.c_str(), wifiApSsid().c_str());
  lv_label_set_text(settingsVersion, "Firmware v" MP_VERSION "  -  480x480");
  uint16_t ss, sl;
  uint8_t br;
  configLock();
  ss = g_cfg.screenSec;
  sl = g_cfg.slideSec;
  br = g_cfg.brightness;
  configUnlock();
  if (settingsScreen) {
    lv_obj_t* l = lv_obj_get_child(settingsScreen, 0);
    if (l) lv_label_set_text(l, fmtSec(ss).c_str());
  }
  if (settingsSlide) {
    lv_obj_t* l = lv_obj_get_child(settingsSlide, 0);
    if (l) lv_label_set_text(l, fmtSec(sl).c_str());
  }
  if (settingsTheme) {
    lv_obj_t* l = lv_obj_get_child(settingsTheme, 0);
    if (l) lv_label_set_text(l, s_lightTheme ? "Tema: Claro" : "Tema: Oscuro");
  }
  if (settingsBrightness && !lv_slider_is_dragged(settingsBrightness)) {
    lv_slider_set_value(settingsBrightness, br, LV_ANIM_OFF);
    if (settingsBrightVal) lv_label_set_text_fmt(settingsBrightVal, "%d%%", br);
  }
}

/* ---------------- build main screen ---------------- */
static void buildMainScreen() {
  scrMain = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scrMain, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(scrMain, LV_OPA_COVER, 0);
  lv_obj_clear_flag(scrMain, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* bar = mkPanel(scrMain, 0, 0, 480, 34, C_PANEL, 0);
  lv_obj_set_style_border_width(bar, 0, 0);
  timeLabel = mkLabel(bar, "--:--", &lv_font_montserrat_18, C_TEXT, 10, 3, 100, 28);
  lv_obj_t* wifi = lv_obj_create(bar);
  lv_obj_set_pos(wifi, 416, 4);
  lv_obj_set_size(wifi, 54, 26);
  lv_obj_set_style_bg_opa(wifi, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(wifi, 0, 0);
  lv_obj_set_style_pad_all(wifi, 0, 0);
  lv_obj_clear_flag(wifi, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(wifi, LV_OBJ_FLAG_CLICKABLE);
  wifiArc = mkLabel(wifi, LV_SYMBOL_WIFI, &lv_font_montserrat_16, C_MUTED, 0, 1, 24, 24);
  for (int i = 0; i < 4; i++) {
    wifiBars[i] = lv_obj_create(wifi);
    lv_obj_set_pos(wifiBars[i], 28 + i * 6, 24 - (6 + i * 4));
    lv_obj_set_size(wifiBars[i], 3, 6 + i * 4);
    lv_obj_set_style_radius(wifiBars[i], 1, 0);
    lv_obj_set_style_border_width(wifiBars[i], 0, 0);
    lv_obj_set_style_pad_all(wifiBars[i], 0, 0);
    lv_obj_clear_flag(wifiBars[i], LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(wifiBars[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(wifiBars[i], lv_color_hex(C_LINE), 0);
    lv_obj_set_style_bg_opa(wifiBars[i], LV_OPA_30, 0);
  }

  lv_obj_t* content = lv_obj_create(scrMain);
  lv_obj_set_pos(content, 0, 34);
  lv_obj_set_size(content, 480, 380);
  lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(content, 0, 0);
  lv_obj_set_style_pad_all(content, 0, 0);
  lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

  pageWeather = lv_obj_create(content);
  pageCrypto = lv_obj_create(content);
  pageImages = lv_obj_create(content);
  pageSettings = lv_obj_create(content);
  pageAi = lv_obj_create(content);
  lv_obj_t* pages[5] = {pageWeather, pageCrypto, pageImages, pageAi, pageSettings};
  for (int i = 0; i < 5; i++) {
    lv_obj_set_pos(pages[i], 0, 0);
    lv_obj_set_size(pages[i], 480, 380);
    lv_obj_set_style_bg_opa(pages[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(pages[i], 0, 0);
    lv_obj_set_style_pad_all(pages[i], 0, 0);
    lv_obj_clear_flag(pages[i], LV_OBJ_FLAG_SCROLLABLE);
  }

  buildWeatherTab(pageWeather);
  buildCryptoTab(pageCrypto);
  buildImagesTab(pageImages);
  buildSettingsPage(pageSettings);
  lv_obj_add_flag(pageCrypto, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(pageImages, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(pageSettings, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(pageAi, LV_OBJ_FLAG_HIDDEN);
  buildDock();
}

/* ---------------- build viewer ---------------- */
static void buildViewerScreen() {
  scrViewer = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scrViewer, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(scrViewer, LV_OPA_COVER, 0);
  lv_obj_clear_flag(scrViewer, LV_OBJ_FLAG_SCROLLABLE);

  viewerCanvas = imagesCreateCanvas(scrViewer);
  lv_obj_add_flag(viewerCanvas, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t* top = lv_obj_create(scrViewer);
  lv_obj_set_pos(top, 0, 0);
  lv_obj_set_size(top, 480, 44);
  lv_obj_set_style_bg_color(top, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(top, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(top, 0, 0);
  lv_obj_set_style_radius(top, 0, 0);
  lv_obj_set_style_pad_all(top, 0, 0);
  lv_obj_clear_flag(top, LV_OBJ_FLAG_SCROLLABLE);
  viewerTop = top;
  mkButton(top, LV_SYMBOL_LEFT, 0, 0, 44, 44, cbBackViewer, nullptr);
  viewerName = mkLabel(top, "Sin imagenes", &lv_font_montserrat_16, 0xE5E7EB, 52, 8, 410, 28);

  lv_obj_t* bot = lv_obj_create(scrViewer);
  lv_obj_set_pos(bot, 0, 424);
  lv_obj_set_size(bot, 480, 56);
  lv_obj_set_style_bg_color(bot, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bot, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(bot, 0, 0);
  lv_obj_set_style_radius(bot, 0, 0);
  lv_obj_set_style_pad_all(bot, 0, 0);
  lv_obj_clear_flag(bot, LV_OBJ_FLAG_SCROLLABLE);
  viewerBot = bot;
  mkButton(bot, LV_SYMBOL_LEFT, 10, 8, 56, 40, cbPrev, nullptr);
  viewerPlay = mkButton(bot, LV_SYMBOL_PAUSE, 74, 8, 64, 40, cbPlay, nullptr, true);
  mkButton(bot, LV_SYMBOL_RIGHT, 146, 8, 56, 40, cbNext, nullptr);
  viewerIndex = mkLabel(bot, "0/0", &lv_font_montserrat_16, 0xE5E7EB, 214, 12, 60, 26, LV_TEXT_ALIGN_CENTER);
  viewerInfo = mkLabel(bot, "", &lv_font_montserrat_14, 0x94A3B8, 280, 14, 190, 24, LV_TEXT_ALIGN_RIGHT);

  imagesAttachViewer(viewerCanvas, viewerName, viewerInfo);
  lv_obj_add_event_cb(viewerCanvas, cbViewerTap, LV_EVENT_CLICKED, nullptr);
}

static void showViewerControls() {
  if (viewerTop) lv_obj_clear_flag(viewerTop, LV_OBJ_FLAG_HIDDEN);
  if (viewerBot) lv_obj_clear_flag(viewerBot, LV_OBJ_FLAG_HIDDEN);
  imagesSetChromeVisible(true);
  viewerControlsVisible = true;
  viewerControlsAt = millis();
}

static void hideViewerControls() {
  if (viewerTop) lv_obj_add_flag(viewerTop, LV_OBJ_FLAG_HIDDEN);
  if (viewerBot) lv_obj_add_flag(viewerBot, LV_OBJ_FLAG_HIDDEN);
  imagesSetChromeVisible(false);
  viewerControlsVisible = false;
}

static void cbViewerTap(lv_event_t*) {
  if (s_autoViewer) {
    s_autoViewer = false;
    s_screenAt = millis();
    showViewerControls();
    uiToast("Rotacion en pausa");
  } else if (viewerControlsVisible) {
    hideViewerControls();
  } else {
    showViewerControls();
  }
}

/* ---------------- build wifi screen ---------------- */

static void wifiUpdateStatus() {
  if (!wifiStatus) return;

  if (s_wifiUiState == WIFI_UI_CONNECTING) {
    wifiSetStatus((String("Conectando a ") + s_wifiPendingSsid + "...").c_str(), C_YELLOW);
    return;
  }

  if (s_wifiUiState == WIFI_UI_SUCCESS) {
    if (!g_wifi.connected) {
      s_wifiUiState = WIFI_UI_IDLE;
      wifiSetConnectBtn("Conectar", false);
      if (wifiSuccess) lv_obj_add_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
      wifiShowKeyboard();
    } else {
      wifiSetStatus((String("WiFi: ") + wifiSavedSsid() + "  IP " + g_wifi.ip +
                     "\nAP: " + wifiApSsid() + "   http://192.168.4.1").c_str(),
                    C_GREEN);
      return;
    }
  }

  if (s_wifiUiState == WIFI_UI_ERROR) {
    wifiSetStatus("No se pudo conectar.\nRevisa la contrasena.", C_RED);
    return;
  }

  if (g_wifi.connected) {
    wifiSetStatus((String("WiFi: ") + wifiSavedSsid() + "  IP " + g_wifi.ip +
                   "\nAP: " + wifiApSsid() + "   http://192.168.4.1").c_str(),
                  C_GREEN);
  } else {
    wifiSetStatus((String("WiFi: sin conectar  IP 0.0.0.0\nAP: ") + wifiApSsid() +
                   "   http://192.168.4.1").c_str(),
                  C_MUTED);
  }
}

static void wifiConnectTick() {
  if (s_wifiUiState != WIFI_UI_CONNECTING) return;

  if (g_wifi.connected && wifiConnectedSsid() == s_wifiPendingSsid) {
    s_wifiUiState = WIFI_UI_SUCCESS;
    wifiSetConnectBtn("Conectado", true);
    wifiShowSuccess();
    wifiUpdateStatus();
    s_statusHoldUntil = 0;
    return;
  }

  if (millis() - s_wifiConnectAt >= 20000UL) {
    s_wifiUiState = WIFI_UI_ERROR;
    wifiSetConnectBtn("Conectar", false);
    if (wifiPass) lv_textarea_set_cursor_pos(wifiPass, LV_TEXTAREA_CURSOR_LAST);
    wifiShowKeyboard();
    wifiUpdateStatus();
    s_statusHoldUntil = 0;
  }
}

static void wifiListFill(int n) {
  if (!wifiList) return;
  lv_obj_clean(wifiList);
  s_scanCount = 0;
  for (int i = 0; i < n && s_scanCount < 16; i++) {
    String ssid = wifiScanCachedSSID(i);
    if (ssid.length() == 0) continue;
    s_scanSsid[s_scanCount] = ssid;
    int idx = s_scanCount++;
    lv_obj_t* b = lv_btn_create(wifiList);
    lv_obj_set_size(b, 440, 34);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(C_PANEL), 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_border_color(b, lv_color_hex(C_LINE), 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_add_event_cb(b, cbWifiNet, LV_EVENT_CLICKED, (void*)(intptr_t)idx);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text_fmt(l, "%s   %d dBm", ssid.c_str(), (int)wifiScanCachedRSSI(i));
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(C_TEXT), 0);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 12, 0);
  }
}

/* El escaneo lo gestiona wifi_manager en segundo plano (wifiLoop). Antes era
   bloqueante y, si habia un intento de conexion STA en curso, el driver
   devolvia error y la lista quedaba vacia. */
static void wifiStartScan(bool force) {
  if (!wifiList || s_scanPolling) return;
  lv_obj_clean(wifiList);
  s_scanCount = 0;
  if (!force && wifiScanCacheFresh(15000)) {
    wifiListFill(wifiScanCachedCount());
    wifiSetStatus((String(s_scanCount) + " redes encontradas. Toca una y escribe la clave.").c_str(), C_MUTED);
    s_statusHoldUntil = millis() + 4000;
    return;
  }
  wifiSetStatus("Buscando redes...", C_MUTED);
  if (wifiScanState() == MP_WIFI_SCAN_RUNNING) {
    // Ya hay un escaneo en curso (por ejemplo, abierto desde la web).
    s_scanPolling = true;
  } else if (wifiScanStart()) {
    s_scanPolling = true;
  } else {
    wifiSetStatus("No se pudo buscar. Pulsa Buscar de nuevo.", C_RED);
  }
}

static void wifiScanTick() {
  if (!s_scanPolling) return;
  int st = wifiScanState();
  if (st == MP_WIFI_SCAN_RUNNING) return;
  s_scanPolling = false;
  if (st != MP_WIFI_SCAN_DONE) {
    wifiSetStatus("Error al buscar redes. Pulsa Buscar.", C_RED);
    s_statusHoldUntil = millis() + 4000;
    return;
  }
  wifiListFill(wifiScanCachedCount());
  if (s_scanCount == 0) {
    wifiSetStatus("No se encontraron redes. Pulsa Buscar.", C_MUTED);
  } else {
    wifiSetStatus((String(s_scanCount) + " redes encontradas. Toca una y escribe la clave.").c_str(), C_MUTED);
  }
  s_statusHoldUntil = millis() + 4000;
}

static void cbWifiScan(lv_event_t*) { wifiStartScan(true); }

static void buildWifiScreen() {
  scrWifi = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scrWifi, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(scrWifi, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(scrWifi, 0, 0);
  lv_obj_set_scrollbar_mode(scrWifi, LV_SCROLLBAR_MODE_OFF);
  lv_obj_clear_flag(scrWifi, LV_OBJ_FLAG_SCROLLABLE);
  mkLabel(scrWifi, "Configurar WiFi", &lv_font_montserrat_20, C_TEXT, 16, 8, 300, 28);
  mkButton(scrWifi, "Cerrar", 392, 8, 72, 32, cbWifiClose, nullptr);

  wifiStatus = mkLabel(scrWifi, "", &lv_font_montserrat_14, C_MUTED, 16, 46, 448, 38);
  mkLabel(scrWifi, "Redes", &lv_font_montserrat_16, C_TEXT, 16, 88, 200, 22);
  mkButton(scrWifi, "Buscar", 364, 84, 100, 30, cbWifiScan, nullptr);

  wifiList = lv_obj_create(scrWifi);
  lv_obj_set_pos(wifiList, 16, 120);
  lv_obj_set_size(wifiList, 448, 104);
  lv_obj_set_style_bg_opa(wifiList, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(wifiList, 0, 0);
  lv_obj_set_style_pad_all(wifiList, 0, 0);
  lv_obj_set_style_pad_row(wifiList, 4, 0);
  lv_obj_set_flex_flow(wifiList, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(wifiList, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(wifiList, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(wifiList, LV_SCROLLBAR_MODE_AUTO);

  wifiSelected = mkLabel(scrWifi, "Red: --", &lv_font_montserrat_14, C_MUTED, 16, 230, 300, 20);
  lv_label_set_long_mode(wifiSelected, LV_LABEL_LONG_DOT);
  mkButton(scrWifi, "Olvidar red", 324, 226, 140, 26, cbWifiForget, nullptr);
  wifiPass = lv_textarea_create(scrWifi);
  lv_obj_set_pos(wifiPass, 16, 254);
  lv_obj_set_size(wifiPass, 300, 36);
  lv_textarea_set_one_line(wifiPass, true);
  lv_textarea_set_password_mode(wifiPass, true);
  lv_textarea_set_placeholder_text(wifiPass, "Contrasena");
  lv_obj_set_style_bg_color(wifiPass, lv_color_hex(C_PANEL2), 0);
  lv_obj_set_style_text_color(wifiPass, lv_color_hex(C_TEXT), 0);
  lv_obj_set_style_border_color(wifiPass, lv_color_hex(C_LINE), 0);
  lv_obj_set_style_border_width(wifiPass, 1, 0);
  lv_obj_set_style_radius(wifiPass, 8, 0);
  lv_obj_set_style_text_font(wifiPass, &lv_font_montserrat_16, 0);
  lv_obj_add_event_cb(wifiPass, cbWifiPass, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(wifiPass, cbWifiPass, LV_EVENT_FOCUSED, nullptr);

  wifiConnectBtn = mkButton(scrWifi, "Conectar", 324, 254, 140, 36, cbWifiConnect, nullptr, true);

  wifiKb = lv_keyboard_create(scrWifi);
  lv_obj_set_size(wifiKb, 480, 180);
  lv_obj_align(wifiKb, LV_ALIGN_TOP_LEFT, 0, 300);
  lv_keyboard_set_textarea(wifiKb, wifiPass);
  lv_obj_set_style_bg_color(wifiKb, lv_color_hex(C_PANEL), 0);
  lv_obj_set_style_bg_opa(wifiKb, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(wifiKb, 0, 0);
  lv_obj_set_style_pad_all(wifiKb, 4, 0);
  lv_obj_set_style_bg_color(wifiKb, lv_color_hex(C_PANEL2), LV_PART_ITEMS);
  lv_obj_set_style_text_color(wifiKb, lv_color_hex(C_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_border_color(wifiKb, lv_color_hex(C_LINE), LV_PART_ITEMS);
  lv_obj_set_style_border_width(wifiKb, 1, LV_PART_ITEMS);
  lv_obj_set_style_radius(wifiKb, 6, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(wifiKb, lv_color_hex(C_ACCENT), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_text_color(wifiKb, lv_color_hex(0x06222A), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(wifiKb, cbWifiKbCancel, LV_EVENT_CANCEL, nullptr);
  lv_obj_add_event_cb(wifiKb, cbWifiKbReady, LV_EVENT_READY, nullptr);

  // Panel de exito: ocupa el sitio del teclado cuando la conexion termina.
  wifiSuccess = mkPanel(scrWifi, 16, 300, 448, 164, C_PANEL, 14);
  lv_obj_set_style_border_color(wifiSuccess, lv_color_hex(C_GREEN), 0);
  lv_obj_add_flag(wifiSuccess, LV_OBJ_FLAG_HIDDEN);
  mkLabel(wifiSuccess, LV_SYMBOL_OK, &lv_font_montserrat_48, C_GREEN, 0, 10, 448, 52, LV_TEXT_ALIGN_CENTER);
  mkLabel(wifiSuccess, "WiFi conectado", &lv_font_montserrat_20, C_GREEN, 0, 62, 448, 26, LV_TEXT_ALIGN_CENTER);
  wifiSuccessDetail = mkLabel(wifiSuccess, "", &lv_font_montserrat_16, C_TEXT, 0, 92, 448, 44, LV_TEXT_ALIGN_CENTER);
  mkLabel(wifiSuccess, "Toca la contrasena para cambiar de red", &lv_font_montserrat_12, C_MUTED, 0, 140, 448, 18, LV_TEXT_ALIGN_CENTER);

  wifiShowKeyboard();
}

/* ---------------- updates ---------------- */
static void updateWifiBars();

static void updateClock() {
  time_t now = std::time(nullptr);
  int32_t off = DEF_UTC_OFFSET;
  weatherLock();
  if (g_weather.valid) off = g_weather.utcOffset;
  else { configLock(); off = g_cfg.utcOffset; configUnlock(); }
  weatherUnlock();
  if (now > 1600000000 && timeLabel) {
    time_t local = now + off;
    struct tm* tp = std::gmtime(&local);
    if (tp) {
      struct tm tm = *tp;
      char b[8];
      std::strftime(b, sizeof(b), "%H:%M", &tm);
      lv_label_set_text(timeLabel, b);
    }
  }
  updateWifiBars();
}

static void updateWifiBars() {
  int level = 0;
  if (g_wifi.connected) {
    int rssi = g_wifi.rssi;
    if (rssi >= -55) level = 4;
    else if (rssi >= -65) level = 3;
    else if (rssi >= -75) level = 2;
    else if (rssi >= -85) level = 1;
    if (level == 0) level = 1;
  }
  uint32_t color = level >= 3 ? C_GREEN : (level == 2 ? C_YELLOW : C_RED);
  if (wifiArc) {
    lv_obj_set_style_text_color(wifiArc, lv_color_hex(g_wifi.connected ? C_MUTED : C_RED), 0);
  }
  for (int i = 0; i < 4; i++) {
    if (!wifiBars[i]) continue;
    bool on = i < level;
    lv_obj_set_style_bg_color(wifiBars[i], lv_color_hex(on ? color : C_LINE), 0);
    lv_obj_set_style_bg_opa(wifiBars[i], on ? LV_OPA_COVER : LV_OPA_30, 0);
  }
}

static void updateWeather() {
  WeatherData w;
  weatherLock();
  w = g_weather;
  weatherUnlock();
  if (w.epoch == 0) {
    time_t now = std::time(nullptr);
    if (now > 1600000000) w.epoch = now;
  }

  if (!w.valid) {
    if (wxCity) lv_label_set_text(wxCity, mpRemoveAccents(w.city).c_str());
    if (wxTemp) lv_label_set_text(wxTemp, "--");
    if (wxDesc) lv_label_set_text(wxDesc, w.error ? "Error de red" : "Esperando datos");
    if (wxFeels) lv_label_set_text(wxFeels, "Sensacion --");
    if (wxHum) lv_label_set_text(wxHum, "--");
    if (wxWind) lv_label_set_text(wxWind, "--");
    if (wxUpdated) lv_label_set_text(wxUpdated, "");
    if (wxIcon) buildWeatherIcon(wxIcon, WI_CLOUD, 104);
    return;
  }

  String city = mpRemoveAccents(w.city);
  if (wxCity) lv_label_set_text(wxCity, city.c_str());
  char buf[40];
  if (wxTemp) {
    snprintf(buf, sizeof(buf), "%.0f\xC2\xB0", w.temp);
    lv_label_set_text(wxTemp, buf);
  }
  if (wxDesc) lv_label_set_text(wxDesc, weatherDesc(w.code));
  if (wxFeels) {
    snprintf(buf, sizeof(buf), "Sensacion %.0f\xC2\xB0", w.feels);
    lv_label_set_text(wxFeels, buf);
  }
  if (wxHum) lv_label_set_text_fmt(wxHum, "%d %%", w.humidity);
  if (wxWind) {
    snprintf(buf, sizeof(buf), "%.0f km/h", w.wind);
    lv_label_set_text(wxWind, buf);
  }
  if (wxUpdated) {
    String t = mpTimeHM(w.epoch, w.utcOffset);
    lv_label_set_text_fmt(wxUpdated, "Actualizado %s", t.c_str());
  }
  if (wxIcon) buildWeatherIcon(wxIcon, weatherIcon(w.code, w.isDay != 0), 104);

  for (int i = 0; i < 3; i++) {
    if (i < w.dayCount) {
      if (wxDayName[i]) lv_label_set_text(wxDayName[i], mpDayName(w.days[i].date).c_str());
      if (wxDayIcon[i]) buildWeatherIcon(wxDayIcon[i], weatherIcon(w.days[i].code, true), 48);
      if (wxDayTemp[i]) {
        snprintf(buf, sizeof(buf), "%.0f\xC2\xB0 / %.0f\xC2\xB0", w.days[i].tmax, w.days[i].tmin);
        lv_label_set_text(wxDayTemp[i], buf);
      }
      if (wxDayDesc[i]) lv_label_set_text(wxDayDesc[i], weatherDesc(w.days[i].code));
    } else {
      if (wxDayName[i]) lv_label_set_text(wxDayName[i], "--");
      if (wxDayTemp[i]) lv_label_set_text(wxDayTemp[i], "--/--");
      if (wxDayDesc[i]) lv_label_set_text(wxDayDesc[i], "");
      if (wxDayIcon[i]) lv_obj_clean(wxDayIcon[i]);
    }
  }
}

static void updateCrypto() {
  CoinData coins[MAX_COINS];
  int n = 0;
  bool valid = false, error = false;
  uint32_t updated = 0;
  String currency;
  int32_t off = DEF_UTC_OFFSET;
  cryptoLock();
  n = g_coinCount;
  valid = g_cryptoValid;
  error = g_cryptoError;
  updated = g_cryptoUpdated;
  for (int i = 0; i < MAX_COINS; i++) coins[i] = g_coins[i];
  cryptoUnlock();
  if (updated == 0) {
    time_t now = std::time(nullptr);
    if (now > 1600000000) updated = (uint32_t)now;
  }
  configLock();
  currency = g_cfg.currency;
  off = g_cfg.utcOffset;
  configUnlock();

  if (!coinBox || !coinSingle) return;
  lv_obj_clean(coinBox);

  if (n == 0 || !valid) {
    lv_obj_add_flag(coinSingle, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(coinBox, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t* l = mkLabel(coinBox, error ? "Error de red. Reintentando..." : "Esperando datos...",
                          &lv_font_montserrat_16, C_MUTED, 8, 8, 430, 24);
    (void)l;
    if (coinUpdated) lv_label_set_text(coinUpdated, error ? "Error de red" : "Esperando datos...");
    return;
  }

  if (s_detailIndex >= n) s_detailIndex = -1;
  if (n == 1 || (s_detailIndex >= 0 && s_detailIndex < n)) {
    lv_obj_add_flag(coinBox, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(coinSingle, LV_OBJ_FLAG_HIDDEN);
    if (coinBackBtn) {
      if (n > 1) lv_obj_clear_flag(coinBackBtn, LV_OBJ_FLAG_HIDDEN);
      else lv_obj_add_flag(coinBackBtn, LV_OBJ_FLAG_HIDDEN);
    }
    int idx = (n == 1) ? 0 : s_detailIndex;
    CoinData& c = coins[idx];
    lv_label_set_text(coinSingleSym, c.symbol.c_str());
    lv_label_set_text(coinSingleName, c.name.c_str());
    lv_label_set_text(coinSinglePrice, mpFormatMoney(c.price, currency).c_str());
    String ch = mpFormatChange(c.change);
    if (c.change >= 0) ch = String(LV_SYMBOL_UP) + " " + ch;
    else ch = String(LV_SYMBOL_DOWN) + " " + ch;
    lv_label_set_text(coinSingleChange, ch.c_str());
    lv_obj_set_style_text_color(coinSingleChange, lv_color_hex(c.change >= 0 ? C_GREEN : C_RED), 0);

    for (int i = 0; i < 4; i++) {
      bool on = (i == s_histRange);
      lv_obj_set_style_bg_color(coinRangeBtn[i], lv_color_hex(on ? C_ACCENT : C_PANEL2), 0);
      lv_obj_set_style_bg_opa(coinRangeBtn[i], LV_OPA_COVER, 0);
      lv_obj_t* l = lv_obj_get_child(coinRangeBtn[i], 0);
      if (l) lv_obj_set_style_text_color(l, lv_color_hex(on ? 0x04222A : C_MUTED), 0);
    }

    CoinHistory h;
    cryptoHistoryGet(h);
    bool matches = h.valid && h.id == c.id && h.range == s_histRange;
    uint32_t retryMs = h.error ? 30000 : 4000;
    if (s_curTab == 1 && !matches && !h.loading && millis() - s_histRequestAt > retryMs) {
      cryptoHistoryRequest(c.id, s_histRange);
      s_histRequestAt = millis();
      cryptoHistoryGet(h);
    }

    if (matches && h.count > 1 && s_chartBuf) {
      if (coinCanvas) lv_obj_clear_flag(coinCanvas, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(coinChartMsg, LV_OBJ_FLAG_HIDDEN);
      drawHistoryChart(h);
      uint32_t lineColor = h.change >= 0 ? C_GREEN : C_RED;
      String hc = mpFormatChange(h.change);
      if (h.change >= 0) hc = String(LV_SYMBOL_UP) + " " + hc;
      else hc = String(LV_SYMBOL_DOWN) + " " + hc;
      lv_label_set_text(coinSingleChange, hc.c_str());
      lv_obj_set_style_text_color(coinSingleChange, lv_color_hex(lineColor), 0);
      lv_label_set_text_fmt(coinStatMax, "Max %s", mpFormatMoney(h.max, currency).c_str());
      lv_label_set_text_fmt(coinStatMin, "Min %s", mpFormatMoney(h.min, currency).c_str());
      lv_label_set_text_fmt(coinStatChg, "Cambio %s", mpFormatChange(h.change).c_str());
      lv_obj_set_style_text_color(coinStatChg, lv_color_hex(lineColor), 0);
    } else {
      if (coinCanvas) lv_obj_add_flag(coinCanvas, LV_OBJ_FLAG_HIDDEN);
      if (coinAxisMax) lv_obj_add_flag(coinAxisMax, LV_OBJ_FLAG_HIDDEN);
      if (coinAxisMid) lv_obj_add_flag(coinAxisMid, LV_OBJ_FLAG_HIDDEN);
      if (coinAxisMin) lv_obj_add_flag(coinAxisMin, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(coinChartMsg, LV_OBJ_FLAG_HIDDEN);
      const char* msg = h.error ? "Sin historico" : "Cargando historico...";
      if (!s_chartBuf) msg = "Sin memoria para la grafica";
      else if (h.error && h.errorText == "HTTP -1") msg = "Sin conexion con CoinGecko";
      else if (h.error && h.errorText.indexOf("429") >= 0) msg = "Limite CoinGecko";
      lv_label_set_text(coinChartMsg, msg);
    }

    if (coinUpdated) {
      String t = mpTimeHM(updated, off);
      lv_label_set_text_fmt(coinUpdated, "Actualizado %s  |  %d %s", t.c_str(), n,
                            n == 1 ? "moneda" : "monedas");
    }
    return;
  }

  lv_obj_add_flag(coinSingle, LV_OBJ_FLAG_HIDDEN);
  if (coinBackBtn) lv_obj_add_flag(coinBackBtn, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(coinBox, LV_OBJ_FLAG_HIDDEN);
  for (int i = 0; i < n; i++) {
    if (!coins[i].valid) continue;
    lv_obj_t* row = mkPanel(coinBox, 0, 0, 440, 72, C_PANEL, 12);
    lv_obj_set_width(row, 440);
    lv_obj_set_height(row, 72);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, cbCoinDetail, LV_EVENT_CLICKED, (void*)(intptr_t)i);

    lv_obj_t* sym = mkLabel(row, coins[i].symbol.c_str(), &lv_font_montserrat_20, C_ACCENT, 12, 6, 120, 26);
    (void)sym;
    mkLabel(row, coins[i].name.c_str(), &lv_font_montserrat_14, C_MUTED, 12, 36, 180, 20);
    lv_obj_t* price = mkLabel(row, "", &lv_font_montserrat_20, C_TEXT, 150, 6, 278, 26, LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(price, mpFormatMoney(coins[i].price, currency).c_str());
    lv_obj_t* chg = mkLabel(row, "", &lv_font_montserrat_16,
                            coins[i].change >= 0 ? C_GREEN : C_RED, 150, 36, 278, 22, LV_TEXT_ALIGN_RIGHT);
    String cs = mpFormatChange(coins[i].change);
    if (coins[i].change >= 0) cs = String(LV_SYMBOL_UP) + " " + cs;
    else cs = String(LV_SYMBOL_DOWN) + " " + cs;
    lv_label_set_text(chg, cs.c_str());
  }

  if (coinUpdated) {
    String t = mpTimeHM(updated, off);
    lv_label_set_text_fmt(coinUpdated, "Actualizado %s  |  %d monedas", t.c_str(), n);
  }
}

void uiSetTheme(bool light) {
  configLock();
  g_cfg.lightTheme = light;
  configUnlock();
  configSave();
  if (light == s_lightTheme) {
    updateSettings();
    return;
  }

  s_lightTheme = light;
  paletteApply();
  themeApplyObj(scrMain);
  themeApplyObj(scrWifi);
  if (scrMain) lv_obj_set_style_bg_color(scrMain, lv_color_hex(C_BG), 0);
  if (scrWifi) lv_obj_set_style_bg_color(scrWifi, lv_color_hex(C_BG), 0);
  dockSetActive(s_curTab);
  updateWeather();
  updateCrypto();
  updateSettings();
  updateClock();
  uiToast(s_lightTheme ? "Tema claro" : "Tema oscuro");
}

static void cbTheme(lv_event_t*) {
  uiSetTheme(!s_lightTheme);
}

void uiImagesChanged() {
  int n = imagesCount();
  if (imgCount) lv_label_set_text_fmt(imgCount, "%d imagenes", n);
  if (imgList) {
    lv_obj_clean(imgList);
    if (n == 0) {
      mkLabel(imgList, "Sin imagenes. Sube JPG/PNG/GIF desde la web.", &lv_font_montserrat_16,
              C_MUTED, 8, 8, 430, 24);
    } else {
      for (int i = 0; i < n; i++) {
        ImageItem it = imagesGet(i);
        lv_obj_t* b = lv_btn_create(imgList);
        lv_obj_set_size(b, 440, 36);
        lv_obj_set_style_radius(b, 8, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(C_PANEL), 0);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(C_LINE), 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_add_event_cb(b, cbImageOpen, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_t* ln = lv_label_create(b);
        lv_label_set_text(ln, it.name.c_str());
        lv_obj_set_size(ln, 300, 20);
        lv_label_set_long_mode(ln, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(ln, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(ln, lv_color_hex(C_TEXT), 0);
        lv_obj_align(ln, LV_ALIGN_LEFT_MID, 12, 0);

        lv_obj_t* ls = lv_label_create(b);
        lv_label_set_text(ls, mpHumanBytes(it.size).c_str());
        lv_obj_set_size(ls, 90, 20);
        lv_obj_set_style_text_align(ls, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_text_font(ls, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(ls, lv_color_hex(C_MUTED), 0);
        lv_obj_align(ls, LV_ALIGN_RIGHT_MID, -12, 0);
      }
    }
  }
  if (uiViewerActive()) {
    if (n == 0) uiCloseViewer();
    else {
      if (imagesCurrent() >= n) imagesShow(n - 1);
      if (viewerIndex) lv_label_set_text_fmt(viewerIndex, "%d/%d", imagesCurrent() + 1, n);
    }
  }
}

void uiOpenViewer(int index) {
  if (imagesCount() == 0) { uiToast("No hay imagenes"); return; }
  s_autoViewer = false;
  bool already = (lv_scr_act() == scrViewer);
  if (already) {
    lv_scr_load(scrMain);
    lv_refr_now(NULL);
  }
  imagesSetActive(true);
  imagesSetChromeVisible(true);
  imagesShow(index);
  if (viewerIndex) lv_label_set_text_fmt(viewerIndex, "%d/%d", imagesCurrent() + 1, imagesCount());
  if (viewerPlay) {
    lv_obj_t* l = lv_obj_get_child(viewerPlay, 0);
    if (l) lv_label_set_text(l, imagesIsPlaying() ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
  }
  showViewerControls();
  lv_scr_load_anim(scrViewer, LV_SCR_LOAD_ANIM_MOVE_LEFT, 200, 0, false);
}

void uiCloseViewer() {
  bool wasAuto = s_autoViewer;
  int n = imagesCount();
  if (n > 0) s_nextImage = (imagesCurrent() + 1) % n;
  s_autoViewer = false;
  imagesSetChromeVisible(true);
  imagesSetActive(false);
  imagesClose();
  showViewerControls();
  if (!wasAuto) s_screenAt = millis();
  if (scrMain) lv_scr_load_anim(scrMain, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false);
}

bool uiViewerActive() { return scrViewer && lv_scr_act() == scrViewer; }

void uiShowWifi() {
  if (!scrWifi) return;
  imagesSetActive(false);
  imagesClose();
  lv_scr_load(scrWifi);
  lv_refr_now(NULL);
  wifiStartScan(false);
  wifiUpdateStatus();
  if (s_wifiUiState == WIFI_UI_SUCCESS && g_wifi.connected) {
    wifiShowSuccess();
  } else {
    wifiShowKeyboard();
  }
}

static void showPage(int n, bool fromRotation) {
  if (!scrMain) return;
  if (uiViewerActive()) uiCloseViewer();
  imagesSetActive(false);
  imagesClose();
  lv_scr_load(scrMain);
  if (n < 0) n = 0;
  if (n > 4) n = 4;
  if (n != 1) s_detailIndex = -1;
  s_curTab = n;
  aiMonitorSetActive(n == 3);
  lv_obj_t* pages[5] = {pageWeather, pageCrypto, pageImages, pageAi, pageSettings};
  for (int i = 0; i < 5; i++) {
    if (!pages[i]) continue;
    if (i == n) lv_obj_clear_flag(pages[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(pages[i], LV_OBJ_FLAG_HIDDEN);
  }
  dockSetActive(n);
  if (n == 2 && fromRotation && imagesCount() > 0) {
    int idx = s_nextImage % imagesCount();
    s_autoViewer = true;
    uiOpenViewer(idx);
    s_autoViewer = true;
    hideViewerControls();
    imagesSetActive(true);
  } else {
    s_autoViewer = false;
  }
  if (!fromRotation) s_screenAt = millis();
  if (n == 1) updateCrypto();
  if (n == 4) updateSettings();
  if (n == 3) {
    if (!s_aiBuilt) {
      buildAiTab(pageAi);
      s_aiBuilt = true;
    }
    aiMonitorForceRefresh();
    updateAiPage();
    aiPinRefresh();
  } else if (s_aiBuilt) {
    if (pageAi) lv_obj_clean(pageAi);
    aiResetObjects();
    s_aiUnlocked = false;
    s_aiPinBuf = "";
    aiMonitorClearDetail();
    aiMonitorClearSessions();
  }
}

void uiShowTab(int n) { showPage(n, false); }

void uiSetCryptoRange(int r) {
  if (r < 0) r = 0;
  if (r > 3) r = 3;
  s_histRange = r;
  s_histRequestAt = 0;
  updateCrypto();
}

void uiToast(const char* msg) {
  if (!toast) {
    toast = lv_label_create(lv_layer_top());
    lv_obj_set_style_bg_color(toast, lv_color_hex(C_PANEL2), 0);
    lv_obj_set_style_bg_opa(toast, LV_OPA_90, 0);
    lv_obj_set_style_text_color(toast, lv_color_hex(C_TEXT), 0);
    lv_obj_set_style_text_font(toast, &lv_font_montserrat_16, 0);
    lv_obj_set_style_pad_all(toast, 10, 0);
    lv_obj_set_style_radius(toast, 10, 0);
    lv_obj_set_style_border_width(toast, 1, 0);
    lv_obj_set_style_border_color(toast, lv_color_hex(C_ACCENT), 0);
    lv_obj_align(toast, LV_ALIGN_BOTTOM_MID, 0, -64);
  }
  lv_label_set_text(toast, msg);
  lv_obj_clear_flag(toast, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(toast);
  toastUntil = millis() + 3000;
}

void uiBegin() {
  configLock();
  s_lightTheme = g_cfg.lightTheme;
  configUnlock();
  paletteApply();
  buildMainScreen();
  buildViewerScreen();
  buildWifiScreen();
  lv_scr_load(scrMain);
  uiImagesChanged();
  updateWeather();
  updateCrypto();
  updateClock();
  updateSettings();
  s_screenAt = millis();
}

String uiDebugInfo() {
  DynamicJsonDocument doc(1024);
  doc["screen"] = "?";
  if (lv_scr_act() == scrMain) doc["screen"] = "main";
  else if (lv_scr_act() == scrWifi) doc["screen"] = "wifi";
  else if (lv_scr_act() == scrViewer) doc["screen"] = "viewer";
  doc["kb_null"] = (wifiKb == nullptr);
  if (wifiKb) {
    doc["kb_parent_wifi"] = (lv_obj_get_parent(wifiKb) == scrWifi);
    doc["kb_x"] = lv_obj_get_x(wifiKb);
    doc["kb_y"] = lv_obj_get_y(wifiKb);
    doc["kb_w"] = lv_obj_get_width(wifiKb);
    doc["kb_h"] = lv_obj_get_height(wifiKb);
    doc["kb_hidden"] = lv_obj_has_flag(wifiKb, LV_OBJ_FLAG_HIDDEN);
    doc["kb_opa"] = (int)lv_obj_get_style_opa(wifiKb, LV_PART_MAIN);
    doc["kb_bg_opa"] = (int)lv_obj_get_style_bg_opa(wifiKb, LV_PART_MAIN);
    doc["kb_children"] = lv_obj_get_child_cnt(wifiKb);
    doc["kb_ta"] = (lv_keyboard_get_textarea(wifiKb) == wifiPass);
    doc["kb_scr_w"] = (scrWifi ? lv_obj_get_width(scrWifi) : 0);
    doc["kb_scr_h"] = (scrWifi ? lv_obj_get_height(scrWifi) : 0);
  }
  doc["crypto_tab"] = s_curTab;
  doc["crypto_range"] = s_histRange;
  doc["crypto_detail"] = s_detailIndex;
  lv_mem_monitor_t mon;
  lv_mem_monitor(&mon);
  doc["lv_mem_free"] = mon.free_size;
  doc["lv_mem_biggest"] = mon.free_biggest_size;
  doc["lv_mem_used_pct"] = mon.used_pct;
  doc["lv_mem_frag_pct"] = mon.frag_pct;
  String out;
  serializeJson(doc, out);
  return out;
}

void uiLoop() {
  imagesLoop();

  static uint32_t lastSec = 0;
  if (millis() - lastSec >= 1000) {
    lastSec = millis();
    updateClock();
    if (uiViewerActive()) {
      int n = imagesCount();
      if (viewerIndex) lv_label_set_text_fmt(viewerIndex, "%d/%d", imagesCurrent() + 1, n);
      if (viewerPlay) {
        lv_obj_t* l = lv_obj_get_child(viewerPlay, 0);
        if (l) lv_label_set_text(l, imagesIsPlaying() ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
      }
    }
  }

  static uint32_t lastSettings = 0;
  if (s_curTab == 4 && millis() - lastSettings >= 2000) {
    lastSettings = millis();
    updateSettings();
  }

  if (uiViewerActive() && viewerControlsVisible && millis() - viewerControlsAt >= 2500) {
    hideViewerControls();
  }

  static uint32_t lastRot = 0;
  if (millis() - lastRot >= 1000) {
    lastRot = millis();
    uint16_t screenSec;
    configLock();
    screenSec = g_cfg.screenSec;
    configUnlock();
    bool wifiScreen = (lv_scr_act() == scrWifi);
    bool manualViewer = uiViewerActive() && !s_autoViewer;
    bool cryptoDetail = (s_curTab == 1 && s_detailIndex >= 0);
    if (screenSec > 0 && !wifiScreen && !manualViewer && !cryptoDetail && s_curTab < 3) {
      if (millis() - s_screenAt >= (uint32_t)screenSec * 1000UL) {
        s_screenAt = millis();
        if (s_curTab == 2) showPage(0, true);
        else showPage(s_curTab + 1, true);
      }
    }
  }

  if (g_weatherDirty) { g_weatherDirty = false; updateWeather(); }
  if (g_cryptoDirty)  { g_cryptoDirty = false; updateCrypto(); }
  if (g_historyDirty) { g_historyDirty = false; updateCrypto(); }

  static bool ntpReady = false;
  if (!ntpReady && std::time(nullptr) > 1600000000) {
    ntpReady = true;
    g_weatherDirty = true;
    g_cryptoDirty = true;
  }

  if (scrWifi && lv_scr_act() == scrWifi) {
    wifiScanTick();
    static uint32_t lastWifiTick = 0;
    if (millis() - lastWifiTick >= 500) {
      lastWifiTick = millis();
      wifiConnectTick();
    }
    static uint32_t lastWifiStatus = 0;
    if (!s_scanPolling && millis() >= s_statusHoldUntil && millis() - lastWifiStatus >= 1000) {
      lastWifiStatus = millis();
      wifiUpdateStatus();
    }
  }

  static uint32_t lastAi = 0;
  if (millis() - lastAi >= 500) {
    lastAi = millis();
    uint32_t version = aiMonitorVersion();
    if (version != s_aiVersion) {
      s_aiVersion = version;
      aiMonitorCopy(s_ai);
      updateAiPage();
      uiSetAiBadge(s_ai.pendingCount > 0);
      if (s_ai.pendingCount > 0 && s_aiPendingSeen == 0 && s_curTab != 3 &&
          s_ai.configured && s_ai.online) {
        uiToast("IA: solicitud pendiente");
      }
      s_aiPendingSeen = s_ai.pendingCount;
    }
  }

  if (s_aiKbRemove && aiKb && aiKbModal && lv_obj_has_flag(aiKbModal, LV_OBJ_FLAG_HIDDEN)) {
    lv_obj_del(aiKb);
    aiKb = nullptr;
    s_aiKbRemove = false;
  }

  if (toast && toastUntil && millis() > toastUntil) {
    lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);
    toastUntil = 0;
  }
}
