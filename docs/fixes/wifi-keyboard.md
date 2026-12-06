# Teclado WiFi fuera de pantalla

## Sintoma

En `Configurar WiFi` no aparecia el teclado tactil para escribir la contrasena.

## Causa

`lv_keyboard_create()` crea el teclado alineado a `LV_ALIGN_BOTTOM_MID`.
Despues se posicionaba con `lv_obj_set_pos(wifiKb, 0, 300)`, pero en un objeto alineado
`lv_obj_set_pos()` actua como offset sobre la alineacion existente:

```
y = (480 - 180) + 300 = 600
```

El teclado quedaba en `y=600`, fuera de la pantalla de 480 px.

## Solucion

- Posicionar con alineacion explicita: `lv_obj_align(wifiKb, LV_ALIGN_TOP_LEFT, 0, 300)`.
- Anadir `wifiShowKeyboard()` que:
  - quita `LV_OBJ_FLAG_HIDDEN`,
  - lo manda a primer plano,
  - enfoca el textarea,
  - vuelve a enlazar el teclado.
- Llamarlo al abrir la pantalla, al tocar una red y al pulsar el textarea.
- Forzar visibilidad cada segundo mientras la pantalla WiFi esta activa.

## Verificacion

Captura `docs/screenshots/wifi-keyboard.png`: teclado visible en la mitad inferior y campo de contrasena enfocado.

## Archivos

- `src/ui.cpp` (`buildWifiScreen`, `wifiShowKeyboard`, `cbWifiPass`, `uiShowWifi`, `uiLoop`).
