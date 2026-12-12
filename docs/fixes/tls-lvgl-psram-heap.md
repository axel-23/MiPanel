# TLS sin memoria tras corregir el tearing

## Sintomas

- Cripto mostraba "Guardado, pero CoinGecko no responde. Se reintentara."
  al guardar una sola moneda.
- Clima y cripto fallaban con `esp-sha: Failed to allocate buf memory`.
- El fallo aparecia tras usar el monitor IA y solo se recuperaba reiniciando.

## Causa

- `98096b4` devolvio el buffer de dibujo de LVGL a RAM interna para evitar
  tearing en el panel RGB.
- El heap de objetos de LVGL seguia reservando 128 KB internos, por lo que el
  handshake TLS no encontraba buffers internos/DMA suficientes.
- El primer handshake fallido dejaba el driver SHA en mal estado hasta reiniciar.

## Solucion

- El buffer de dibujo LVGL se mantiene en RAM interna para evitar tearing.
- El heap de objetos de LVGL pasa a PSRAM mediante `include/lv_psram.h`
  (`LV_MEM_CUSTOM=1`), con respaldo a RAM interna si PSRAM falla.
- Se mantienen la serializacion TLS de clima/cripto y la liberacion de
  detalle/sesiones del monitor IA.

## Pruebas

- Version 1.6.0 en placa.
- Cripto con una sola moneda: BTC, `crypto_error=false` y `crypto_seq`
  incrementando tras abrir IA y volver a Cripto.
- Clima OK.
- Heap interno con IA abierta: ~180 KB.
- Pantalla y PIN de IA renderizados correctamente; sin tearing visible en la
  captura estatica.

## Actualizacion 1.7.0

El push SSE anade una tarea `aiPush` con 8 KB de pila interna y 16 KB de
bufferes en PSRAM. En un soak de 12 min con el push activo y TLS de clima y
cripto: heap interno estable en ~167 KB (minimo ~117 KB durante el handshake),
mayor bloque libre ~110 KB, sin errores `esp-sha` y sin reinicios.
