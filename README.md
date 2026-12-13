# MiPanel 4.0

Aplicacion para la pantalla IPS de 4" **480x480** (ESP32-S3 4848S040) con clima, criptomonedas y galeria de imagenes.

Version estable: **1.7.2** (Aurora UI + monitor IA en tiempo real + Claude + PIN). El detalle esta en `CHANGELOG.md`.

> Estado actual y pendientes: [docs/ROADMAP.md](docs/ROADMAP.md).

- **Clima** actual + prevision de 3 dias (Open-Meteo, sin API key).
- **Criptomonedas** con precio y variacion 24 h (CoinGecko).
- **Cripto con grafica**: 24H / 7D / 30D / 1A, max/min y cambio del periodo. Con varias monedas, toca una fila para abrir su detalle y volver con la flecha. La grafica usa linea verde/roja, relleno degradado, referencia del precio inicial y barras de volumen.
- **Grafica historica en la web**: mismo estilo, con selector de moneda y rango, ejes de precio, referencia inicial, precio actual y volumen.
- **Galeria** JPG, JPEG, PNG y GIF en LittleFS, con visor a pantalla completa.
- **WiFi** configurable por teclado tactil y por web.
- **Monitor IA**: sesiones activas de OpenCode y Claude Code, tarea actual, permisos y preguntas desde la pantalla tactil, con badge en el dock y actualizacion casi en vivo por SSE (respaldo por sondeo).
- **Panel web** para WiFi, ciudad, monedas, subida/borrado de imagenes, captura de pantalla y **actualizacion OTA**.
- **OTA dual app0/app1** con subida de firmware `.bin` desde la web. Sin recovery WiFi: si falla, recuperacion por USB-C.
- **UI LVGL 8.3** con dock inferior: Clima / Cripto / Imagenes / IA / Ajustes, con tema oscuro/claro persistente.
- **Panel web Aurora** con navegacion por secciones, tema claro/oscuro y OTA.

## Capturas

| Clima | Cripto |
|---|---|
| ![Clima](docs/screenshots/clima.png) | ![Cripto](docs/screenshots/cripto.png) |

| Imagenes | Teclado WiFi |
|---|---|
| ![Imagenes](docs/screenshots/imagenes.png) | ![Teclado WiFi](docs/screenshots/wifi-keyboard.png) |

| Visor GIF |
|---|
| ![GIF](docs/screenshots/gif.png) |

## Hardware

- ESP32-S3-WROOM-1 (16 MB flash, 8 MB PSRAM).
- Pantalla ST7701S RGB 480x480.
- Tactil GT911 (I2C: SDA 19, SCL 45).
- Backlight GPIO 38.
- Lector SD en placa (no usado por la app; las imagenes van a LittleFS).

## Estructura del repositorio

```
MiPanel/
  platformio.ini          configuracion PlatformIO
  partitions.csv          OTA dual 3 MB + 3 MB + LittleFS ~10 MB
  run_bridge.py           lanzador del puente IA (Windows/Linux/macOS)
  include/                cabeceras del proyecto + lv_conf.h
  src/                    main.cpp y modulos .cpp
  src/webui_html.h        estructura HTML del panel web
  src/webui_css.h         estilos del panel web
  src/webui_js.h          logica JavaScript del panel web
  lib/                    librerias locales (Arduino_GFX parcheado, decoders, etc.)
  docs/
    ROADMAP.md            estado, hecho, pendiente y fuera de alcance
    DESIGN.md             sistema visual Aurora y reglas de interaccion
    ARCHITECTURE.md       diseno interno y flujo de datos
    AI-MONITOR.md         monitor IA, puente, push SSE y seguridad
    fixes/                notas tecnicas de cada correccion
    screenshots/          capturas de la UI
  CONTRIBUTING.md         ramas, commits y flujo de trabajo
  CHANGELOG.md            historial de versiones
  README.md
```

### Modulos

| Archivo | Responsabilidad |
|---|---|
| `src/main.cpp` | Pantalla ST7701, tactil GT911, LVGL, setup/loop |
| `src/ui.cpp` | Dock, paginas, visor, pantalla WiFi, iconos |
| `src/ai_monitor.cpp` | Monitor IA: push SSE (`aiPush`), respaldo por sondeo, permisos, formularios y PIN |
| `src/net_weather.cpp` | Open-Meteo + geocoding |
| `src/net_crypto.cpp` | CoinGecko |
| `src/net_tls.cpp` | Serializacion de TLS y guardas de memoria para clima/cripto |
| `src/images.cpp` | LittleFS, JPEGDEC/PNGdec/AnimatedGIF, canvas LVGL |
| `src/webui.cpp` | Servidor HTTP, API, OTA y subida de imagenes |
| `src/webui_html.h` | Estructura HTML del panel Aurora |
| `src/webui_css.h` | CSS del panel, servido en `/style.css` |
| `src/webui_js.h` | JavaScript del panel, servido en `/app.js` |
| `src/wifi_manager.cpp` | AP+STA, escaneo, teclado, credenciales |
| `src/app_config.cpp` | `/config.json` en LittleFS |
| `src/util.cpp` | Formatos, acentos, tiempo, tamano |

