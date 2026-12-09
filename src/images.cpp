#include "images.h"
#include <LittleFS.h>
#include <JPEGDEC.h>
#include <PNGdec.h>
#include <AnimatedGIF.h>
#include <esp_heap_caps.h>
#include <string.h>
#include <strings.h>
#include "app_config.h"
#include "util.h"
#include "display.h"

static ImageItem s_items[MAX_IMAGES];
static int       s_count = 0;
static int       s_index = -1;
static bool      s_loaded = false;
static bool      s_playing = true;
static bool      s_active = false;

static lv_obj_t* s_canvas = nullptr;
static lv_obj_t* s_nameLabel = nullptr;
static lv_obj_t* s_statusLabel = nullptr;
static uint16_t* s_canvasBuf = nullptr;
static bool s_lastOk = false;
static String s_lastError;
static String s_lastName;

static uint32_t s_slideAt = 0;
static uint32_t s_frameAt = 0;

static uint8_t*    s_gifData = nullptr;
static uint32_t    s_gifSize = 0;
static AnimatedGIF* s_gif = nullptr;
static uint16_t*   s_prevCanvas = nullptr;
static int         s_gifOffX = 0, s_gifOffY = 0;
static int         s_gifW = 0, s_gifH = 0;
static int         s_prevX = 0, s_prevY = 0, s_prevW = 0, s_prevH = 0;
static uint8_t     s_prevDisposal = 0;
static bool        s_gifHasTrans = false;
static uint8_t     s_gifTrans = 0;
/* Las barras del visor tapan 44 px arriba y 56 abajo. Con las barras visibles
   solo se vuelca la franja central; al ocultarse hay que volcar el canvas
   completo o las franjas superior/inferior se quedan congeladas. */
static bool        s_chromeVisible = true;
static uint16_t*   s_dimBuf = nullptr;
static uint16_t    s_dimR[32];
static uint16_t    s_dimG[64];
static uint16_t    s_dimB[32];
static uint8_t     s_dimAlpha = 0xFF;
static const uint16_t CANVAS_BG565 = 0x0862; // 0x0B0F14 en RGB565

volatile int g_gifDbgHasT = -1, g_gifDbgTrans = -1, g_gifDbgBg = -1, g_gifDbgDisp = -1;
volatile uint16_t g_gifDbgPal0 = 0, g_gifDbgPalBg = 0;

static PNG* s_png = nullptr;
static uint16_t* s_pngLine = nullptr;
static int s_pngLineCap = 0;
static int s_pngSrcW = 0, s_pngSrcH = 0;
static int s_pngDw = 0, s_pngDh = 0;
static int s_pngOffX = 0, s_pngOffY = 0;
static String s_decodeError;

static void clearCanvas() {
  if (!s_canvas) return;
  lv_canvas_fill_bg(s_canvas, lv_color_hex(0x0B0F14), LV_OPA_COVER);
  lv_obj_invalidate(s_canvas);
}

static void blitLine(int x, int y, int w, const uint16_t* src) {
  if (!s_canvasBuf || !src || w <= 0) return;
  if (y < 0 || y >= SCREEN_H) return;
  int sx = 0;
  if (x < 0) { sx = -x; x = 0; }
  int cw = w - sx;
  if (x + cw > SCREEN_W) cw = SCREEN_W - x;
  if (cw <= 0) return;
  memcpy(&s_canvasBuf[y * SCREEN_W + x], src + sx, (size_t)cw * 2);
}

static void closeGif() {
  if (s_gif) { delete s_gif; s_gif = nullptr; }
  if (s_prevCanvas) { free(s_prevCanvas); s_prevCanvas = nullptr; }
  if (s_gifData) { free(s_gifData); s_gifData = nullptr; }
  s_gifSize = 0;
  s_prevDisposal = 0;
  s_prevW = s_prevH = 0;
  s_gifHasTrans = false;
  s_gifTrans = 0;
}

