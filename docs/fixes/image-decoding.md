# PNG grandes, JPG progresivo y temblor de GIF

## Sintomas

- `Himmel_give_Frieren_a_ring.png` (1920x1080) daba "Error al decodificar".
- `chainsaw-man-reze-arc-movie.jpg` (639x904) daba "Error al decodificar".
- Al reproducir GIF con brillo <100 habia un pequeno temblor/tearing.

## Causa

1. **PNG**: `PNGdec` estaba compilado con `PNG_MAX_BUFFERED_PIXELS` para 480 px.
   El PNG de 1920 devolvia `PNG_TOO_BIG` (rc=7). Ademas el buffer de linea del
   proyecto (`s_pngLine`) era de 480 y no escalaba imagenes grandes.
   Al ampliar el limite, la alineacion interna de las dos lineas de PNGdec
   necesitaba margen extra; sin el, el decode devolvia error.
2. **JPG progresivo**: `JPEGDEC` decodifica baseline; este JPG es progresivo
   (`progressive: 1`) y `decode()` devuelve 0 (`JPEG_DECODE_ERROR`).
3. **GIF**: a brillo <100 se repintaba el GIF via LVGL para aplicar el overlay,
   sin VSYNC; eso producia temblor. Ademas se atenuaba el canvas completo con
   una LUT de 128 KB en PSRAM.

## Solucion

- `PNGdec`: soporte hasta 1920 px de ancho con margen de alineacion. El visor
  escala nearest-neighbor para que la imagen quepa entera (1920x1080 ->
  480x270) y centra.
- El visor da un error claro para PNG demasiado grande o JPG no soportado.
- La web **convierte automaticamente JPG/PNG** a maximo 480 px y formato
  compatible (JPEG baseline / PNG no entrelazado 8-bit) antes de subirlos.
  Los GIF se dejan intactos para conservar la animacion.
- GIF con brillo <100: se atenua el frame en el **volcado directo entre VSYNC**
  con tres tablas pequenas en RAM interna (R/G/B), procesando solo las filas
  que se vuelcan (380 con barras, 480 ocultas). Eliminada la LUT de 128 KB.

## Verificacion

- PNG 1920x1080 -> 480x270 OK.
- JPG progresivo re-subido desde la web -> 339x480 baseline OK en el visor.
- GIF a brillo <100: frames distintos en capturas separadas, sin paso por LVGL.
- La conversion web re-subio el JPG y el panel lo mostro.

## Archivos

- `lib/PNGdec/src/PNGdec.h`
- `src/images.cpp`
- `src/webui_js.h`, `src/webui_html.h`
