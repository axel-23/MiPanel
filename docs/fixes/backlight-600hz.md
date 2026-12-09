# Brillo PWM que se apagaba por debajo del 100 %

## Sintoma

Al bajar el brillo desde Ajustes (panel o web), la retroiluminacion se apagaba,
parpadeaba o daba un salto raro. Con PWM a 5 kHz el problema aparecia por debajo
de ~85-95 % de duty; con 150 Hz la pantalla se quedaba apagada directamente.

## Causa

El driver de retroiluminacion del 4848S040 no sigue bien cualquier frecuencia.
El intento inicial uso 5 kHz y despues 150 Hz, pero los demos del fabricante
(`1_1_86switch_onoff` y `1_3_switch86_lvgl_music`) inicializan GPIO 38 con
`ledcSetup(0, 600, 8)` y `ledcWrite(0, 150)`: **600 Hz con ~58 % de duty**.
A 600 Hz el panel mantiene el PWM; a 5 kHz el filtro del driver no reproduce
bien los duty bajos y a 150 Hz la salida se corta.

## Solucion

- `BL_LEDC_FREQ` pasa a **600 Hz**.
- De 100 % a 40 % se usa PWM real con curva perceptual (`p^0.6`): 70 % -> ~81 %
  de duty y 40 % -> ~58 %, el valor del demo.
- Por debajo del 40 % el PWM se queda en el suelo y el resto se atenua con el
  overlay LVGL.
- La LUT de los GIF usa el alfa del overlay, no el porcentaje de brillo, para no
  atenuar dos veces cuando el PWM ya esta actuando.
- Tras subir una imagen se restaura el brillo configurado, no el 100 %.

## Verificacion

- 40 % estable, sin parpadeo (punto critico del PWM).
- 20 % y 5 % atenuados y estables (zona de overlay).
- `allay.gif` a 20 % se ve uniforme con la UI, sin parpadeo ni doble atenuacion.
- Build y subida por COM5 sin errores.

## Archivos

- `src/main.cpp` (`BL_LEDC_FREQ`, `BL_PWM_FLOOR`, `displaySetBrightness`).
- `include/display.h` (`displayGetDimAlpha`).
- `src/images.cpp` (`gifBlitToPanel`).
- `src/webui.cpp` (restauracion tras upload).
