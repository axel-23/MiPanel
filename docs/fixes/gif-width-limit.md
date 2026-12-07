# GIF de mas de 480 px no se abrian

## Sintoma

`diamond.gif` y `minecraftdiamond.gif` mostraban **"Error al decodificar"** en
el visor. Los dos eran GIF89a validos de **594x594** con 35 frames.

## Causa

`AnimatedGIF` se compilaba con `MAX_WIDTH 480` en builds que no son Linux
(`lib/AnimatedGIF/src/AnimatedGIF.h`). `GIFInit()` rechaza cualquier GIF con
`iCanvasWidth > MAX_WIDTH` y devuelve `GIF_TOO_WIDE`, asi que `open()` fallaba
antes de decodificar el primer frame. Como `showGif()` solo comprobaba el
resultado booleano y no el codigo de error, la UI mostraba el mensaje generico.

## Solucion

- `MAX_WIDTH` de AnimatedGIF: **480 -> 2048** (parche local en `lib/`). Solo
  crece `ucLineBuf` (2048 bytes en vez de 480, +1568 bytes en el objeto); el
  resto del decoder y la memoria no cambian. Los GIF se siguen centrando y
  recortando al canvas de 480x480, como el resto de formatos.
- `showGif()` registra el codigo de error del decoder (`err=N motivo`) para
  diagnosticar futuros fallos.

## Verificacion

- Test del decoder en el host: los dos GIF abren y decodifican sus 35 frames
  sin error.
- En la placa: `/api/show` devuelve `ok`, `/api/status` muestra
  `last_image_ok=true` y los campos `gif_has_t`/`gif_disp` se actualizan al
  reproducir frames.
- `allay.gif` y `sword.gif` (240x280) siguen funcionando.

## Archivos

- `lib/AnimatedGIF/src/AnimatedGIF.h`
- `src/images.cpp`
