# Temblor de GIF por falta de VSYNC

## Sintoma

Los GIF de pantalla completa daban un pequeno "tic" o temblor horizontal al reproducirse.

## Causa

El panel RGB tiene **un unico framebuffer en PSRAM** que el LCD escanea continuamente.
LVGL invalidaba todo el canvas por cada frame y lo volcaba sin saber en que linea iba el
escaneo del panel. El resultado es tearing: parte del frame viejo y parte del nuevo en la
misma imagen.

## Solucion

- Parchear `Arduino_GFX` con `setFrameDoneCallback()` para engancharse al callback
  `on_frame_trans_done` del driver RGB.
- En `main.cpp` se registra un callback IRAM que incrementa `s_frameDone`.
- Para cada frame de GIF:
  1. Se compone el frame en el canvas.
  2. Se espera al siguiente `frame_done` (VSYNC) con timeout.
  3. Se copia directamente la zona visible (`y=44..423`) al framebuffer con
     `displayDrawBitmap()`; no se pasa por LVGL.
- Las barras del visor son opacas para tapar las filas que no se actualizan.
- Se deja de invalidar el canvas completo en cada frame.

## Verificacion

- `/api/status` muestra `frame_count` incrementando a ~55/s.
- GIF de 480x480 de 2,4 MB sin temblor visible.
- El visor y los controles siguen respondiendo.

## Archivos

- `lib/Arduino_GFX/src/databus/Arduino_ESP32RGBPanel.{h,cpp}` (`setFrameDoneCallback`).
- `src/main.cpp` (callback VSYNC y `displayDrawBitmap`).
- `src/display.h`.
- `src/images.cpp` (`gifBlitToPanel`).
- `src/ui.cpp` (barras opacas del visor).
