# Changelog

Todos los cambios relevantes de MiPanel se documentan aqui.
Formato basado en [Keep a Changelog](https://keepachangelog.com/es/1.1.0/)
y versionado [SemVer](https://semver.org/lang/es/).

## [Unreleased]

## [1.7.2] - 2026-12-12

### Fixed

- Los permisos de OpenCode desaparecian a los pocos segundos y responder daba 404: el reconciliador borraba el permiso cuando una consulta REST no lo listaba, aunque el SSE si lo hubiera anunciado. Ahora se conserva una ventana de gracia de 5 min y solo se elimina con `permission.replied`, al responder o al caducar.

### Changed

- Puente 1.3.1: registra en el log los permisos de OpenCode creados, respondidos y caducados.

## [1.7.1] - 2026-12-12

### Fixed

- El teclado de respuesta libre de las preguntas IA no aparecia: LVGL crea el teclado alineado abajo y el offset de 190 px lo dejaba en `y=390` dentro de un modal de 380 px. Ahora se alinea explicitamente arriba y se enfoca/invalida al mostrarlo.

### Changed

- Un unico lanzador `run_bridge.py` en la raiz sustituye a `run.bat`/`run.sh`: detecta Windows/Linux/macOS, localiza `bridge.py`, crea `bridge.json` si falta y reutiliza la deteccion de `opencode`/`opencode-cli` del puente.

## [1.7.0] - 2026-12-11

### Added

- Push SSE casi en vivo entre el puente y el panel: `GET /events` en el puente y una tarea `aiPush` en la placa que mantiene la conexion sin tocar LVGL. Los permisos y preguntas aparecen en ~90 ms (p50) / ~110 ms (p95) en LAN, frente a hasta 2 s con la pestana IA abierta y 10 s en segundo plano.
- El puente envia el estado al conectar, en cada cambio (coalescido) y un refresco cada 4 s para mantener edades y detectar conexiones muertas; admite hasta 2 clientes SSE.
- `/api/status` incluye `ai_push` y `ai_push_events`; nuevo `GET /api/ai-push` con una respuesta minima para diagnosticar la conexion y la antiguedad del ultimo evento.
- El puente registra en el log las conexiones SSE y las decisiones de permisos de Claude.

### Changed

- Con el push conectado, el monitor no sondea `/state` ni `/pending`. Si la conexion cae, vuelve automaticamente al sondeo anterior (2 s / 10 s / 60 s).
- El puente pasa a la version 1.3.0.

## [1.6.0] - 2026-12-11

### Added

- PIN de acceso a la pestana IA (4-8 digitos), configurable desde Ajustes web y guardado en Preferences; se pide al entrar y no se devuelve en `/api/config`.

### Fixed

- Cripto y clima volvian a fallar con `esp-sha` tras el cambio que devolvio el bufer de dibujo a RAM interna. El bufer de dibujo se mantiene interno para evitar tearing y el heap de objetos de LVGL pasa a PSRAM, liberando RAM interna para TLS.
- Cripto con una sola moneda vuelve a actualizar al guardar; antes quedaba "Guardado, pero CoinGecko no responde" por el fallo de memoria.
- El detalle de IA limita los spans a 64 y vuelca el resto como texto plano para no agotar el heap de LVGL.
- Los saltos de linea entre spans se conservan; un titulo seguido de un bloque de codigo ya no se concatena.
- El detalle solo vuelve al inicio si el usuario estaba cerca del principio.
- Geocode usa un timeout de bloqueo TLS de 5 s para no retener el servidor web hasta 20 s.
- El historico de cripto se reintenta si el TLS estaba ocupado.

## [1.5.0] - 2026-12-10

### Added

- Adaptador Claude Code para el monitor IA con hooks locales: sesiones, permisos, preguntas, detalle, modelo y tokens desde el transcript.
- Instalador `tools/ai-bridge/install_claude_hooks.py` que mergea los hooks en `~/.claude/settings.json` y deja respaldo.
- El puente mezcla sesiones de OpenCode y Claude en el mismo `/state`; la UI del panel no cambia.
- El detalle de IA interpreta Markdown con colores para titulos, enfasis, codigo, enlaces, listas y tablas, usando un `lv_spangroup` para mantener el color inline aunque el texto se envuelva.
- Los formularios `multiselect` de OpenCode se pueden responder desde el panel enviando un array.

### Changed

- La pestana **IA** pasa al cuarto espacio del dock y **Ajustes** al quinto; el boton **Ver** queda junto a la etiqueta de respuesta.
- El panel muestra **Conectado** si hay OpenCode o Claude disponibles.
- Los tokens de la tarea y la velocidad `tok/s` del monitor IA se calculan como en OpenCode, descontando las esperas de herramientas.
- El detalle abierto se refresca cada 4 s y fuerza una consulta fresca al abrirlo.
- Se deshabilitan temporalmente los endpoints `/api/ai/test` y `/api/debug`; se quita el boton **Probar** de Ajustes web.

### Fixed

- Cripto y clima fallaban con `esp-sha: Failed to allocate buf memory` despues de usar el monitor IA; el boton **Actualizar** repetia "Error de red. Reintentando...". El bufer de dibujo LVGL pasa a PSRAM para liberar ~38 KB de RAM interna.
- El monitor IA libera el detalle y las sesiones al cerrar la hoja o salir de la pestana, y el documento JSON del detalle se libera al terminar la peticion.
- Las peticiones HTTPS de clima y cripto se serializan para no competir por buffers internos/DMA durante el handshake.
- Las peticiones HTTP del monitor IA cierran la conexion (`setReuse(false)` + `stop`) para no dejar sockets/buffers retenidos.
- El monitor IA no sondea el puente mientras hay un TLS en curso.
- Los acentos del detalle ya no salen como cuadros; el puente normaliza el texto a ASCII.
- La respuesta final muestra el texto real en lugar de `tool.success`.
- Un formulario `multiselect` ya no deja los botones bloqueados sin error ni detiene la sesion.
- Los fallos al responder permisos o formularios muestran un aviso en el panel.
- La respuesta de permisos reintenta con la clave `reply` en versiones nuevas de OpenCode.
- El detalle de Claude ya no mezcla los nombres de archivo con las etiquetas de color al ajustar lineas; ahora usa un `lv_spangroup` para colorear el texto inline con wrapping.
- El detalle con spans usa una altura calculada (maximo 2000 px) para evitar un bloqueo de layout de LVGL al abrirlo.
- El detalle vuelve al inicio al cambiar el texto para que la primera linea no quede cortada bajo la etiqueta de respuesta.
- Los bloques de codigo ya no muestran el encabezado `CODIGO <lenguaje>` y conservan sus saltos de linea dentro de un solo span.


## [1.4.0] - 2026-12-09

### Added

- Feedback de conexion en la pantalla WiFi del panel: al conectar aparece un panel verde con check, red, IP y senal; la contrasena se limpia y el teclado se oculta.
- Boton "Olvidar red" en la pantalla WiFi del panel para borrar las credenciales guardadas.
- Pestana **IA** en el panel: sesiones activas de OpenCode, tarea actual, cambio de sesion, permisos (permitir/siempre/denegar), preguntas con opciones o teclado y badge en el dock.
- Puente Python `tools/ai-bridge/` que lee OpenCode por `opencode-cli` (SSE + REST) y expone `/health`, `/state`, `/pending`, `/permission` y `/form` con token.
- Configuracion del puente (URL, token y avisos) en Ajustes web; el token se guarda en Preferences y no se devuelve en `/api/config`.
- Endpoint `/api/ai/test` para probar la conexion con el puente.
- UI/UX del monitor IA rediseñada con tarjetas Aurora, pill de estado, chips de sesion con punto, tarjeta de tarea, actividad filtrada y estados vacios/offline.
- Chips de sesion limitados a 3 (seleccionada + 2 con actividad mas reciente); el resto queda en la hoja **Lista**, con contador.
- La hoja **Lista** ordena pendiente primero, luego la seleccionada y despues por actividad reciente; muestra agente y antiguedad, se actualiza si llega estado nuevo y se desplaza a la sesion seleccionada.
- La tarjeta de sesion muestra fase (pensando, respondiendo, ejecutando, decidido, completada), vista corta del pensamiento/respuesta/comando, tiempo, tokens y agentes.
- Boton **Ver** con hoja de detalle: respuesta completa con scroll, contexto de la sesion y metricas. El detalle se pide al puente solo al abrirlo (`/detail`), no en cada sondeo.
- El puente calcula el nivel de riesgo del permiso y lo envia en `/pending`; la pantalla lo usa y conserva el calculo local como respaldo.
- Modal de aprobacion a pantalla completa con el comando en caja scrollable, nivel de riesgo, **Permitir / Siempre / Denegar** y doble confirmacion de **Siempre**; preguntas con opciones, si/no o teclado.
- Puente IA multiplataforma: `run.bat` en Windows, `run.sh` en Linux y deteccion de `opencode`/`opencode-cli` en rutas Windows/Linux.

### Changed

- La pagina IA se construye solo al abrirla y se libera al salir; el servicio del puente corre dentro de la tarea de clima para no quitar el bloque interno que necesitan los TLS de clima/cripto.
- La actividad del monitor muestra solo hitos (permisos, preguntas, herramientas, comandos y ejecuciones); los deltas de razonamiento/texto no llenan la lista.
- El puente sigue el ultimo mensaje de cada sesion (`/api/session/<id>/message?limit=3`) para fase, preview, agentes y detalle; `/state` incluye `project`, `phase`, `preview`, `previewKind`, `agents`, `tokens`, `elapsed` y `outcome`.
- La salida de `opencode-cli` se decodifica como UTF-8 (antes fallaba con caracteres fuera de cp1252 en Windows).

### Fixed

- La tecla con el icono de teclado no hacia nada: ahora oculta el teclado; se vuelve a mostrar al tocar la contrasena.
- La tecla de confirmacion del teclado WiFi ahora inicia la conexion.
- Si la conexion WiFi falla, tras 20 s se muestra un mensaje rojo y se conserva la contrasena para corregirla.
- El monitor IA mostraba "Sin configurar" cuando el puente estaba caido aunque la URL y el token estuvieran puestos; ahora muestra "Sin conexion".

## [1.3.0] - 2026-12-08

### Added

- Busqueda de redes WiFi en la web (`/api/wifi/scan` + `/api/wifi/scan/result`) con selector de redes, senal y tipo de seguridad; sondeo y cache para sobrevivir al corte del AP durante el escaneo.
- La pantalla tactil de WiFi busca redes automaticamente al abrirse.
- Selector de monedas populares en Cripto (chips, maximo 5; el orden marca la moneda principal).
- Inputs de archivo personalizados en Imagenes y Firmware, con nombre y tamano del archivo elegido.
- Motivo del ultimo reset en Ajustes (`reset_reason`).
- Progreso de subida por bytes en Imagenes y Firmware, con estado "Guardando en flash" y botones bloqueados durante la subida.
- Brillo de pantalla ajustable desde Ajustes del panel y de la web (PWM a 600 Hz + overlay, persistente).
- Scrollbars del panel web con estilo Aurora (WebKit/Chromium y Firefox).

### Fixed

- La pantalla WiFi no listaba redes cuando habia un intento de conexion STA en curso: el escaneo ahora es asincrono, cancela el intento, lo reanuda despues y distingue "sin redes" de error.
- La web de configuracion cargaba lenta con el AP activo: los reintentos STA usan espera creciente y se pausan mientras hay un cliente conectado al AP.
- El estado de la pantalla WiFi ya no se reescribe cada ciclo (el mensaje de busqueda se mantenia oculto).
- El panel web muestra el estado real de WiFi y la version del firmware en las tarjetas.
- La captura escribia 691 KB en LittleFS (~7,7 s) y podia reiniciar la placa con un assert de LittleFS. Ahora se genera en PSRAM y se sirve en streaming.
- El panel web podia dejar de actualizarse por peticiones de estado/listado apiladas; ahora hay guardas y timeout.
- Cripto reintentaba CoinGecko cada 3 s si fallaba; ahora respeta el intervalo configurado.
- Se elimina la captura antigua de LittleFS al arrancar (libera ~691 KB).
- En Imagenes (web y pantalla), el tamano de cada archivo va en una columna fija y queda alineado aunque cambie el nombre.
- Brillo: los intentos con PWM a 5 kHz y 150 Hz se apagaban en este lote. Ahora la retroiluminacion usa 600 Hz, la frecuencia de los demos del fabricante, con PWM real de 100 % a 40 %; por debajo el PWM se queda en el suelo y el contenido se atenua con un overlay LVGL. Slider fino en el panel (track 6 px, knob 12 px).
- Temblor al reproducir GIF con brillo <100: se repintaban via LVGL sin VSYNC. Ahora se atenuan en el volcado directo con tablas R/G/B en RAM interna y se mantiene la sincronizacion VSYNC. La LUT sigue el alfa del overlay, no el porcentaje, para no atenuar dos veces cuando el PWM ya actua.
- PNG de 1920 px y JPG progresivo fallaban con "Error al decodificar": PNGdec admite ahora hasta 1920 px, incluido RGBA, con escalado; la web convierte JPG/PNG a 480 px baseline/no entrelazado al subirlos (JPEGDEC no decodifica progresivos).
- `diamond.gif` y `minecraftdiamond.gif` (594x594) fallaban con "Error al decodificar": AnimatedGIF limitaba el ancho a 480 px. Ahora admite hasta 2048 px y se registra el codigo de error del decoder.
- Las franjas superior/inferior del GIF se quedaban congeladas al ocultarse los controles del visor; ahora se vuelca el canvas completo. La captura de pantalla lee el framebuffer real del panel e incluye los GIF.
- La cache del escaneo WiFi se escribe desde la tarea de escaneo y se lee desde UI/web: ahora esta protegida con mutex y la tarea usa 8 KB de pila.
- JPEG grandes se escalan en potencias de 2 para caber en 480x480 en lugar de recortarse por el centro.
- El slider de brillo de la web usa pasos de 1 % para coincidir con el valor real de la placa.

### Changed

- `platformio.ini` ya no fija `upload_port = COM5`; el puerto se detecta solo en Linux y Windows.
- Compilacion en Linux: `ESP.h` pasa a `Esp.h` (el sistema de archivos distingue mayusculas).
- Retroiluminacion a 600 Hz con PWM real de 100 % a 40 %; el overlay solo actua por debajo del 40 %.

## [1.2.0] - 2026-12-06

### Added

- Panel web Aurora con sidebar, dashboard, tema claro/oscuro y navegacion por secciones.
- Nueva UI de pantalla con dock inferior: Clima / Cripto / Imagenes / Ajustes.
- Pantalla de Ajustes con WiFi, rotacion de pantallas/imagenes, estado del sistema, version y reinicio.
- Visor inmersivo: controles auto-ocultos a los 2,5 s y toque para mostrarlos.
- Rotacion automatica de imagenes (incluye GIF) y rotacion Clima > Cripto > Imagenes.
- Al entrar en Imagenes por rotacion se abre una foto a pantalla completa y cada vuelta avanza.
- Configuracion `screenSec` y `slideSec` persistida y editable desde pantalla y web.
- Cripto con grafica para una sola moneda, rangos 24H/7D/30D/1A y cache de historico.
- Descarga de historico CoinGecko en tarea de red con parser en PSRAM y downsample a 64 puntos.
- La web muestra el mercado actual y confirma la actualizacion de cripto (o el reintento).
- Corregido el historico: el cuerpo `chunked` se descarga a un buffer PSRAM y se parsea alli con un documento de 128 KB.
- Detalle de cripto al tocar una fila en listas de 2-5 monedas, con boton de volver.
- Confirmacion real de actualizacion en la web mediante `crypto_seq` y tarjeta de mercado actual.
- Grafica de cripto estilo CoinMarketCap: 64 puntos, relleno degradado, referencia inicial, precio actual, ejes y volumen.
- La misma grafica en la web, con selector de moneda/rango y cache de 2 minutos; endpoint `/api/history`.
- Historico web separado del historico de la pantalla para que ambos puedan usar rangos distintos sin cancelarse.
- Reintento con espera de 30 s en la pantalla y 15 s en la web cuando CoinGecko limita las peticiones.
- El cuerpo `chunked` se descarga a un buffer en PSRAM y se parsea alli, evitando fragmentar el heap interno que necesita TLS.
- Las peticiones de historico se espacian 8 s para respetar el limite de la API gratuita de CoinGecko.
- La web cachea cada combinacion moneda/rango durante 2 minutos.
- Dashboard web con tarjetas de clima, mercado, galeria y sistema.
- Pagina Clima con clima actual y prevision de 3 dias, ademas del formulario.
- Endpoint `/api/image` para miniaturas de la galeria en la web.
- Carga inicial de la web secuencial para reducir picos de peticiones.
- Tema claro en la pantalla 480x480, con toggle en Ajustes y persistencia en `/config.json`.
- Endpoint `/api/theme` para cambiar el tema de la pantalla.
- QA visual: corregido "1 moneda", texto de ayuda de Imagenes, bordes del tema claro, etiquetas del visor y horas del grafico 24H.
- Eliminado el bloque "Ir a" del dashboard web, redundante con la navegacion.
- Prevision de clima: se muestran los 3 dias siguientes (Lun/Mar/Mie), sin repetir el dia actual.
- Ciudad por defecto San Salvador y zona horaria America/El_Salvador.
- La barra superior queda sin engranaje ni boton de tema; Ajustes sigue en el dock y el tema se cambia solo en Ajustes > Interfaz.
- Barra superior: solo hora y WiFi con arco + 4 barras de señal; sin ciudad ni IP. La IP completa queda en Ajustes y en la web.
- Detalle de cripto validado con toque fisico.
- Separado el panel web en `webui_html.h`, `webui_css.h` y `webui_js.h`, servidos como `/`, `/style.css` y `/app.js`.

### Fixed

- 30D no mostraba historico: CoinGecko devolvia ~74 KB (721 puntos); ahora se pide `interval=daily` (~3 KB, 31 puntos).
- La linea de la grafica usa verde o rojo segun el cambio del periodo, igual que el porcentaje.
- WiFi STA no arrancaba tras cargar firmware: se usan explicitamente las credenciales guardadas y se reintenta cada 20 s en lugar de rendirse a los 30 s.

### Changed

- El panel web se separa en `src/webui_html.h`, `src/webui_css.h` y `src/webui_js.h`, servidos como `/`, `/style.css` y `/app.js`.
- La navegacion de la pantalla pasa de tabview superior a dock inferior.
- Paginas de clima/cripto/imagenes reajustadas al area con dock.

## [1.1.0] - 2026-12-06

### Added

- Actualizacion OTA desde el panel web: `/api/firmware` y `/firmware`.
- Subida de firmware `.bin` por multipart, escritura directa con `Update` y reinicio.
- Tabla de particiones OTA dual: `app0` (ota_0) 3 MB y `app1` (ota_1) 3 MB.
- Tarjeta **Firmware OTA** en la web con version, particion activa, slot siguiente y progreso.

### Changed

- LittleFS queda en ~10 MB (antes ~11 MB) para dejar sitio a los dos slots OTA.
- Version de firmware `1.1.0`.
- Recuperacion sin recovery WiFi: si el OTA falla, usar USB-C con BOOT + RST.

### Notes

- El primer flash con la nueva tabla de particiones borra LittleFS.
- La web y la subida OTA no tienen autenticacion; usar solo en red local.

## [1.0.1] - 2026-12-06

### Fixed

- Subidas de imagenes de mas de 4 MB fallaban con `Archivo no valido o sin memoria`.
- La placa se reiniciaba al guardar un archivo grande porque se leia PSRAM mientras la
  cache estaba deshabilitada por la escritura de flash.
- Mensajes de error de subida ahora indican formato, tamano, PSRAM o fallo de LittleFS.

### Changed

- Limite de subida ampliado a **6 MB**.
- El buffer de subida se reserva de una vez con el `Content-Length`.
- La escritura a LittleFS se hace en bloques de 4 KB desde RAM interna.
- Nuevos campos de diagnostico en `/api/status`: `last_upload`, `last_upload_size`,
  `last_upload_error`, `upload_psram`.

## [1.0.0] - 2026-12-06

### Added

- App LVGL 8.3 para ESP32-S3 4848S040 con pantalla ST7701 y tactil GT911.
- Clima actual y prevision de 3 dias con Open-Meteo.
- Criptomonedas con precio y variacion 24 h de CoinGecko.
- Galeria de imagenes JPG/JPEG/PNG/GIF en LittleFS.
- Visor a pantalla completa con anterior, play-pausa y siguiente.
- Panel web de administracion: WiFi, ciudad, monedas, divisa, subida y borrado de imagenes.
- Captura de pantalla remota del panel.
- Configuracion WiFi por teclado tactil y por web.
- Particion propia: 5 MB app + ~11 MB LittleFS.

### Fixed

- El teclado LVGL de WiFi quedaba fuera de pantalla por la alineacion inferior.
- Los GIF mostraban estelas y fondos fantasma por composicion incorrecta de transparencia/disposal.
- El fondo de los GIF se pintaba verde por usar un color RGB de 24 bits como RGB565.
- Los GIF de pantalla completa temblaban por volcar el framebuffer sin sincronizacion VSYNC.
- La pantalla mostraba tearing durante la subida de imagenes por escrituras a flash.
- El clima mostraba `f°` porque el printf de LVGL no soporta floats.
- La etiqueta "Actualizado" no mostraba hora hasta la siguiente descarga.

### Changed

- Estructura PlatformIO estandar: `src/`, `include/`, `lib/`, `docs/`.
- LVGL se descarga con `lib_deps`; Arduino_GFX, decoders, ArduinoJson y Touch_GT911 se vendorizan en `lib/`.
- La subida se bufferiza en PSRAM y se guarda en flash con un parpadeo breve de retroiluminacion.
