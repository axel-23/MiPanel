#include <Arduino.h>
#include <LittleFS.h>
#include <Wire.h>
#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include <Touch_GT911.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "app_config.h"
#include "wifi_manager.h"
#include "net_weather.h"
#include "net_crypto.h"
#include "net_tls.h"
#include "images.h"
#include "ai_monitor.h"
#include "ui.h"
#include "webui.h"
#include "screenshot.h"
#include "display.h"
#include "util.h"

/* ---------------- display ---------------- */
#define GFX_BL_PIN 38
#define BL_LEDC_CH 7
#define BL_LEDC_FREQ 600
#define BL_LEDC_RES 8
// Por debajo de este porcentaje el PWM deja de ser fiable en este lote.
// Los demos del fabricante arrancan a 600 Hz con duty 150 (~58 %), que en
// nuestra curva perceptual equivale a ~40 %.
#define BL_PWM_FLOOR 40
Arduino_ESP32RGBPanel* bus = new Arduino_ESP32RGBPanel(
    39 /* CS */, 48 /* SCK */, 47 /* SDA */,
    18 /* DE */, 17 /* VSYNC */, 16 /* HSYNC */, 21 /* PCLK */,
    11 /* R0 */, 12 /* R1 */, 13 /* R2 */, 14 /* R3 */, 0 /* R4 */,
    8 /* G0 */, 20 /* G1 */, 3 /* G2 */, 46 /* G3 */, 9 /* G4 */, 10 /* G5 */,
    4 /* B0 */, 5 /* B1 */, 6 /* B2 */, 7 /* B3 */, 15 /* B4 */);
Arduino_ST7701_RGBPanel* gfx = new Arduino_ST7701_RGBPanel(
    bus, GFX_NOT_DEFINED /* RST */, 0 /* rotation */,
    true /* IPS */, 480 /* width */, 480 /* height */,
    st7701_type1_init_operations, sizeof(st7701_type1_init_operations), true /* BGR */,
    10 /* hsync_front_porch */, 8 /* hsync_pulse_width */, 50 /* hsync_back_porch */,
    10 /* vsync_front_porch */, 8 /* vsync_pulse_width */, 20 /* vsync_back_porch */);

static volatile uint32_t s_frameDone = 0;
static bool IRAM_ATTR onFrameDone(esp_lcd_panel_handle_t, esp_lcd_rgb_panel_event_data_t*, void*) {
  s_frameDone++;
  return false;
}

void displayDrawBitmap(int x, int y, int w, int h, const uint16_t* data) {
  if (gfx && data) gfx->draw16bitRGBBitmap(x, y, (uint16_t*)data, w, h);
}

uint32_t displayFrameCount() { return s_frameDone; }

static uint8_t s_brightness = 100;
static uint8_t s_dimAlpha = 0;
static lv_obj_t* s_dimOverlay = nullptr;

static uint8_t brightnessDuty(uint8_t percent) {
  if (percent == 0) return 0;
  // Curva perceptual: 70 % -> ~81 % de duty; 40 % -> ~58 %, el minimo que
  // mantienen los demos del fabricante a 600 Hz.
  return (uint8_t)(255.0f * powf((float)percent / 100.0f, 0.6f) + 0.5f);
}

void displaySetBrightness(uint8_t percent) {
  if (percent > 100) percent = 100;
  s_brightness = percent;

  uint8_t duty;
  uint8_t alpha;
  if (percent >= BL_PWM_FLOOR) {
    // PWM real: la retroiluminacion acompana al slider.
    duty = brightnessDuty(percent);
    alpha = 0;
  } else {
    // Por debajo del minimo fiable el PWM se queda en el suelo y el resto se
    // atenua con el overlay. Los GIF se atenuan en su volcado directo con LUT.
    duty = brightnessDuty(BL_PWM_FLOOR);
    float t = powf((float)percent / 100.0f, 0.6f);
    float tFloor = powf((float)BL_PWM_FLOOR / 100.0f, 0.6f);
    alpha = (uint8_t)(255.0f * (1.0f - t / tFloor) + 0.5f);
  }

  ledcWrite(BL_LEDC_CH, duty);
  s_dimAlpha = alpha;
  if (s_dimOverlay) {
    lv_obj_set_style_bg_opa(s_dimOverlay, alpha, 0);
    lv_obj_invalidate(s_dimOverlay);
  }
}

void displaySetBacklight(bool on) {
  ledcWrite(BL_LEDC_CH, on ? 255 : 0);
}

uint8_t displayGetBrightness() { return s_brightness; }
uint8_t displayGetDimAlpha() { return s_dimAlpha; }