## Compilar y flashear

Requisitos: **PlatformIO Core** (o la extension de VS Code) y conexion a Internet la primera vez para descargar LVGL.

```bash
cd MiPanel
pio run
pio run -t upload
```

En **Linux** el puerto se detecta solo: `/dev/ttyUSB0` con adaptadores CH340/CP210x o `/dev/ttyACM0` con USB nativo. El `upload_port = COM5` de Windows ya no se usa. Si PlatformIO no detecta la placa, descomenta `upload_port` y `monitor_port` en `platformio.ini` y ajusta el dispositivo. Si no tienes permiso sobre el puerto:

```bash
sudo usermod -aG dialout $USER   # cerrar sesion y volver a entrar
```

En **Windows** se sigue usando el `COMx` que asigne el sistema. `pio device monitor` abre el puerto a 115200 con decodificador de excepciones.

- Placa: `esp32-s3-devkitc-1`.
- Flash: 16 MB, modo QIO 80 MHz.
- PSRAM: OPI (`qio_opi`).
- Particiones: `partitions.csv`.
- LVGL 8.3.9 se descarga via `lib_deps`; el resto de librerias estan en `lib/`.
- `include/lv_conf.h` se usa con `LV_CONF_INCLUDE_SIMPLE` y `-Iinclude`.

> El proyecto esta pensado para PlatformIO. Para Arduino IDE habria que anadir las librerias locales, `lv_conf.h` y la tabla de particiones manualmente.

## Primer arranque / WiFi

1. La placa crea el AP **`MiPanel-XXXX`** con clave **`12345678`**.
2. Conectate y abre **http://192.168.4.1**.
3. En la web, seccion **Ajustes > WiFi**, pulsa **Buscar** para ver las redes cercanas, elige una (o escribe el SSID) y su contrasena. Pulsa **Conectar y guardar**.
4. Tambien puedes usar el **teclado tactil**: dock > Ajustes > Configurar WiFi. La lista de redes se busca sola al abrir la pantalla; el boton **Buscar** la actualiza.

Con la red guardada, la web del panel queda en `http://IP_DEL_PANEL` y, si tu red resuelve mDNS, tambien en `http://mipanel.local`.

La placa mantiene el AP de configuracion y se conecta automaticamente a la red guardada (AP+STA), incluso tras un OTA o si el router tarda en arrancar. Si la conexion falla, reintenta con espera creciente (20 s, 40 s... hasta 5 min) y **pausa los intentos mientras hay un cliente conectado al AP**, para que la web de configuracion no se corte. Al guardar una red, la conexion se intenta de inmediato.

En el teclado tactil, la tecla con el icono de teclado oculta el teclado (toca la contrasena para mostrarlo) y la tecla de confirmacion inicia la conexion. Al conectar se muestra un panel verde con la red, la IP y la senal; la contrasena se limpia y el teclado se oculta. **Olvidar red** borra las credenciales guardadas.

> Al buscar redes, la radio recorre canales y el AP puede perder la conexion unos segundos. La pantalla y la web esperan y reintentan solas; las redes encontradas se guardan en cache hasta 2 min para no repetir el corte.

## Monitor IA

La cuarta pestana del panel muestra las sesiones activas de **OpenCode** y
**Claude Code**, la tarea actual, la actividad reciente, los permisos pendientes
y las preguntas que hace el agente. Usa tarjetas Aurora: pill de estado, chips
de sesion con punto, tarjeta de tarea y actividad. Los permisos y preguntas se
abren en un modal a pantalla completa con el comando, nivel de riesgo y botones
grandes **Permitir / Siempre / Denegar**; las preguntas admiten opciones, si/no
o texto libre. El monitor **no llama a ningun modelo** ni consume
tokens/creditos por si mismo.

El panel mantiene una conexion **SSE** con el puente (`GET /events`): los
cambios, permisos y preguntas llegan en ~100 ms en la LAN, tambien con la
pestana IA cerrada (badge). Si el push cae, vuelve solo al sondeo de respaldo:
2 s con IA abierta, 10 s en segundo plano y 60 s sin aviso. Para diagnosticarlo,
`GET /api/ai-push` devuelve el estado del push y `ai_push` / `ai_push_events`
aparecen en `/api/status`.