static void fillRect(int x, int y, int w, int h, uint16_t color) {
  if (!s_canvasBuf) return;
  int x0 = x < 0 ? 0 : x;
  int y0 = y < 0 ? 0 : y;
  int x1 = x + w; if (x1 > SCREEN_W) x1 = SCREEN_W;
  int y1 = y + h; if (y1 > SCREEN_H) y1 = SCREEN_H;
  for (int yy = y0; yy < y1; yy++) {
    uint16_t* row = &s_canvasBuf[yy * SCREEN_W];
    for (int xx = x0; xx < x1; xx++) row[xx] = color;
  }
}

static int jpegDrawCB(JPEGDRAW* pDraw) {
  const uint16_t* p = pDraw->pPixels;
  for (int row = 0; row < pDraw->iHeight; row++) {
    blitLine(pDraw->x, pDraw->y + row, pDraw->iWidth, p + row * pDraw->iWidth);
  }
  return 1;
}

static void pngDrawCB(PNGDRAW* pDraw) {
  if (!s_png || !s_pngLine) return;
  s_png->getLineAsRGB565(pDraw, s_pngLine, PNG_RGB565_LITTLE_ENDIAN, 0x00140F0B);
  if (s_pngDw == s_pngSrcW && s_pngDh == s_pngSrcH) {
    blitLine(s_pngOffX, s_pngOffY + pDraw->y, pDraw->iWidth, s_pngLine);
    return;
  }
  // Escalado nearest-neighbor para que una imagen grande quepa entera.
  int y = s_pngOffY + (pDraw->y * s_pngDh) / s_pngSrcH;
  if (y < 0 || y >= SCREEN_H) return;
  int sw = pDraw->iWidth;
  if (sw <= 0) return;
  for (int x = 0; x < s_pngDw; x++) {
    int px = s_pngOffX + x;
    if (px < 0 || px >= SCREEN_W) continue;
    int sx = (x * sw) / s_pngDw;
    s_canvasBuf[y * SCREEN_W + px] = s_pngLine[sx];
  }
}