/* ---------------- touch ---------------- */
Touch_GT911 ts(TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST, SCREEN_W, SCREEN_H);

/* ---------------- lvgl ---------------- */
static lv_disp_draw_buf_t draw_buf;
static lv_color_t* disp_draw_buf = nullptr;
static lv_disp_drv_t disp_drv;

static uint16_t* s_shotBuf = nullptr;
static volatile bool s_shotCapture = false;

static void my_disp_flush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);
  if (s_shotCapture) {
    if (!s_shotBuf) {
      s_shotBuf = (uint16_t*)heap_caps_malloc((size_t)SCREEN_W * SCREEN_H * 2,
                                              MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (s_shotBuf) memset(s_shotBuf, 0, (size_t)SCREEN_W * SCREEN_H * 2);
    }
    if (s_shotBuf) {
      for (uint32_t row = 0; row < h; row++) {
        int y = area->y1 + row;
        if (y < 0 || y >= SCREEN_H) continue;
        int x = area->x1;
        int cw = w;
        if (x < 0) { cw += x; x = 0; }
        if (x + cw > SCREEN_W) cw = SCREEN_W - x;
        if (cw > 0) memcpy(&s_shotBuf[y * SCREEN_W + x], &color_p[row * w], (size_t)cw * 2);
      }
    }
  }
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t*)&color_p->full, w, h);
  lv_disp_flush_ready(disp);
}