1. En el PC, desde la raiz del repositorio, arranca el puente con
   `python run_bridge.py` (Windows) o `python3 run_bridge.py` (Linux/macOS).
   El lanzador detecta el sistema y `opencode`/`opencode-cli`, y crea
   `tools/ai-bridge/bridge.json` si no existe. Edita el token y vuelve a
   arrancarlo.
2. En **Ajustes web > Monitor IA**, pon la URL del PC
   (`http://IP_DEL_PC:8787`) y el token del puente. Opcionalmente define un
   **PIN de 4-8 digitos** para pedirlo al abrir la pestana IA.
3. Abre la pestana **IA** del panel. Si hay PIN, introduce el codigo en el
   teclado de la pantalla.

El detalle del puente, endpoints y seguridad esta en
[tools/ai-bridge/README.md](tools/ai-bridge/README.md) y en
[docs/AI-MONITOR.md](docs/AI-MONITOR.md).

## Panel web

Diseno **Aurora** con sidebar en escritorio, navegacion superior en pantallas estrechas y tema claro/oscuro.

- **Dashboard**: tarjetas de clima actual/prevision, mercado, galeria y estado del panel.
- **Clima**: clima actual, prevision de los 3 dias siguientes (sin incluir hoy), buscar ciudad (geocoding) y guardar latitud/longitud.
- **Cripto**: IDs de CoinGecko separados por coma, divisa (EUR/USD/GBP), mercado actual y confirmacion de actualizacion. La API gratuita limita peticiones: la web cachea 2 minutos y la placa espacia las descargas de historico.
- **Imagenes**: subir varios archivos, verlos en el panel, borrarlos y capturar la pantalla.
- **Firmware OTA**: ver version, particion activa, slot siguiente y subir un `.bin`.
- **Ajustes**: WiFi, tema de la pantalla, brillo, rotacion de pantallas/imagenes, estado del sistema y reinicio.

La web no tiene autenticacion: usala solo en tu red local y no expongas el puerto 80 a Internet. La subida OTA tampoco esta autenticada.

## Actualizacion OTA

- Tabla de particiones: `app0` (ota_0) 3 MB, `app1` (ota_1) 3 MB, LittleFS ~10 MB.
- Sube el `.bin` desde la tarjeta **Firmware OTA** del panel web.
- La placa escribe en el slot inactivo, verifica y reinicia.
- No hay recovery WiFi. Si el OTA falla o la placa no arranca, recupera por USB-C:
  1. Conecta USB-C.
  2. Manten **BOOT** y pulsa **RST**.
  3. Flashea con `pio run -t upload` o esptool.
- Cambiar la tabla de particiones borra LittleFS; haz copia de las imagenes antes del primer flash.
- Tras el primer flash, las actualizaciones OTA no borran las imagenes.

## Imagenes

- Formatos: `.jpg`, `.jpeg`, `.png`, `.gif`.
- Se guardan en `/images` de LittleFS (~10 MB).
- Recomendado 480x480. Las JPEG grandes se reducen; PNG/GIF se centran y recortan. Los PNG de hasta 1920 px se escalan para caber; la web convierte JPG/PNG a 480 px y formato compatible al subirlos (el JPG progresivo no se decodifica directamente). Los GIF de hasta 2048 px de ancho se decodifican (se recorta el centro a 480x480).
- Los GIF se componen frame a frame (transparencia y disposal) y se vuelcan al panel sincronizados con VSYNC.
- Visor: anterior / play-pausa / siguiente / atras.
- Los controles del visor se ocultan solos a los 2,5 s; un toque sobre la imagen los vuelve a mostrar.
- Las imagenes (estaticas y GIF) avanzan solas cada `slideSec` segundos (por defecto 10; 0 desactiva).
- Rotacion de pantallas Clima > Cripto > Imagenes configurable desde la pantalla o la web.
- Al entrar automaticamente en Imagenes se abre una foto a pantalla completa; cada vuelta empieza por la siguiente.
- **Subida**: el archivo se recibe en PSRAM (hasta 6 MB) y solo al final se escribe en LittleFS en bloques de 4 KB desde RAM interna. Durante esa escritura la retroiluminacion se apaga para evitar tearing; el parpadeo dura lo que tarde la escritura.

## API

