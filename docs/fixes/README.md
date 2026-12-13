# Correcciones documentadas

Notas tecnicas de los bugs corregidos durante el desarrollo. Cada una se anadio en su rama `fix/` correspondiente.

| Fix | Rama | Documento |
|---|---|---|
| Teclado WiFi fuera de pantalla | `fix/wifi-keyboard` | [wifi-keyboard.md](wifi-keyboard.md) |
| Escaneo WiFi vacio y web lenta con AP | `fix/wifi-scan` | [wifi-scan.md](wifi-scan.md) |
| GIF de mas de 480 px no se abrian | `fix/gif-width` | [gif-width-limit.md](gif-width-limit.md) |
| Franjas del GIF congeladas en el visor | `fix/gif-viewer-bars` | [gif-viewer-bars.md](gif-viewer-bars.md) |
| Panel web congelado y reinicios al capturar | `fix/web-hang` | [web-hang.md](web-hang.md) |
| PNG grandes, JPG progresivo y temblor de GIF | `fix/image-decoding` | [image-decoding.md](image-decoding.md) |
| Transparencia/disposal de GIF | `fix/gif-compositing` | [gif-compositing.md](gif-compositing.md) |
| Temblor de GIF por VSYNC | `fix/gif-vsync` | [gif-vsync.md](gif-vsync.md) |
| Tearing al subir imagenes | `fix/upload-tearing` | [upload-tearing.md](upload-tearing.md) |
| Limite y archivos grandes | `fix/upload-limit` | [upload-limit.md](upload-limit.md) |
| Brillo PWM se apagaba por debajo del 100 % | `fix/backlight-600hz` | [backlight-600hz.md](backlight-600hz.md) |
| Teclado WiFi sin feedback y tecla inutil | `fix/wifi-connect-feedback` | [wifi-keyboard-feedback.md](wifi-keyboard-feedback.md) |
| Decimales del clima (`f°`) | `fix/weather-format` | [weather-format.md](weather-format.md) |
| Monitor IA tras OpenCode 2.5.1 | `feat/ai-monitor` | [ai-monitor-2.5.1.md](ai-monitor-2.5.1.md) |
| Nombres de archivo rotos en el detalle de Claude | `fix/claude-inline-wrap` | [claude-inline-wrap.md](claude-inline-wrap.md) |
| Altura y scroll del detalle con spans | `fix/ai-span-layout` / `fix/ai-detail-scroll` | [claude-inline-wrap.md](claude-inline-wrap.md) |
| Encabezado CODIGO concatenado | `fix/ai-codeblock-span` | [claude-inline-wrap.md](claude-inline-wrap.md) |
| Limite de spans y saltos entre bloques | `fix/ai-detail-limits` | [claude-inline-wrap.md](claude-inline-wrap.md) |
| Teclado libre fuera del modal | `fix/ai-keyboard-offset` | [ai-keyboard-offset.md](ai-keyboard-offset.md) |
| Permiso de OpenCode desaparece y da 404 | `fix/opencode-permission-grace` | [opencode-permission-vanish.md](opencode-permission-vanish.md) |
| Tearing en la pantalla RGB | `fix/display-tearing` | [display-tearing.md](display-tearing.md) |
| TLS sin memoria tras devolver el buffer a RAM interna | `fix/lvgl-psram-heap` | [tls-lvgl-psram-heap.md](tls-lvgl-psram-heap.md) |

Las correcciones de codigo ya estan integradas en `main`; estas ramas dejan constancia del diagnostico, la solucion y las pruebas realizadas.
