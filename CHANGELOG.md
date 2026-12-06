# Changelog

Todos los cambios relevantes de MiPanel se documentan aqui.
Formato basado en [Keep a Changelog](https://keepachangelog.com/es/1.1.0/)
y versionado [SemVer](https://semver.org/lang/es/).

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
