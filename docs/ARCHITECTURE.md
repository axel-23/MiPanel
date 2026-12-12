# Arquitectura

## Vision general

MiPanel es una app Arduino/PlatformIO para ESP32-S3 con pantalla RGB ST7701 de 480x480.
LVGL dibuja la UI sobre un canvas de 480x480 y el panel RGB refresca desde un unico framebuffer en PSRAM.

```
Open-Meteo / CoinGecko
        │ HTTPS
        ▼
 Tasks: weather / crypto  ──► datos bajo mutex ──► UI (LVGL)
        │
aiPush (SSE) ──► estado IA bajo mutex ──► UI (LVGL)
        │
WebServer (puerto 80) ──► config.json / LittleFS / imagenes
        │
LVGL timer ──► flush parcial ──► framebuffer PSRAM ──► LCD RGB DMA
GIF RAW ──► canvas PSRAM ──► blit directo VSYNC ──► framebuffer PSRAM
```

## Arranque

1. `LittleFS.begin(true)`: monta/crea la particion de imagenes.
2. `configBegin()`: carga `/config.json` o aplica valores por defecto.
3. `aiMonitorBegin()`: estado del monitor IA y tarea `aiPush` (SSE).
4. `imagesBegin()`: asegura `/images` y escanea archivos.
5. `displayBegin()`: ST7701, GT911, LVGL, tema y callback VSYNC.
6. `wifiBegin()`: AP+STA, credenciales y mDNS.
7. `weatherBegin()` / `cryptoBegin()`: tareas FreeRTOS de red.
8. `uiBegin()`: crea pantallas, dock inferior, paginas y visor.
9. `webuiBegin()`: registra rutas HTTP.

El `loop()` ejecuta `uiLoop()`, `wifiLoop()`, `webuiLoop()` y `lv_timer_handler()`.

## Modulos

- `main.cpp`: inicializacion de hardware, LVGL, brillo por PWM + overlay, captura del framebuffer y blit directo.
- `ui.*`: pantallas, dock inferior (Clima/Cripto/Imagenes/IA/Ajustes), visor, teclado WiFi, slider de brillo e iconos.
- `ai_monitor.*`: estado del puente de IA, push SSE (tarea `aiPush`), sondeo de respaldo, permisos, formularios y cola de respuestas. El sondeo corre dentro de la tarea de clima para no reservar otra pila interna.
- `net_weather.*`: Open-Meteo, geocoding y mapeo de codigos WMO.
- `net_crypto.*`: CoinGecko simple price, historico `market_chart`, volumen y cache.
- `images.*`: escaneo de LittleFS, JPEG/PNG/GIF, escalado, canvas LVGL y composicion GIF.
- `webui.*`: servidor HTTP, config, estado, historial, tema, brillo, escaneo WiFi, geocode, upload, delete, show, screenshot, OTA y configuracion/diagnostico del puente de IA (`/api/ai-push`).
- `webui_html.h` / `webui_css.h` / `webui_js.h`: panel Aurora separado, servido como `/`, `/style.css` y `/app.js`.
- `wifi_manager.*`: AP+STA, credenciales, escaneo asincrono con cache y reintentos con espera creciente.
- `app_config.*`: modelo de configuracion y persistencia JSON.
- `util.*`: formato de dinero/fecha/bytes, acentos y saneado de nombres.
- `screenshot.*`: captura BMP 24-bit del framebuffer.
- `display.h`: API de blit directo y contador de frames VSYNC.

## Display y tearing

El panel RGB de Arduino_GFX usa **un solo framebuffer en PSRAM** y el LCD lo escanea continuamente.

- LVGL usa un draw buffer pequeno y hace flush parcial.
- Para GIF se evita el flush de LVGL: se compone el frame en el canvas PSRAM y se copia directamente al framebuffer del panel.
- La copia espera al callback `on_frame_trans_done` del LCD (VSYNC) y solo escribe la zona visible entre las barras del visor (y=44..423).
- Las barras superior/inferior son opacas para no mostrar el frame anterior.
- `Arduino_GFX` esta parcheado en `lib/Arduino_GFX` con `setFrameDoneCallback()`.

## Brillo

GPIO 38 se controla con LEDC a **600 Hz** y 8 bits, la frecuencia que usan los
demos del fabricante. De 100 % a 40 % el slider mueve el PWM real con una curva
perceptual (`p^0.6`); por debajo del 40 % el PWM se queda en su suelo (~58 % de
duty) y el contenido se oscurece con un overlay negro en `lv_layer_top()`.

Los GIF se vuelcan directo al panel, sin pasar por LVGL, asi que cuando el
overlay esta activo se atenuan con LUTs R/G/B calculadas a partir del alfa del
overlay. Al subir imagenes la luz se apaga y se restaura el brillo configurado.

