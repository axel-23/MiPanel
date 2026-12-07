# La lista de WiFi no se actualizaba

## Sintoma

Tras guardar una red y alejarse de ella, la pantalla **Configurar WiFi** no
mostraba las redes disponibles (o mostraba "No se encontraron redes") y no
habia forma de elegir otra red. La web solo permitia escribir el SSID a mano.
Ademas, con el AP de configuracion la web cargaba lenta.

## Causa

1. `wifiScan()` era bloqueante y se llamaba desde un evento de LVGL. En modo
   AP+STA, si el driver estaba intentando conectar a la red guardada (que ya
   no estaba cerca), `esp_wifi_scan_start()` fallaba con
   `ESP_ERR_WIFI_STATE`. Arduino devuelve `WIFI_SCAN_FAILED` (-2) y el codigo
   lo trataba como `0` redes, sin distinguir el error. El boton volvia a
   fallar mientras hubiera un intento de conexion en curso.
2. `wifiLoop()` lanzaba `WiFi.begin()` cada 20 s para siempre. Cada intento
   sintoniza canales y corta brevemente el AP; con un cliente conectado a la
   web de configuracion, la carga se entrecortaba. Por eso la web "iba lenta".
3. El estado de la pantalla WiFi se reescribia cada vuelta de `uiLoop()`, de
   modo que "Buscando redes..." desaparecia al instante.
4. La web no tenia endpoint de escaneo ni selector de redes.

## Solucion

- Escaneo en una tarea FreeRTOS propia con `WiFi.scanNetworks` bloqueante
  (150 ms/canal, hasta 10 s de espera): no bloquea LVGL ni el servidor web y
  evita el timeout de 6 s que aplica `scanComplete()` en modo asincrono.
- Antes de escanear se cancela el intento de conexion STA en curso; despues no
  se reanuda de inmediato (eso mantenia el AP caido). `wifiLoop` lo reintenta
  con espera creciente y solo cuando el AP esta estable.
- La pantalla WiFi escanea automaticamente al abrirse, reutiliza la cache si es
  reciente (<15 s) y muestra un mensaje de error con opcion de reintentar.
- La web inicia el escaneo en segundo plano y **consulta el resultado** con
  reintentos: el escaneo pausa el AP y puede perder la conexion HTTP que lo
  pidio. Los resultados se guardan en cache hasta 2 min y se deduplican por SSID.
- Endpoints `GET /api/wifi/scan` (`?force=1`) y `GET /api/wifi/scan/result`,
  y selector **Redes cercanas** en Ajustes > WiFi del panel web.
- Reconexion STA con espera creciente (20 s hasta 5 min) y pausada mientras
  haya un cliente conectado al AP. Al entrar un cliente nuevo se cancela un
  intento STA ya en curso para que la primera carga de la web no se corte.
  `WiFi.setAutoReconnect(false)` para que el driver no compita con esa logica.
- Al elegir otra red se limpia la contrasena anterior.

## Verificacion

- `pio run` compila en Linux.
- Con la red guardada fuera de alcance, la pantalla lista 12-26 redes al
  abrirse y el boton Buscar las actualiza.
- `/api/wifi/scan?force=1` responde en menos de 1 s; el sondeo obtiene las
  redes en ~2-3 s (17 redes en la prueba) aunque el AP se corte al escanear.
- `GET /api/wifi/scan` con cache responde en ~0.08 s.
- El HTML principal carga en 0.1-0.4 s con un cliente conectado al AP (antes
  tardaba 2-6 s por los reintentos STA y el escaneo bloqueante).
- El escaneo lanzado desde la pantalla tambien llena la cache que usa la web.

## Archivos

- `src/wifi_manager.cpp`, `include/wifi_manager.h`
- `src/ui.cpp`
- `src/webui.cpp`, `src/webui_html.h`, `src/webui_js.h`
