# Decimales del clima (`f°`)

## Sintoma

La pantalla mostraba `f°` en vez de `32°`, `Sensacion f°`, `f km/h` y `f° / f°` en la prevision.

## Causa

`lv_label_set_text_fmt()` usa el `printf` interno de LVGL. En esta configuracion
`LV_SPRINTF_USE_FLOAT` esta desactivado, asi que `%.0f` no se interpreta: el caracter `f`
sale literal y el numero se pierde.

## Solucion

Formatear con el `snprintf` de la libreria C (que si soporta floats) en un buffer local y
usar `lv_label_set_text()`:

```c
char buf[40];
snprintf(buf, sizeof(buf), "%.0f\xC2\xB0", w.temp);
lv_label_set_text(wxTemp, buf);
```

Se aplico a temperatura, sensacion, viento y maximas/minimas de la prevision.
Tambien se anadio un fallback de `epoch` cuando NTP aun no ha sincronizado, para que
`Actualizado` muestre la hora.

## Verificacion

Captura `docs/screenshots/clima.png`: `32°`, `Sensacion 34°`, `40 %`, `11 km/h`,
prevision `32° / 22°` y `Actualizado 12:17`.

## Archivos

- `src/ui.cpp` (`updateWeather`, `updateClock`).