## Monitor IA

`tools/ai-bridge/bridge.py` corre en el PC y habla con OpenCode mediante
`opencode-cli`: abre el SSE de `/api/event`, reconcilia sesiones/permisos/
formularios por REST y expone un API compacto con token en la LAN. Detecta
`opencode`/`opencode-cli` en Windows y Linux y arranca con `run_bridge.py`, un
unico lanzador multiplataforma desde la raiz. Mantiene una lista corta de hitos
para la tarjeta de actividad; los deltas de razonamiento/texto no se envian.

Tambien acepta sesiones de **Claude Code** por hooks locales
(`claude_hook.py` -> `POST /claude/hook`): permisos y preguntas esperan la
respuesta del panel y, si no llega, Claude vuelve a su dialogo normal.

En el panel, `ai_monitor.cpp` mantiene el estado (sesiones, tarea, actividad,
permiso, formulario), encola las respuestas y las envia al puente. La tarea
`aiPush` mantiene la conexion SSE `/events` y publica el estado bajo mutex; si
cae, `aiMonitorService()` vuelve al sondeo desde la tarea de clima (2 s con IA
abierta, 10 s en segundo plano, 60 s sin aviso). La pagina IA se construye al
abrirla y se destruye al salir; el teclado de respuesta se crea solo cuando hace
falta. La UI usa tarjetas Aurora: pill de estado, chips de sesion con punto,
tarjeta de tarea, actividad y estados vacios/offline. Permisos y preguntas se
resuelven en un modal a pantalla completa con el comando, nivel de riesgo y
botones grandes. El token del puente vive en Preferences y no forma parte de
`/config.json`.

El monitor no llama a ningun modelo: solo lee estado y envia decisiones a los
endpoints de permisos/formularios de OpenCode.

## Subida de imagenes

Las escrituras a flash deshabilitan cache/PSRAM y pueden provocar underrun del DMA del LCD.

1. El archivo se recibe en un buffer PSRAM de hasta 6 MB.
2. Al terminar, se muestra "Guardando imagen..." y se apaga la retroiluminacion.
3. Se escribe en LittleFS en bloques de 4 KB, copiando cada bloque a RAM interna antes de tocar flash.
4. Se enciende la retroiluminacion y se recarga la galeria.

El parpadeo negro es deliberado y evita el tearing visible.

## Tareas y concurrencia

- `weather` y `crypto` corren en FreeRTOS (core 0, prioridad 1) y escriben estructuras protegidas por mutex.
- `aiPush` (SSE del monitor IA) corre en FreeRTOS (core 0, prioridad 1). Mantiene la conexion, parsea el estado y lo publica bajo mutex; nunca toca LVGL.
- La UI solo se toca desde el `loop()` principal.
- El servidor web es sincrono y se atiende desde `loop()`.
- `config` tiene su propio mutex; las tareas copian la configuracion bajo lock.

## Almacenamiento

`partitions.csv`:

| Particion | Offset | Tamano |
|---|---|---|
| nvs | 0x9000 | 0x5000 |
| otadata | 0xe000 | 0x2000 |
| app0 (ota_0) | 0x10000 | 0x300000 (3 MB) |
| app1 (ota_1) | 0x310000 | 0x300000 (3 MB) |
| spiffs (LittleFS) | 0x610000 | 0x9F0000 (~10 MB) |

La app corre desde `app0` o `app1`; `Update` escribe en el slot inactivo. No hay recovery WiFi: si ambos slots fallan, se recupera por USB-C.

- `/config.json`: configuracion.
- `/images/*`: galeria.
- `/screenshot.bmp`: ultima captura.

## Memoria

- Canvas LVGL 480x480 RGB565: ~460 KB PSRAM.
- Buffer de frame GIF: pixeles + canvas, variable.
- Buffer de subida: hasta 6 MB PSRAM.
- Draw buffer LVGL: 480x40 en SRAM interna.
- Heap de objetos LVGL en PSRAM (el draw buffer sigue interno para evitar tearing).
- Push SSE: 2 buferes de 8 KB en PSRAM y una tarea de 8 KB de pila interna.
- El panel RGB reserva su framebuffer en PSRAM.

## Limitaciones conocidas

- Un solo framebuffer de LCD; la sincronizacion VSYNC reduce el tearing, no lo elimina al 100% en todos los paneles.
- OTA sin verificacion SHA256 ni token de subida.
- Sin soporte de SD en la app.
- Web sin autenticacion (red local).
- UI en ASCII por las fuentes incluidas.

## Correcciones documentadas

Ver [docs/fixes/README.md](fixes/README.md).
