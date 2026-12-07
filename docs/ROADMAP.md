# Estado y pendientes

Ultima actualizacion: **2026-12-06**  
Rama activa: **`feat/ui-aurora`** (`8763cb7`)  
Base estable: **`main`** (`4831df6`, tag `v1.1.0`)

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
- WiFi con reconexion automatica y reintentos.

## Hecho

### Firmware y sistema

- [x] Tabla de particiones OTA dual: `ota_0` 3 MB, `ota_1` 3 MB, LittleFS ~9.9 MB.
- [x] Subida OTA por streaming desde la web (`/api/firmware`, `/firmware`).
- [x] Cambio de slot app0/app1 probado por HTTP.
- [x] Recuperacion por USB-C documentada; sin recovery WiFi ni rollback visible.
- [x] WiFi AP+STA, credenciales en NVS, mDNS y reconexion cada 20 s.
- [x] `/config.json` en LittleFS para ciudad, monedas, divisa, intervalos y rotacion.

### Pantalla 480x480

- [x] Dock inferior: Clima / Cripto / Imagenes / Ajustes.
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
- [x] Web separada en HTML, CSS y JS (`webui_html.h`, `webui_css.h`, `webui_js.h`).
- [x] Detalle de cripto implementado (render, historial y boton volver).
- [ ] Confirmar el detalle de cripto con un toque fisico en la placa; no se puede inyectar desde remoto.

### Correcciones relevantes

- [x] 30D no mostraba historico: se usa `interval=daily` (31 puntos).
- [x] Historico CoinGecko descargado a buffer PSRAM para no fragmentar el heap TLS.
- [x] Historicos de web y pantalla separados; pueden usar rangos distintos.
- [x] Peticiones de historico espaciadas 8 s y reintentos con espera.
- [x] WiFi arranca solo tras OTA/reinicio usando credenciales guardadas.
- [x] Grafica con color correcto y linea punteada del precio inicial.
- [x] Confirmacion de guardado de cripto en la web.

## Pendiente

### Pulido / opcional

- [ ] Paridad visual alta con el demo (iconos, tipografia, arte del clima).
      Evaluacion y plan en [OPTIONAL-UI-PARITY.md](OPTIONAL-UI-PARITY.md).
      No planificado por ahora.
- [ ] Cache de historico por rango tambien en la pantalla (la web ya cachea).
- [ ] Sparklines en la lista de 2-5 monedas.
- [ ] Cache servidor por moneda/rango para reducir aun mas las peticiones a CoinGecko.
- [ ] Verificacion SHA256 en OTA y, opcionalmente, token de subida.
- [ ] Revisar estabilidad electrica: hubo reinicios bajo carga intensa por USB.
- [ ] Capturas nuevas del README y revision de textos.

### Cierre de fase

- [ ] Subir version.
- [ ] Actualizar capturas y documentacion final.
- [ ] Merge de `feat/ui-aurora` a `main`.
- [ ] Crear tag de release.

## Fuera de alcance

- microSD (la placa la tiene, la app no la usa).
- Rollback OTA visible.
- Recovery por WiFi.
- Autenticacion general del panel; solo se valoraria para OTA.

## Limitaciones conocidas

- CoinGecko gratuito limita peticiones. La UI muestra un aviso y permite reintentar.
- El volumen de CoinGecko es una aproximacion visual, no el volumen por intervalo exacto de CoinMarketCap.
- El panel web y OTA no tienen autenticacion; usar solo en red local.
- La placa puede reiniciarse bajo carga intensa si la alimentacion USB es justa.
- La confirmacion tactil del detalle de cripto requiere tocar la placa; no hay inyeccion remota.

## Siguiente paso recomendado

1. Revisar el tema claro en la placa y elegir el tema por defecto.
2. Cerrar version, capturas, merge y tag.
3. Opcional: cache por rango, sparklines, SHA256/token OTA y estabilidad electrica.
