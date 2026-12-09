# Teclado WiFi sin feedback y tecla de teclado inutil

## Sintoma

- Al conectar a una red, la contrasena seguia en el campo y el unico indicio
  de exito era ver la IP asignada.
- La tecla del teclado con el icono de teclado no hacia nada.
- No habia forma de olvidar la red guardada desde la pantalla del panel.

## Causa

- La tecla `LV_SYMBOL_KEYBOARD` de LVGL envia `LV_EVENT_CANCEL` para cerrar el
  teclado, pero la pantalla no escuchaba ese evento. Ademas `uiLoop` forzaba el
  teclado visible en cada ciclo, asi que cualquier intento de ocultarlo se
  deshacia.
- La pantalla solo actualizaba la linea de estado; no limpiaba la contrasena ni
  tenia un estado de exito/error. La tecla de confirmacion (`LV_SYMBOL_OK`)
  tampoco tenia manejador.
- El panel no exponia `wifiForget()`, aunque la web ya tenia "Olvidar red".

## Solucion

- Estado de la pantalla: IDLE, CONNECTING, SUCCESS y ERROR.
- Al conectar: panel verde con check, red, IP y senal; se limpia la contrasena,
  se oculta el teclado y el boton queda en "Conectado".
- Si falla tras 20 s: mensaje rojo, se conserva la contrasena y vuelve el teclado.
- La tecla del icono de teclado oculta el teclado; se vuelve a mostrar al tocar
  la contrasena. La tecla de confirmacion inicia la conexion.
- Boton "Olvidar red" en el panel; usa `wifiForget()`.
- `wifiConnectedSsid()` devuelve la red realmente conectada para no confundirla
  con la red guardada.

## Verificacion

- La tecla de teclado oculta y muestra el teclado.
- "Olvidar red" borra las credenciales y desconecta.
- Al reconectar aparece el panel verde, se limpia la contrasena y se oculta el
  teclado.
- Build y subida por COM5 sin errores.

## Archivos

- `src/ui.cpp` (estado WiFi, panel de exito, teclado y boton Olvidar red).
- `src/wifi_manager.cpp` / `include/wifi_manager.h` (`wifiConnectedSsid`).
