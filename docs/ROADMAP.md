# Estado y pendientes

Ultima actualizacion: **2026-12-12**<br>
Rama activa: **`main`** (release 1.7.2)<br>
Version estable: **1.7.2** (tag `v1.7.2`)<br>
Version anterior: **v1.7.1**

Este documento es la vista rapida del proyecto. El detalle de cambios ya
publicados vive en [CHANGELOG.md](../CHANGELOG.md); las decisiones tecnicas,
en [ARCHITECTURE.md](ARCHITECTURE.md); el sistema visual y las reglas de
interaccion, en [DESIGN.md](DESIGN.md).

## Estado actual

La fase 2 (UI Aurora) esta funcional y flasheada en la placa:

- Panel web Aurora con tema oscuro/claro.
- Pantalla 480x480 con dock inferior y ajustes tactiles.
- Clima, cripto, galeria, visor y teclado WiFi rediseñados.
- Rotacion automatica de pantallas e imagenes.
- OTA dual app0/app1 desde la web.
- Grafica de cripto en pantalla y web, con 24H / 7D / 30D / 1A y volumen.
- WiFi con reconexion automatica, espera creciente y reintentos pausados mientras hay un cliente en el AP.
- Monitor IA casi en vivo con push SSE (`/events`) y respaldo por sondeo; puente 1.3.0.

## Hecho

### Firmware y sistema

- [x] Tabla de particiones OTA dual: `ota_0` 3 MB, `ota_1` 3 MB, LittleFS ~9.9 MB.
- [x] Subida OTA por streaming desde la web (`/api/firmware`, `/firmware`).
- [x] Cambio de slot app0/app1 probado por HTTP.
- [x] Recuperacion por USB-C documentada; sin recovery WiFi ni rollback visible.
- [x] WiFi AP+STA, credenciales en NVS, mDNS y reconexion cada 20 s.
- [x] `/config.json` en LittleFS para ciudad, monedas, divisa, intervalos y rotacion.

### Pantalla 480x480

- [x] Dock inferior: Clima / Cripto / Imagenes / IA / Ajustes.
- [x] Clima actual, sensacion, humedad, viento y prevision de 3 dias.
- [x] Cripto: una moneda con grafica; 2-5 monedas con lista y detalle al tocar.
- [x] Grafica con linea verde/roja, degradado, referencia inicial, ejes y volumen.
- [x] Rangos 24H / 7D / 30D / 1A, 64 puntos y cache del ultimo historico.
- [x] Galeria 2x2, visor inmersivo, controles auto-ocultos y soporte GIF.
- [x] Rotacion de imagenes y de pantallas, persistida y configurable.
- [x] Teclado WiFi tactil y pantalla de ajustes con estado/version/reinicio.
- [x] Tema claro/oscuro persistente desde Ajustes y por `/api/theme`.

### Web

- [x] Panel Aurora con navegacion, tema persistente y responsive.
- [x] Dashboard con tarjetas de clima, mercado, galeria y sistema.
- [x] Pagina Clima con clima actual, sensacion, humedad, viento y prevision de 3 dias.
- [x] Configuracion de clima, cripto, WiFi y rotaciones.
- [x] Mercado cripto actual y confirmacion real de actualizacion.
- [x] Grafica historica con selector de moneda/rango, ejes, referencia, precio actual y volumen.
- [x] Cache de grafica por moneda/rango durante 2 minutos.
- [x] Subida/borrado de imagenes, miniaturas (`/api/image`) y captura de pantalla.
- [x] Estado del sistema, OTA y guia de recuperacion USB.

### Documentacion

- [x] `README.md` con funciones, hardware, estructura, uso y API.
- [x] `docs/ARCHITECTURE.md` con arranque, modulos y flujo de datos.
- [x] `docs/ROADMAP.md` como unica lista de hecho/pendiente.
- [x] `docs/DESIGN.md` con tokens, componentes, LVGL y reglas de interaccion.
- [x] `docs/fixes/` con notas de correcciones tecnicas.
- [x] Sistema de diseño rescatado del prototipo y actualizado a las decisiones reales.

### QA visual

- [x] Pantalla: clima, cripto, lista de 5 monedas, imagenes, ajustes y teclado WiFi.
- [x] Visor con JPG 480x480, GIF y controles.
- [x] Web: dashboard, clima, cripto, imagenes, ajustes y firmware.
- [x] Tema claro en pantalla y web.
- [x] Responsive web comprobado a 390 px (navegacion, dashboard, cripto y grafica).
- [x] Corregidos: "1 moneda", ayuda de Imagenes, bordes del tema claro, etiquetas del visor, horas 24H y bloque "Ir a" redundante.
- [x] Prevision: 3 dias siguientes sin repetir hoy; mas separacion sobre las tarjetas.
- [x] Ciudad por defecto San Salvador.
- [x] Barra superior limpia: sin engranaje ni boton de tema; Ajustes queda en el dock y el tema en Ajustes > Interfaz.
- [x] Barra superior: solo hora y WiFi con arco + 4 barras de señal; sin ciudad ni IP.
- [x] Web separada en HTML, CSS y JS (`webui_html.h`, `webui_css.h`, `webui_js.h`).
- [x] Detalle de cripto confirmado con toque fisico en la placa.

### Correcciones relevantes

