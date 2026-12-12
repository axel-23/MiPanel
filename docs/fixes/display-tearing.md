# Tearing en la pantalla RGB

## Sintomas

Al abrir la pestana **IA** y, sobre todo, al hacer scroll en la hoja de detalle,
aparecian cortes horizontales y saltos de imagen.

## Causa

El buffer de dibujo de LVGL se movio a PSRAM en 1.5.0 para liberar unos 38 KB de
RAM interna para TLS. La framebuffer del panel RGB tambien esta en PSRAM y se
escanea continuamente; copiar el buffer de LVGL en PSRAM hacia la framebuffer es
mas lento y el panel alcanza a mostrar media actualizacion.

## Solucion

- El buffer de dibujo vuelve a RAM interna (`MALLOC_CAP_INTERNAL`) como primera
  opcion.
- PSRAM queda como respaldo si no hay memoria interna.
- Se mantiene la serializacion TLS de clima/cripto y el resto de mejoras de
  memoria de 1.5.0.

## Pruebas

- `pio run` y `pio run -t upload` correctos.
- Panel 1.5.0 con heap interno ~58 KB.
- Clima sigue respondiendo con TLS.
- La prueba visual de scroll y pestana IA queda pendiente en la placa.

## Nota

Si en el futuro se quiere volver a liberar RAM interna, la solucion correcta es
doble framebuffer con intercambio en VSYNC, no mover el buffer de LVGL a PSRAM.

## Actualizacion 1.6.0

El buffer de dibujo sigue en RAM interna. Para recuperar memoria sin volver al
tearing, el heap de objetos de LVGL se movio a PSRAM. Ver
[tls-lvgl-psram-heap.md](tls-lvgl-psram-heap.md).