static void gifBlitToPanel() {
  if (!s_canvasBuf) return;
  const uint16_t* src = s_canvasBuf;
  // El GIF se vuelca directo al panel y no pasa por el overlay de LVGL, asi que
  // solo se atenua cuando el overlay esta activo (brillo < BL_PWM_FLOOR). Con
  // PWM real la retroiluminacion ya lo oscurece y no hay que tocar el buffer.
  uint8_t dim = displayGetDimAlpha();
  if (dim > 0) {
    // Antes se repintaba via LVGL (temblor). Ahora se atenua el buffer con
    // tablas pequenas en RAM interna y se sigue volcando directo entre VSYNC.
    if (!s_dimBuf) {
      s_dimBuf = (uint16_t*)heap_caps_malloc((size_t)SCREEN_W * SCREEN_H * 2,
                                             MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    if (!s_dimBuf) {
      if (s_canvas) lv_obj_invalidate(s_canvas);
      return;
    }
    if (s_dimAlpha != dim) {
      uint32_t factor = 255 - dim;
      for (int i = 0; i < 32; i++) s_dimR[i] = (uint16_t)((((uint32_t)i * factor) >> 8) << 11);
      for (int i = 0; i < 64; i++) s_dimG[i] = (uint16_t)((((uint32_t)i * factor) >> 8) << 5);
      for (int i = 0; i < 32; i++) s_dimB[i] = (uint16_t)(((uint32_t)i * factor) >> 8);
      s_dimAlpha = dim;
    }
    // Solo se atenua la zona que se va a volcar: 380 filas con barras visibles,
    // 480 si estan ocultas.
    int y0 = s_chromeVisible ? 44 : 0;
    int rows = s_chromeVisible ? 380 : 480;
    const uint16_t* s = s_canvasBuf + y0 * SCREEN_W;
    uint16_t* d = s_dimBuf + y0 * SCREEN_W;
    uint32_t count = (uint32_t)rows * SCREEN_W;
    for (uint32_t i = 0; i < count; i++) {
      uint16_t c = s[i];
      d[i] = (uint16_t)(s_dimR[c >> 11] | s_dimG[(c >> 5) & 63] | s_dimB[c & 31]);
    }
    src = s_dimBuf;
  }

  uint32_t f0 = displayFrameCount();
  uint32_t start = micros();
  while (displayFrameCount() == f0) {
    if ((uint32_t)(micros() - start) > 30000) break;
  }
  // Con las barras visibles solo hace falta la zona central; si estan ocultas
  // se actualiza el canvas completo (si no, las franjas quedan pegadas).
  if (s_chromeVisible) {
    displayDrawBitmap(0, 44, SCREEN_W, 380, src + 44 * SCREEN_W);
  } else {
    displayDrawBitmap(0, 0, SCREEN_W, SCREEN_H, src);
  }
}

static void gifDrawCB(GIFDRAW* d) {
  if (!s_canvasBuf || !d->pPixels) return;
  if (d->y == 0) {
    if (d->ucHasTransparency) {
      s_gifHasTrans = true;
      s_gifTrans = d->ucTransparent;
    }
    g_gifDbgHasT = d->ucHasTransparency;
    g_gifDbgTrans = d->ucTransparent;
    g_gifDbgBg = d->ucBackground;
    g_gifDbgDisp = d->ucDisposalMethod;
    g_gifDbgPal0 = d->pPalette ? d->pPalette[0] : 0;
    g_gifDbgPalBg = d->pPalette ? d->pPalette[d->ucBackground] : 0;

    // Aplicar el disposal del frame anterior antes de pintar el nuevo.
    if (s_prevDisposal == 2) {
      fillRect(s_prevX, s_prevY, s_prevW, s_prevH, CANVAS_BG565);
    } else if (s_prevDisposal == 3) {
      if (s_prevCanvas) memcpy(s_canvasBuf, s_prevCanvas, (size_t)SCREEN_W * SCREEN_H * 2);
      else fillRect(s_prevX, s_prevY, s_prevW, s_prevH, CANVAS_BG565);
    }

    // Si este frame pide "restaurar al anterior", guardar el canvas previo.
    if (d->ucDisposalMethod == 3) {
      if (!s_prevCanvas) {
        s_prevCanvas = (uint16_t*)heap_caps_malloc((size_t)SCREEN_W * SCREEN_H * 2,
                                                   MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      }
      if (s_prevCanvas) memcpy(s_prevCanvas, s_canvasBuf, (size_t)SCREEN_W * SCREEN_H * 2);
    }

    s_prevX = s_gifOffX + d->iX;
    s_prevY = s_gifOffY + d->iY;
    s_prevW = d->iWidth;
    s_prevH = d->iHeight;
    s_prevDisposal = d->ucDisposalMethod;
  }

  bool hasT = d->ucHasTransparency || s_gifHasTrans;
  uint8_t trans = d->ucHasTransparency ? d->ucTransparent : s_gifTrans;
  int y = s_gifOffY + d->iY + d->y;
  if (y < 0 || y >= SCREEN_H) return;
  int x0 = s_gifOffX + d->iX;
  const uint8_t* src = d->pPixels;
  const uint16_t* pal = d->pPalette;
  if (!pal) return;
  for (int x = 0; x < d->iWidth; x++) {
    uint8_t c = src[x];
    if (hasT && c == trans) continue;
    int px = x0 + x;
    if (px >= 0 && px < SCREEN_W) s_canvasBuf[y * SCREEN_W + px] = pal[c];
  }
}

static bool loadFile(const String& path, uint8_t** data, uint32_t* size) {
  File f = LittleFS.open(path, "r");
  if (!f) { Serial.printf("[IMG] no se puede abrir %s\n", path.c_str()); return false; }
  size_t sz = f.size();
  if (sz == 0 || sz > 8 * 1024 * 1024) { f.close(); return false; }
  uint8_t* p = (uint8_t*)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = (uint8_t*)malloc(sz);
  if (!p) { f.close(); Serial.println("[IMG] sin memoria"); return false; }
  size_t rd = f.read(p, sz);
  f.close();
  if (rd != sz) { free(p); return false; }
  *data = p;
  *size = sz;
  return true;
}

static String lowerExt(const String& n) {
  int d = n.lastIndexOf('.');
  if (d < 0) return "";
  String e = n.substring(d + 1);
  e.toLowerCase();
  return e;
}

static bool showJpeg(uint8_t* data, uint32_t size, const String& name) {
  JPEGDEC* jpeg = new JPEGDEC();
  if (!jpeg) { s_decodeError = "Sin memoria para JPEG"; return false; }
  bool ok = false;
  if (jpeg->openRAM(data, size, jpegDrawCB)) {
    int w = jpeg->getWidth();
    int h = jpeg->getHeight();
    int div = 1;
    // Ajustar al area visible; JPEGDEC solo escala por potencias de 2.
    while ((w / div) > SCREEN_W || (h / div) > SCREEN_H) div *= 2;
    int opt = 0;
    if (div == 2) opt = JPEG_SCALE_HALF;
    else if (div == 4) opt = JPEG_SCALE_QUARTER;
    else if (div == 8) opt = JPEG_SCALE_EIGHTH;
    else if (div > 8) { div = 8; opt = JPEG_SCALE_EIGHTH; }
    int dw = w / div, dh = h / div;
    int ox = (SCREEN_W - dw) / 2;
    int oy = (SCREEN_H - dh) / 2;
    jpeg->setPixelType(RGB565_LITTLE_ENDIAN);
    ok = jpeg->decode(ox, oy, opt) != 0;
    if (!ok) {
      // JPEGDEC solo maneja bien baseline; los progresivos fallan.
      s_decodeError = "JPEG no soportado (progresivo); subelo desde la web.";
    }
    Serial.printf("[IMG] JPG %s %dx%d -> %dx%d %s (err=%d)\n", name.c_str(), w, h, dw, dh,
                  ok ? "OK" : "ERROR", jpeg->getLastError());
    if (ok) {
      char b[64];
      snprintf(b, sizeof(b), "JPG %dx%d  %s", w, h, mpHumanBytes(size).c_str());
      if (s_statusLabel) lv_label_set_text(s_statusLabel, b);
    }
  } else {
    s_decodeError = "JPEG no soportado o corrupto; subelo desde la web.";
    Serial.printf("[IMG] JPG open error %s err=%d\n", name.c_str(), jpeg->getLastError());
  }
  delete jpeg;
  return ok;
}

static bool showPng(uint8_t* data, uint32_t size, const String& name) {
  s_png = new PNG();
  if (!s_png) return false;
  bool ok = false;
  int rc = s_png->openRAM(data, size, pngDrawCB);
  if (rc == PNG_SUCCESS) {
    int w = s_png->getWidth();
    int h = s_png->getHeight();
    if (!s_pngLine || s_pngLineCap < w) {
      if (s_pngLine) { free(s_pngLine); s_pngLine = nullptr; }
      s_pngLine = (uint16_t*)heap_caps_malloc((size_t)w * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (!s_pngLine) s_pngLine = (uint16_t*)malloc((size_t)w * 2);
      s_pngLineCap = s_pngLine ? w : 0;
    }
    if (!s_pngLine) {
      Serial.println("[IMG] PNG sin buffer de linea");
      s_decodeError = "PNG sin memoria para linea";
      delete s_png;
      s_png = nullptr;
      return false;
    }
    float scale = 1.0f;
    if (w > SCREEN_W || h > SCREEN_H) {
      float sx = (float)SCREEN_W / (float)w;
      float sy = (float)SCREEN_H / (float)h;
      scale = sx < sy ? sx : sy;
    }
    int dw = (int)(w * scale + 0.5f);
    int dh = (int)(h * scale + 0.5f);
    if (dw < 1) dw = 1; if (dw > SCREEN_W) dw = SCREEN_W;
    if (dh < 1) dh = 1; if (dh > SCREEN_H) dh = SCREEN_H;
    s_pngSrcW = w; s_pngSrcH = h;
    s_pngDw = dw;  s_pngDh = dh;
    s_pngOffX = (SCREEN_W - dw) / 2;
    s_pngOffY = (SCREEN_H - dh) / 2;
    int drc = s_png->decode(nullptr, PNG_FAST_PALETTE);
    ok = (drc == PNG_SUCCESS);
    if (!ok) {
      s_decodeError = drc == PNG_TOO_BIG ? "PNG demasiado grande (max 1920 px)" : "Error al decodificar PNG";
    }
    Serial.printf("[IMG] PNG %s %dx%d -> %dx%d %s (rc=%d)\n", name.c_str(), w, h, dw, dh,
                  ok ? "OK" : "ERROR", drc);
    if (ok) {
      char b[64];
      snprintf(b, sizeof(b), "PNG %dx%d  %s", w, h, mpHumanBytes(size).c_str());
      if (s_statusLabel) lv_label_set_text(s_statusLabel, b);
    }
  } else {
    s_decodeError = rc == PNG_TOO_BIG ? "PNG demasiado grande (max 1920 px)" : "PNG no soportado";
    Serial.printf("[IMG] PNG open error %s rc=%d\n", name.c_str(), rc);
  }
  delete s_png;
  s_png = nullptr;
  return ok;
}

static bool showGif(uint8_t* data, uint32_t size, const String& name) {
  s_gif = new AnimatedGIF();
  if (!s_gif) return false;
  s_gif->begin(LITTLE_ENDIAN_PIXELS);
  if (!s_gif->open(data, size, gifDrawCB)) {
    int err = s_gif->getLastError();
    const char* why = "?";
    switch (err) {
      case GIF_DECODE_ERROR: why = "decode"; break;
      case GIF_TOO_WIDE: why = "too wide"; break;
      case GIF_INVALID_PARAMETER: why = "param"; break;
      case GIF_UNSUPPORTED_FEATURE: why = "unsupported"; break;
      case GIF_FILE_NOT_OPEN: why = "not open"; break;
      case GIF_EARLY_EOF: why = "early eof"; break;
      case GIF_EMPTY_FRAME: why = "empty frame"; break;
      case GIF_BAD_FILE: why = "bad file"; break;
      case GIF_ERROR_MEMORY: why = "memory"; break;
      default: break;
    }
    Serial.printf("[IMG] GIF open error %s (err=%d %s)\n", name.c_str(), err, why);
    delete s_gif;
    s_gif = nullptr;
    return false;
  }
  s_gif->setDrawType(GIF_DRAW_RAW);
  int w = s_gif->getCanvasWidth();
  int h = s_gif->getCanvasHeight();
  s_gifW = w;
  s_gifH = h;
  s_gifOffX = (SCREEN_W - w) / 2;
  s_gifOffY = (SCREEN_H - h) / 2;
  s_gifData = data;
  s_gifSize = size;
  s_prevDisposal = 0;
  s_prevW = s_prevH = 0;
  s_gifHasTrans = false;
  s_gifTrans = 0;
  s_frameAt = 0;
  Serial.printf("[IMG] GIF %s %dx%d %s\n", name.c_str(), w, h, mpHumanBytes(size).c_str());
  char b[64];
  snprintf(b, sizeof(b), "GIF %dx%d  %s", w, h, mpHumanBytes(size).c_str());
  if (s_statusLabel) lv_label_set_text(s_statusLabel, b);
  return true;
}

void imagesBegin() {
  if (!LittleFS.exists(IMG_DIR)) LittleFS.mkdir(IMG_DIR);
  imagesRescan();
}

int imagesRescan() {
  s_count = 0;
  File dir = LittleFS.open(IMG_DIR);
  if (!dir) {
    LittleFS.mkdir(IMG_DIR);
    return 0;
  }
  File f = dir.openNextFile();
  while (f && s_count < MAX_IMAGES) {
    if (!f.isDirectory()) {
      String n = f.name();
      int slash = n.lastIndexOf('/');
      if (slash >= 0) n = n.substring(slash + 1);
      if (mpHasImageExt(n)) {
        s_items[s_count].name = n;
        s_items[s_count].size = f.size();
        s_count++;
      }
    }
    f = dir.openNextFile();
  }
  dir.close();

  for (int i = 1; i < s_count; i++) {
    ImageItem key = s_items[i];
    int j = i - 1;
    while (j >= 0 && strcasecmp(s_items[j].name.c_str(), key.name.c_str()) > 0) {
      s_items[j + 1] = s_items[j];
      j--;
    }
    s_items[j + 1] = key;
  }

  Serial.printf("[IMG] %d imagenes en %s\n", s_count, IMG_DIR);
  if (s_index >= s_count) s_index = s_count ? s_count - 1 : -1;
  return s_count;
}

int imagesCount() { return s_count; }

ImageItem imagesGet(int i) {
  if (i < 0 || i >= s_count) return ImageItem();
  return s_items[i];
}

bool imagesDelete(const String& name) {
  String path = String(IMG_DIR) + "/" + name;
  if (!LittleFS.exists(path)) return false;
  bool ok = LittleFS.remove(path);
  if (ok) imagesRescan();
  return ok;
}

size_t imagesTotalBytes() { return LittleFS.totalBytes(); }
size_t imagesUsedBytes()  { return LittleFS.usedBytes(); }

lv_obj_t* imagesCreateCanvas(lv_obj_t* parent) {
  if (!s_canvasBuf) {
    s_canvasBuf = (uint16_t*)heap_caps_malloc((size_t)SCREEN_W * SCREEN_H * 2,
                                              MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_canvasBuf) s_canvasBuf = (uint16_t*)malloc((size_t)SCREEN_W * SCREEN_H * 2);
    Serial.printf("[IMG] canvas buffer %p  PSRAM free=%u\n", s_canvasBuf,
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  }
  s_canvas = lv_canvas_create(parent);
  lv_canvas_set_buffer(s_canvas, s_canvasBuf, SCREEN_W, SCREEN_H, LV_IMG_CF_TRUE_COLOR);
  lv_obj_set_pos(s_canvas, 0, 0);
  lv_obj_set_size(s_canvas, SCREEN_W, SCREEN_H);
  lv_canvas_fill_bg(s_canvas, lv_color_hex(0x0B0F14), LV_OPA_COVER);
  return s_canvas;
}

void imagesAttachViewer(lv_obj_t* canvas, lv_obj_t* nameLabel, lv_obj_t* statusLabel) {
  s_canvas = canvas;
  s_nameLabel = nameLabel;
  s_statusLabel = statusLabel;
}

void imagesSetActive(bool active) {
  s_active = active;
}

void imagesSetChromeVisible(bool visible) {
  s_chromeVisible = visible;
}

static void failImage(const String& name, const String& why) {
  Serial.printf("[IMG] %s: %s\n", name.c_str(), why.c_str());
  s_lastOk = false;
  s_lastName = name;
  s_lastError = why;
  clearCanvas();
  if (s_nameLabel) lv_label_set_text(s_nameLabel, name.c_str());
  if (s_statusLabel) lv_label_set_text(s_statusLabel, why.c_str());
}

bool imagesShow(int index) {
  if (!s_canvas) return false;
  if (s_count <= 0) {
    clearCanvas();
    s_lastOk = false;
    s_lastName = "";
    s_lastError = "Sin imagenes";
    if (s_nameLabel) lv_label_set_text(s_nameLabel, "Sin imagenes");
    if (s_statusLabel) lv_label_set_text(s_statusLabel, "Sube archivos desde la web");
    s_loaded = false;
    s_index = -1;
    return false;
  }
  if (index < 0) index = s_count - 1;
  if (index >= s_count) index = 0;
  s_index = index;
  s_lastOk = false;
  s_lastError = "";
  s_decodeError = "";
  s_lastName = s_items[index].name;

  closeGif();
  s_loaded = false;
  clearCanvas();

  ImageItem it = s_items[index];
  String path = String(IMG_DIR) + "/" + it.name;
  uint8_t* data = nullptr;
  uint32_t size = 0;
  if (!loadFile(path, &data, &size)) {
    failImage(it.name, "No se pudo leer");
    return false;
  }

  String ext = lowerExt(it.name);
  bool ok = false;
  if (ext == "jpg" || ext == "jpeg") {
    ok = showJpeg(data, size, it.name);
    free(data);
  } else if (ext == "png") {
    ok = showPng(data, size, it.name);
    free(data);
  } else if (ext == "gif") {
    ok = showGif(data, size, it.name);
    if (!ok) free(data);
  } else {
    free(data);
    failImage(it.name, "Formato no soportado");
    return false;
  }

  if (s_nameLabel) lv_label_set_text(s_nameLabel, it.name.c_str());
  if (!ok) {
    clearCanvas();
    s_lastOk = false;
    s_lastError = s_decodeError.length() ? s_decodeError : "Error al decodificar";
    if (s_statusLabel) lv_label_set_text(s_statusLabel, s_lastError.c_str());
    return false;
  }

  s_lastOk = true;
  s_lastError = "";
  s_loaded = true;
  s_slideAt = millis();
  s_frameAt = 0;
  lv_obj_invalidate(s_canvas);
  Serial.printf("[IMG] mostrando %d/%d %s\n", index + 1, s_count, it.name.c_str());
  return true;
}

void imagesNext() {
  if (s_count <= 0) return;
  imagesShow((s_index + 1) % s_count);
}

void imagesPrev() {
  if (s_count <= 0) return;
  imagesShow((s_index - 1 + s_count) % s_count);
}

void imagesTogglePlay() {
  s_playing = !s_playing;
  s_slideAt = millis();
  Serial.printf("[IMG] reproduccion %s\n", s_playing ? "ON" : "OFF");
}

bool imagesIsPlaying() { return s_playing; }
int  imagesCurrent()   { return s_index; }
bool imagesLastOk()    { return s_lastOk; }
String imagesLastError() { return s_lastError; }
String imagesLastName()  { return s_lastName; }

void imagesLoop() {
  if (!s_active || !s_loaded) return;
  uint32_t now = millis();
  uint32_t slideMs;
  configLock();
  slideMs = (uint32_t)g_cfg.slideSec * 1000UL;
  configUnlock();

  if (s_gif) {
    if ((int32_t)(now - s_frameAt) >= 0) {
      int delayMs = 30;
      int r = s_gif->playFrame(false, &delayMs);
      if (!r) {
        s_gif->reset();
        fillRect(0, 0, SCREEN_W, SCREEN_H, CANVAS_BG565);
        s_prevDisposal = 0;
        s_prevW = s_prevH = 0;
        r = s_gif->playFrame(false, &delayMs);
      }
      if (r) gifBlitToPanel();
      if (delayMs < 20) delayMs = 20;
      if (delayMs > 500) delayMs = 500;
      s_frameAt = now + delayMs;
    }
    if (s_playing && s_count > 1 && slideMs > 0 && now - s_slideAt >= slideMs) {
      imagesNext();
    }
    return;
  }

  if (!s_playing || s_count <= 1 || slideMs == 0) return;
  if (now - s_slideAt >= slideMs) {
    imagesNext();
  }
}

void imagesClose() {
  s_active = false;
}

void imagesUnload() {
  closeGif();
  s_loaded = false;
  clearCanvas();
}