| Metodo | Ruta | Descripcion |
|---|---|---|
| GET | `/api/status` | estado, clima, cripto y monitor IA (`ai_push`, `ai_push_events`) |
| GET | `/api/ai-push` | diagnostico del push SSE: conectado, eventos procesados y antiguedad |
| GET | `/api/firmware` | version, particion activa, slot OTA y tamano |
| POST | `/firmware` | subir firmware `.bin` (multipart, campo `firmware`) |
| GET/POST | `/api/config` | leer/guardar configuracion |
| GET | `/api/geocode?city=...` | buscar coordenadas |
| GET | `/api/files` | listar imagenes |
| GET | `/api/image?name=...` | ver una imagen o GIF de LittleFS |
| POST | `/upload` | subir imagen (multipart, campo `file`) |
| POST | `/api/delete?name=...` | borrar imagen |
| GET | `/api/show?name=...` | abrir imagen en el visor |
| GET | `/api/close` | cerrar visor |
| GET | `/api/next` / `/api/prev` | siguiente / anterior imagen |
| GET | `/api/tab?n=0..4` | cambiar pagina (0 Clima, 1 Cripto, 2 Imagenes, 3 IA, 4 Ajustes); `&r=0..3` fija el rango de la grafica |
| GET | `/api/theme?light=0/1` | cambiar el tema de la pantalla (persistente) |
| GET | `/api/history?id=...&r=0..3` | historico de precio y volumen (64 puntos) para la web |
| GET | `/api/screenshot` | generar captura en PSRAM (sin escribir flash) |
| GET | `/api/brightness?v=5..100[&save=1]` | cambiar el brillo; `save=1` lo persiste |
| GET | `/screenshot.bmp` | descargar la captura actual (se genera al pedirla) |
| GET | `/api/wifiscreen` | abrir el teclado WiFi en el panel |
| POST | `/api/wifi` | `{"ssid":"...","pass":"..."}` o `{"forget":true}` |
| GET | `/api/wifi/scan` | inicia el escaneo o devuelve la cache (`?force=1` fuerza uno nuevo) |
| GET | `/api/wifi/scan/result` | resultado del escaneo (`running:true` mientras busca) |
| POST | `/api/reboot` | reiniciar |

Los endpoints de prueba `/api/ai/test` y `/api/debug` estan deshabilitados por ahora.

## Configuracion

Valores por defecto en `include/config.h`:

- Ciudad: San Salvador (lat 13.6893, lon -89.1871, UTC-6, `America/El_Salvador`).
- Monedas: `bitcoin,ethereum,solana`, divisa `eur`.
- Clima cada 10 min, cripto cada 120 s, imagenes cada 10 s y pantallas cada 30 s.
- IA: push SSE permanente; respaldo por sondeo 2 s / 10 s / 60 s.

La configuracion real se guarda en `/config.json` y se edita desde la web.

## Notas tecnicas

- El panel RGB usa **un unico framebuffer en PSRAM**. Los GIF se vuelcan directamente al panel entre las barras del visor y sincronizados con el callback de frame del LCD para evitar tearing.
- La escritura en flash bloquea PSRAM; por eso las subidas se guardan primero en PSRAM y la flash se escribe con la retroiluminacion apagada.
- La captura de pantalla se genera en PSRAM y se sirve en streaming: no escribe en LittleFS (antes eran 691 KB y ~8 s de flash, con riesgo de reinicio por consumo).
- El brillo usa PWM real a 600 Hz de 100 % a 40 % (la frecuencia de los demos del fabricante); por debajo, el PWM se queda en el suelo y el contenido se atenua con un overlay LVGL. Los GIF se atenuan en el volcado directo con tablas R/G/B en RAM interna, siguiendo el alfa del overlay y manteniendo VSYNC (sin temblor). Las subidas apagan la luz temporalmente y restauran el brillo configurado.
- `Arduino_GFX` esta parcheado en `lib/` con `setFrameDoneCallback()` para la sincronizacion VSYNC.
- La UI usa texto ASCII en pantalla: las fuentes Montserrat incluidas solo traen ASCII + simbolos.
- OTA dual app0/app1; el slot inactivo se sobrescribe en cada subida.
- Limite de subida: 6 MB por archivo.

## Git

- `main`: versiones estables; solo recibe merges (`--no-ff`), nunca commits directos.
- `feat/<scope>`, `fix/<scope>`, `docs/<scope>`, `refactor/<scope>`, `chore/<scope>`: cambios.
- Commits con **Conventional Commits**.
- Detalles en [CONTRIBUTING.md](CONTRIBUTING.md) y [CHANGELOG.md](CHANGELOG.md).

## Librerias de terceros

- [LVGL](https://lvgl.io) 8.3.9 (MIT).
- [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) 1.2.9 (MIT), con parche local.
- [ArduinoJson](https://arduinojson.org) 6.17.2 (MIT).
- [JPEGDEC](https://github.com/bitbank2/JPEGDEC), [PNGdec](https://github.com/bitbank2/PNGdec), [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) (Apache-2.0). AnimatedGIF con `MAX_WIDTH` ampliado a 2048.
- Driver `Touch_GT911` del fabricante.
