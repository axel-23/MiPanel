# Paridad visual demo ↔ pantalla (opcional)

Estado: **opcional / no planificado**.  
No bloquea el cierre actual ni entra en la ruta de release.

El demo `MiPanel-DesignDemo/device` usa HTML, CSS y SVG. La pantalla real usa
LVGL 8.3 sobre ESP32-S3. La app ya es funcionalmente equivalente, pero la
estética no es 1:1: cambian los iconos, algunos tamanos, el arte del clima y
varios efectos.

## Clasificacion

| Bloque | Tipo | Motivo |
|---|---|---|
| Pack de iconos coherente | `feat(ui)` | Sustituye simbolos/texto/formas por un set unico |
| Tipografia y espaciados | `feat(ui)` + `fix(ui)` | Acerca jerarquia y corrige diferencias concretas |
| Tarjeta de clima con arte | `feat(ui)` | Sol/nube como PNG o canvas en vez de formas LVGL |
| Sparklines en monedas | `feat(ui)` | Requiere historico o datos sinteticos por moneda |
| Hoja WiFi inferior | `feat(ui)` + `refactor(ui)` | Overlay tipo modal y teclado reutilizable |
| Helpers de tema/iconos | `refactor(ui)` | Evita repetir colores y estilos por pantalla |
| Sincronizar el demo | `docs(demo)` / `fix(demo)` | El demo aun muestra engranaje y prevision con hoy |

## Que se puede replicar bien

- Tarjetas, radios, bordes, badges, chips y dock.
- Tema oscuro/claro con la paleta actual.
- Montserrat 8–20 px y jerarquia de textos.
- Iconos lineales si se convierten a PNG con alfa o a una fuente de iconos.
- Arte del clima como imagen pre-renderizada o canvas en PSRAM.
- Scroll, listas y hojas modales.
- Animaciones simples de opacidad, posicion y cambio de pantalla.

## Que no se puede replicar igual

- `backdrop-filter` / blur real.
- Gradientes radiales complejos por frame.
- Multiples sombras.
- Relleno Bezier degradado nativo; se resuelve con canvas.
- Animaciones CSS con curvas y hover.
- Tipografia web exacta: LVGL usa fuentes bitmap generadas.

## Problemas reales

1. **Iconos**: hoy se mezclan simbolos de Montserrat, texto y formas dibujadas.
   Es la diferencia visual mas grande. Conviene una fuente de iconos propia
   (SVG → TTF → LVGL) o PNGs con alfa y recolor.
2. **Memoria y CPU**: mas iconos, sombras y animaciones aumentan objetos LVGL
   y redibujado. Hay PSRAM, pero no conviene abusar.
3. **Assets**: hay que convertir, optimizar y probar el recolor en claro/oscuro.
4. **Fuentes**: 38/62 px no estan en la fuente actual; hay que generarlas.
5. **Acentos**: el firmware quita acentos en varios textos; para igualar el demo
   haria falta una fuente con Latin-1.
6. **Deriva del demo**: aun muestra engranaje, “Dom/Hoy” en la prevision y un
   maximo de 3 monedas. La app real ya usa boton de tema, 3 dias siguientes y
   hasta 5 monedas.

## Plan por fases si se activa

1. **Iconos** (`feat(ui)`): set unico para dock, clima, chips, botones y ajustes.
   ~1–2 dias.
2. **Tipografia y espaciado** (`feat/fix(ui)`): precios 38 px, temperatura 48–62,
   chips y tarjetas compactas. ~1 dia.
3. **Clima** (`feat(ui)`): arte sol/nube y prevision compacta. ~1 dia.
4. **Cripto** (`feat(ui)`): sparklines y filas mas cercanas al demo. ~1–2 dias.
5. **WiFi / ajustes** (`feat/refactor(ui)`): hoja inferior y filas tipo lista.
   ~1–2 dias.
6. **Demo** (`docs(demo)`): actualizar engranaje, prevision y limite de monedas.

Total orientativo: **4–6 dias** para una paridad visual alta, sin blur ni
efectos imposibles. No es un bloqueo tecnico; es trabajo de assets y ajuste fino.

## Criterios de aceptacion

- Iconos coherentes en todas las pantallas y ambos temas.
- Misma jerarquia visual que el demo en clima, cripto, imagenes y ajustes.
- Sin perdida apreciable de FPS ni nuevos reinicios por carga.
- Firmware por debajo de 3 MB.
- Capturas lado a lado demo/pantalla en `docs/screenshots/`.

## Primer paso recomendado

Crear una rama `feat/ui-parity` y empezar por una **fuente de iconos** de unas
16–20 figuras. Despues, tipografia/espaciado. No tocar logica de red ni datos.

## Referencias

- Demo: `MiPanel-DesignDemo/device/index.html`, `device/css/device.css`, `device/js/device.js`.
- Pantalla: `src/ui.cpp`.
- Tema: `docs/DESIGN.md`.
- Estado general: `docs/ROADMAP.md`.