static void my_touchpad_read(lv_indev_drv_t* indev_driver, lv_indev_data_t* data) {
  (void)indev_driver;
  ts.read();
  if (ts.isTouched) {
    int x = map(ts.points[0].x, 480, 0, 0, 479);
    int y = map(ts.points[0].y, 480, 0, 0, 479);
    data->point.x = constrain(x, 0, 479);
    data->point.y = constrain(y, 0, 479);
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

static void displayBegin() {
  ts.begin();
  ts.setRotation(ROTATION_NORMAL);

  gfx->begin(16000000);
  bus->setFrameDoneCallback(onFrameDone, nullptr);
  gfx->fillScreen(BLACK);
  ledcSetup(BL_LEDC_CH, BL_LEDC_FREQ, BL_LEDC_RES);
  ledcAttachPin(GFX_BL_PIN, BL_LEDC_CH);
  displaySetBacklight(true);

  lv_init();

  // El buffer interno evita tearing al volcar a la framebuffer RGB. Si no
  // cabe, se usa PSRAM como respaldo; el TLS sigue serializado.
  uint32_t drawLines = 40;
  disp_draw_buf = (lv_color_t*)heap_caps_malloc(sizeof(lv_color_t) * SCREEN_W * drawLines,
                                                 MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!disp_draw_buf) {
    Serial.println("[LVGL] draw buffer PSRAM fallback");
    disp_draw_buf = (lv_color_t*)heap_caps_malloc(sizeof(lv_color_t) * SCREEN_W * drawLines,
                                                   MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  if (!disp_draw_buf) {
    Serial.println("[LVGL] draw buffer 20-line fallback");
    drawLines = 20;
    disp_draw_buf = (lv_color_t*)malloc(sizeof(lv_color_t) * SCREEN_W * drawLines);
  }
  if (!disp_draw_buf) {
    Serial.println("[LVGL] FATAL: sin draw buffer");
    while (1) delay(1000);
  }
  lv_disp_draw_buf_init(&draw_buf, disp_draw_buf, nullptr, SCREEN_W * drawLines);

  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_W;
  disp_drv.ver_res = SCREEN_H;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_t* disp = lv_disp_drv_register(&disp_drv);
  lv_theme_default_init(disp, lv_color_hex(0x22D3EE), lv_color_hex(0x1B2633), true,
                        &lv_font_montserrat_14);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  // Overlay de brillo encima de todas las pantallas. No es clickable ni
  // scrollable para que los toques sigan llegando a la UI.
  s_dimOverlay = lv_obj_create(lv_layer_top());
  lv_obj_set_size(s_dimOverlay, SCREEN_W, SCREEN_H);
  lv_obj_set_pos(s_dimOverlay, 0, 0);
  lv_obj_set_style_bg_color(s_dimOverlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(s_dimOverlay, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(s_dimOverlay, 0, 0);
  lv_obj_set_style_radius(s_dimOverlay, 0, 0);
  lv_obj_set_style_pad_all(s_dimOverlay, 0, 0);
  lv_obj_clear_flag(s_dimOverlay, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(s_dimOverlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_dimOverlay, LV_OBJ_FLAG_IGNORE_LAYOUT);
  displaySetBrightness(s_brightness);
}

static void put16(uint8_t* p, uint16_t v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }
static void put32(uint8_t* p, uint32_t v) {
  p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
}

static uint8_t* s_shotBmp = nullptr;
static size_t   s_shotBmpLen = 0;

bool screenshotSave() {
  lv_refr_now(NULL);  // asegura que LVGL haya pintado lo pendiente
  // Leer el framebuffer real del panel: incluye lo que LVGL pinta y los GIF
  // que se vuelcan directamente a pantalla. Si no estuviera disponible, se
  // captura lo ultimo que pinto LVGL.
  const uint16_t* fb = gfx ? gfx->getFramebuffer() : nullptr;
  if (!fb) {
    if (!s_shotBuf) {
      s_shotBuf = (uint16_t*)heap_caps_malloc((size_t)SCREEN_W * SCREEN_H * 2,
                                              MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (!s_shotBuf) return false;
    }
    s_shotCapture = true;
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(NULL);
    s_shotCapture = false;
    fb = s_shotBuf;
  }
  if (!fb) return false;

  const uint32_t rowSize = SCREEN_W * 3;
  const uint32_t dataSize = rowSize * SCREEN_H;
  const uint32_t total = 54 + dataSize;
  if (!s_shotBmp) {
    s_shotBmp = (uint8_t*)heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_shotBmp) s_shotBmp = (uint8_t*)malloc(total);
    if (!s_shotBmp) return false;
  }

  // El BMP se monta en PSRAM y se sirve por HTTP. Antes se escribia en
  // LittleFS (691 KB, ~8 s de flash) y un pico de corriente podia reiniciar
  // la placa a mitad de escritura y corromper el sistema de archivos.
  uint8_t* out = s_shotBmp;
  memset(out, 0, 54);
  out[0] = 'B'; out[1] = 'M';
  put32(out + 2, total);
  put32(out + 10, 54);
  put32(out + 14, 40);
  put32(out + 18, SCREEN_W);
  put32(out + 22, SCREEN_H);
  put16(out + 26, 1);
  put16(out + 28, 24);
  put32(out + 34, dataSize);

  uint8_t* p = out + 54;
  for (int y = SCREEN_H - 1; y >= 0; y--) {
    const uint16_t* src = &fb[y * SCREEN_W];
    for (int x = 0; x < SCREEN_W; x++) {
      uint16_t c = src[x];
      uint8_t r = (c >> 11) & 0x1F;
      uint8_t g = (c >> 5) & 0x3F;
      uint8_t b = c & 0x1F;
      p[x * 3 + 0] = (b * 255) / 31;
      p[x * 3 + 1] = (g * 255) / 63;
      p[x * 3 + 2] = (r * 255) / 31;
    }
    p += rowSize;
  }
  s_shotBmpLen = total;
  Serial.printf("[SHOT] %u bytes en PSRAM\n", (unsigned)total);
  return true;
}

const uint8_t* screenshotData() { return s_shotBmp; }
size_t screenshotSize() { return s_shotBmpLen; }

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("======================================");
  Serial.println("  MiPanel 4.0 - clima / cripto / fotos");
  Serial.println("======================================");
  Serial.printf("[SYS] reset: %s (%d)\n", mpResetReasonText(), (int)esp_reset_reason());

  if (!LittleFS.begin(true)) {
    Serial.println("[FS] LittleFS no se pudo montar");
  } else {
    // La captura ya no vive en LittleFS (se genera en PSRAM). Libera la que
    // dejaran versiones anteriores (~691 KB).
    if (LittleFS.exists("/screenshot.bmp")) {
      LittleFS.remove("/screenshot.bmp");
      Serial.println("[FS] captura antigua eliminada");
    }
    Serial.printf("[FS] LittleFS %u/%u bytes\n",
                  (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes());
  }

  configBegin();
  aiMonitorBegin();
  imagesBegin();

  displayBegin();
  configLock();
  uint8_t bright = g_cfg.brightness;
  configUnlock();
  displaySetBrightness(bright);

  wifiBegin();
  tlsBegin();
  weatherBegin();
  cryptoBegin();

  uiBegin();
  webuiBegin();

  Serial.printf("[SYS] heap=%u psram=%u\n", (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  Serial.printf("[SYS] Web: http://%s  /  http://192.168.4.1\n",
                g_wifi.connected ? g_wifi.ip.c_str() : "192.168.4.1");
}

void loop() {
  uiLoop();
  wifiLoop();
  webuiLoop();
  lv_timer_handler();
  delay(5);
}
