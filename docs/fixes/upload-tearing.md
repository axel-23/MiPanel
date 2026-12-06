# Tearing al subir imagenes

## Sintoma

Mientras se subia una imagen por la web, toda la pantalla mostraba bandas horizontales
(tearing). Desaparecia al terminar la subida.

## Causa

LittleFS escribe en la flash SPI. Esa operacion deshabilita la cache y compite con el
acceso a PSRAM, donde esta el framebuffer del panel RGB. El DMA del LCD se queda sin datos
y el panel muestra lineas mezcladas.

## Solucion

- La subida ya no escribe en flash mientras llega el archivo.
- Se usa un buffer PSRAM que crece por bloques de 256 KB hasta 4 MB.
- Al terminar:
  1. Se muestra `Guardando imagen...`.
  2. Se apaga la retroiluminacion (GPIO 38).
  3. Se escribe el buffer completo en LittleFS.
  4. Se enciende la retroiluminacion y se recarga la galeria.
- `imagesUnload()` libera el GIF actual al empezar la subida para tener PSRAM suficiente.
- Si la imagen supera 4 MB o no hay memoria, se rechaza con error.

El parpadeo negro de ~0,5 s es intencionado: oculta el unico momento en que la flash
provoca underrun en el LCD.

## Verificacion

- Subida de un JPG de 14 KB: ~2,2 s, respuesta `{"ok":true}`.
- La imagen aparece en `/api/files` y en la galeria.
- Sin bandas horizontales durante la transferencia.
- La memoria PSRAM se libera al terminar.

## Archivos

- `src/webui.cpp` (`upReserve`, `handleUpload`, `handleUploadDone`).
- `src/images.cpp` (`imagesUnload`).
