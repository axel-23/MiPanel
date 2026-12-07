# Panel web congelado y reinicios al capturar

## Sintoma

La pagina web dejaba de actualizar el `Uptime` (por ejemplo se quedaba en
`0d 00:01:06`). En las pruebas, al pedir una captura la placa se reiniciaba y
el puerto USB se reenumeraba (CH340 paso de `ttyUSB0` a `ttyUSB1`). La consola
mostraba:

```
assert failed: lfs_file_write lfs.c:6132
(lfs_mlist_isopen(lfs->mlist, (struct lfs_mlist*)file))
```

## Causa

1. **Captura en LittleFS**: `screenshotSave()` escribia el BMP de 480x480
   (691.254 bytes) en `/screenshot.bmp`. Tardaba ~7,7 s de escritura continua
   de flash; el pico de corriente reiniciaba la placa con alimentacion USB
   justa. Al cortarse la escritura, LittleFS disparaba el assert anterior.
   Las imagenes no se perdieron; solo quedo un screenshot parcial.
2. **Polling solapado**: `loadStatus()` cada 5 s y `loadFiles()` no tenian
   guarda; si una peticion tardaba, se apilaban en el navegador y la pagina
   parecia colgada.
3. **Reintento de cripto**: `cryptoFetchNow()` no actualizaba `s_lastFetch` al
   fallar. Con la STA en una red sin salida, reintentaba CoinGecko cada 3 s.
4. **Boton Captura**: abria `/screenshot.bmp` sin regenerar; `/api/screenshot`
   era el que escribia en flash.

## Solucion

- La captura se monta en **PSRAM** y `/screenshot.bmp` la sirve en streaming
  (`send_P`, Content-Length). `/api/screenshot` solo la genera. No se escribe
  nada en flash y tarda ~0,2 s.
- Al arrancar se elimina el `/screenshot.bmp` antiguo de LittleFS (~691 KB).
- `loadStatus`/`loadFiles` usan `statusBusy`/`filesBusy` y un timeout de 8 s.
- `cryptoFetchNow` actualiza `s_lastFetch` en todos los fallos; respeta el
  intervalo configurado (120 s) en vez de reintentar cada 3 s.
- `/api/status` expone `reset_reason`/`reset_reason_text` y Ajustes muestra
  **Ultimo reset** (`poweron`, `brownout`, `panic`, watchdog...).
- Avisos de 5V/2A en las tarjetas de imagenes y firmware.

## Verificacion

- `/api/screenshot`: 0,14-0,29 s (antes 7,7 s y reinicio).
- Tres capturas con un GIF reproduciendose y descarga del BMP: sin reinicios;
  `reset_reason_text` sigue en `poweron`.
- Dashboard abierto: `Uptime` avanzo de 3:24 a 3:54 sin errores de consola.
- Selector de criptos: guardo `bitcoin,ethereum,solana` y se restauro a
  `bitcoin` despues.
- UI revisada en Chromium/Brave: inputs de archivo personalizados y chips.

## Nota

Si vuelve a reiniciarse, revisar **Ajustes > Ultimo reset**. `brownout` apunta
a alimentacion (usar 5V/2A o hub alimentado); `panic`/watchdog apunta a
software (capturar la consola serie).

## Archivos

- `src/main.cpp`, `include/screenshot.h`
- `src/webui.cpp`, `src/webui_html.h`, `src/webui_js.h`, `src/webui_css.h`
- `src/net_crypto.cpp`, `src/util.cpp`
- `docs/fixes/web-hang.md`