- [x] 30D no mostraba historico: se usa `interval=daily` (31 puntos).
- [x] Historico CoinGecko descargado a buffer PSRAM para no fragmentar el heap TLS.
- [x] Historicos de web y pantalla separados; pueden usar rangos distintos.
- [x] Peticiones de historico espaciadas 8 s y reintentos con espera.
- [x] WiFi arranca solo tras OTA/reinicio usando credenciales guardadas.
- [x] Escaneo WiFi asincrono en pantalla y web; ya no falla cuando la red guardada no esta cerca.
- [x] Web de configuracion fluida con el AP activo: reintentos STA con espera creciente y pausa con cliente AP.
- [x] Compilacion en Linux (`Esp.h`) y puerto serie multiplataforma.
- [x] GIF de hasta 2048 px de ancho (diamond.gif era 594x594) se decodifican y recortan al centro.
- [x] Visor GIF sin franjas congeladas al ocultar los controles; captura desde el framebuffer del panel.
- [x] Panel web: captura en PSRAM (sin escrituras flash), guardas contra polling solapado y backoff de cripto.
- [x] UI web: inputs de archivo personalizados y selector de monedas populares (max. 5, con orden).
- [x] Progreso de subida por bytes en imagenes/firmware, con estado de guardado en flash y boton bloqueado.
- [x] PNG de hasta 1920 px escalado a 480; conversion web de JPG/PNG a 480 px baseline/no entrelazado; GIF atenuados en volcado directo VSYNC.
- [x] Brillo con PWM real a 600 Hz de 100 % a 40 % (frecuencia de los demos del fabricante) y overlay LVGL por debajo del 40 %, slider fino en panel y web, persistente; los GIF se atenuan en el volcado directo con VSYNC (sin temblor) siguiendo el alfa del overlay.
- [x] Scrollbars web con estilo Aurora (Chromium/WebKit y Firefox).
- [x] Grafica con color correcto y linea punteada del precio inicial.
- [x] Confirmacion de guardado de cripto en la web.
- [x] Pantalla WiFi del panel: feedback de conexion con panel de exito, tecla de teclado funcional, tecla de confirmacion para conectar y boton Olvidar red.
- [x] Monitor IA con UI Aurora (tarjetas, actividad filtrada, modal de aprobacion con riesgo), sesiones activas de OpenCode y Claude Code, permisos, preguntas, badge en el dock y puente Python con token para Windows/Linux.
- [x] Push SSE casi en vivo: `GET /events` en el puente, tarea `aiPush` en la placa, coalescido, refresco cada 4 s, reconexion con backoff y vuelta al sondeo si cae. Latencia medida p95 <150 ms en LAN.
- [x] Adaptador Claude Code para el monitor IA con hooks HTTP (`PermissionRequest` y `AskUserQuestion`).

## Pendiente

### Pulido / opcional

- [ ] Pulido visual opcional: iconos, tipografia y arte del clima.
      No planificado por ahora.
- [ ] Cache de historico por rango tambien en la pantalla (la web ya cachea).
- [ ] Sparklines en la lista de 2-5 monedas.
- [ ] Cache servidor por moneda/rango para reducir aun mas las peticiones a CoinGecko.
- [ ] Verificacion SHA256 en OTA y, opcionalmente, token de subida.
- [ ] Revisar estabilidad electrica: hubo reinicios bajo carga intensa por USB. Mitigado en parte: la captura ya no escribe en flash y las subidas avisan de usar 5V/2A.

### Cierre de fase

- [x] Subir version a 1.3.0.
- [x] Actualizar capturas y documentacion final.
- [x] Merge de `feat/ui-aurora` a `main`.
- [x] Crear tag `v1.2.0`.
- [x] Definir version del siguiente release: 1.3.0.
- [x] Verificar en placa el paquete de mejoras (brillo 600 Hz, escaneo WiFi, PNG grandes, conversion de subidas).
- [x] Crear tag `v1.3.0`.
- [x] Decidir version del siguiente release: 1.4.0 para el monitor IA y los fixes WiFi.
- [x] Subir version a 1.4.0.
- [x] Crear tag `v1.4.0`.
- [x] Corregir fallo TLS de clima/cripto tras usar el monitor IA.
- [x] Integrar los cambios posteriores a 1.4.0 (Claude, spans, dock).
- [x] Probar 1.5.0 en placa (clima/cripto + IA).
- [x] Crear tag `v1.5.0` y publicar.
- [x] Anadir PIN de IA y corregir memoria TLS/tearing (1.6.0).
- [x] Probar 1.6.0 en placa (clima/cripto + PIN).
- [x] Crear tag `v1.6.0` y publicar.
- [x] Anadir push SSE al monitor IA con respaldo por sondeo (1.7.0).
- [x] Probar 1.7.0 en placa: latencia, caida/reconexion del puente y soak de 12 min.
- [x] Crear tag `v1.7.0` y publicar.
- [x] Corregir el teclado de respuesta libre y unificar el lanzador del puente (1.7.1).
- [x] Crear tag `v1.7.1` y publicar.
- [x] Corregir los permisos de OpenCode que desaparecian y daban 404 al responder (1.7.2).
- [x] Crear tag `v1.7.2` y publicar.

## Fuera de alcance

- microSD (la placa la tiene, la app no la usa).
- Rollback OTA visible.
- Recovery por WiFi.
- Autenticacion general del panel; solo se valoraria para OTA.

## Limitaciones conocidas

- CoinGecko gratuito limita peticiones. La UI muestra un aviso y permite reintentar.
- El volumen de CoinGecko es una aproximacion visual, no el volumen por intervalo exacto de CoinMarketCap.
- El panel web y OTA no tienen autenticacion; usar solo en red local.
- La placa puede reiniciarse bajo carga intensa si la alimentacion USB es justa. Usa una fuente de 5V/2A o un hub alimentado, sobre todo al subir imagenes/firmware.

## Siguiente paso recomendado

Release 1.7.2 cerrada con el push SSE del monitor IA, el teclado de respuesta libre corregido, los permisos de OpenCode estables y un unico lanzador del puente. Siguiente: cache por rango, sparklines, SHA256/token OTA, estabilidad electrica y pulido visual.
