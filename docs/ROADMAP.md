# Estado y pendientes

Ultima actualizacion: **2026-12-06**  
Rama activa: **`feat/ui-aurora`** (`99781f6`)  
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

### Web

- [x] Panel Aurora con navegacion, dashboard inicial, tema persistente y responsive.
- [x] Configuracion de clima, cripto, WiFi y rotaciones.
- [x] Mercado cripto actual y confirmacion real de actualizacion.
- [x] Grafica historica con selector de moneda/rango, ejes, referencia, precio actual y volumen.
- [x] Cache de grafica por moneda/rango durante 2 minutos.
- [x] Subida/borrado de imagenes y captura de pantalla.
- [x] Estado del sistema, OTA y guia de recuperacion USB.

### Documentacion

- [x] `README.md` con funciones, hardware, estructura, uso y API.
- [x] `docs/ARCHITECTURE.md` con arranque, modulos y flujo de datos.
- [x] `docs/ROADMAP.md` como unica lista de hecho/pendiente.
- [x] `docs/DESIGN.md` con tokens, componentes, LVGL y reglas de interaccion.
- [x] `docs/fixes/` con notas de correcciones tecnicas.
- [x] Sistema de diseño rescatado del prototipo y actualizado a las decisiones reales.

### Correcciones relevantes

- [x] 30D no mostraba historico: se usa `interval=daily` (31 puntos).
- [x] Historico CoinGecko descargado a buffer PSRAM para no fragmentar el heap TLS.
- [x] Historicos de web y pantalla separados; pueden usar rangos distintos.
- [x] Peticiones de historico espaciadas 8 s y reintentos con espera.
- [x] WiFi arranca solo tras OTA/reinicio usando credenciales guardadas.
- [x] Grafica con color correcto y linea punteada del precio inicial.
- [x] Confirmacion de guardado de cripto en la web.

## Pendiente

### Prioridad alta

- [ ] **Dashboard web completo**: tarjetas reales de clima, mercado, galeria y sistema.
      Ahora hay hero, tabla de estado y accesos rapidos.
- [ ] **Clima en la web**: mostrar clima actual y prevision, no solo el formulario.
- [ ] **QA visual completa**:
      - Las 4 paginas de la pantalla a 480x480.
      - Lista de 5 monedas con scroll.
      - Teclado WiFi, visor con imagenes grandes y GIF.
      - Web en escritorio, movil y tema claro.
      - Ajustar desbordes, tamanos y textos.

### Decision abierta

- [ ] **Tema claro en la pantalla 480x480**.
      La web ya lo tiene. En LVGL los colores estan fijos y requiere reaplicar
      estilos o reconstruir paginas. Confirmar si se quiere antes de hacerlo.

### Pulido / opcional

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

## Siguiente paso recomendado

1. Dashboard web + clima actual/prevision.
2. QA visual de pantalla y web.
3. Decidir tema claro de la pantalla.
4. Cerrar version, merge y tag.
