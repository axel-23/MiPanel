# Franjas del GIF congeladas en el visor

## Sintoma

Al reproducir un GIF a pantalla completa, la franja central animaba pero la
parte de arriba (44 px) y la de abajo (56 px) se quedaban **pegadas** con un
frame antiguo, sobre todo al ocultarse solos los controles del visor.

## Causa

El visor vuelca el GIF directamente al panel (`displayDrawBitmap`) para evitar
tearing, pero solo copiaba la zona entre las barras:

```cpp
displayDrawBitmap(0, 44, SCREEN_W, 380, s_canvasBuf + 44 * SCREEN_W);
```

Cuando los controles se ocultaban a los 2,5 s, LVGL pintaba una vez el canvas
en las franjas superior/inferior, pero los frames siguientes solo actualizaban
la zona central. Las franjas quedaban congeladas.

## Solucion

- `imagesSetChromeVisible()` avisa a `images` de si las barras del visor estan
  visibles.
- `gifBlitToPanel()` vuelca solo la franja central con barras visibles (tapadas
  por ellas) y el canvas completo de 480x480 cuando estan ocultas.
- La captura de pantalla ahora lee el **framebuffer real del panel**
  (`gfx->getFramebuffer()`), asi incluye los GIF que se pintan directamente y
  sirve para comprobar las franjas. Si no estuviera disponible, mantiene el
  respaldo anterior basado en el flush de LVGL.

## Verificacion

- `diamond.gif` con los controles ocultos: dos capturas separadas 0,6 s
  muestran cambios en la franja superior 0-44 (5,5% de pixeles, media 0,96),
  la franja central (51,3%) y la inferior 424-480 (1,1%; ese GIF casi no tiene
  movimiento abajo). Antes esas filas no se volcaban y quedaban identicas.
- La captura del framebuffer coincide con la pantalla: colores y orientacion
  correctos tanto en el visor como en la pantalla principal.
- GIF e imagenes estaticas siguen funcionando.

## Archivos

- `src/images.cpp`, `include/images.h`
- `src/ui.cpp`
- `src/main.cpp`
