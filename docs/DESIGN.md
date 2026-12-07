# Diseno de interfaz · Aurora

Documento vigente del sistema visual y de interaccion.  
Rescatado de `MiPanel-DesignDemo/DESIGN.md`, el prototipo de aprobacion que se
mantiene fuera del repositorio del firmware. Las decisiones ya implementadas se
contrastaron con el codigo real; las propuestas descartadas se marcan al final.

## Principios

- Interfaz oscura, tranquila y precisa: el dato importante manda.
- Cyan para interaccion, ambar para clima/energia, verde/rojo para mercado.
- Superficies con profundidad suave, bordes finos y radios grandes.
- En la pantalla se simplifica: sin blur ni sombras multiples.

## Tokens web

| Token | Oscuro | Claro |
|---|---|---|
| Fondo | `#070b12` / `#0b1220` | `#eef4fb` / `#e3edf8` |
| Superficie | `rgba(16,24,38,.78)` | `rgba(255,255,255,.86)` |
| Superficie 2 | `#101826` | `#ffffff` |
| Texto | `#e8eef7` | `#0f172a` |
| Texto secundario | `#94a3b8` | `#5b6b82` |
| Acento | `#22d3ee` | `#0891b2` |
| Acento 2 | `#38bdf8` | `#0284c7` |
| Ambar | `#fbbf24` | `#d97706` |
| Verde | `#34d399` | `#059669` |
| Rojo | `#fb7185` | `#e11d48` |
| Radio | 17-20 px tarjetas | 12 px controles |
| Sombra | `0 18px 50px rgba(0,0,0,.10)` | `0 16px 40px rgba(15,23,42,.06)` |

## Tokens pantalla

| Token | Valor |
|---|---|
| Fondo | `0x0B0F14` |
| Panel | `0x141B24` |
| Panel 2 | `0x1B2633` |
| Texto | `0xE5E7EB` |
| Texto secundario | `0x94A3B8` |
| Acento | `0x22D3EE` |
| Verde | `0x22C55E` |
| Rojo | `0xEF4444` |
| Ambar | `0xFBBF24` |

La pantalla soporta tema oscuro y claro. El cambio se hace desde **Ajustes >
Interfaz** o por `/api/theme` y se guarda en `/config.json` como `lightTheme`.
Al cambiar, se recorren los estilos LVGL y se reaplica la paleta; el canvas de
la grafica se redibuja con el fondo y la rejilla nuevos.

## Tipografia

- Web: `system-ui`, Segoe UI, Roboto.
- Pantalla: Montserrat 12 / 14 / 16 / 18 / 20 / 28 / 48.
- Precios y temperaturas con numeros tabulares en la web.
- Jerarquia: etiquetas 9-10 px, cuerpo 12-14, titulos 20-34, dato principal 48-64.

## Componentes

- **Card**: borde fino, radio grande, fondo con gradiente sutil.
- **Chip / badge**: estado, version, rango o categoria.
- **Dock**: 4 destinos; activo con fondo cyan translucido.
- **Teclado**: teclas solidas, accion principal en cyan.
- **Toast / mensaje**: feedback breve de guardado o error.
- **Modal web**: backdrop blur y tarjeta centrada.
- **Selector de rango**: 24H / 7D / 30D / 1A.
- **Grafica**: linea verde/roja, area degradada, referencia del precio inicial,
  eje derecho, precio actual y barras de volumen.
- **Visor**: imagen a pantalla completa, controles auto-ocultos.
- **Firmware**: dropzone `.bin`, progreso, slot activo y recuperacion USB.

## Reglas de interaccion

### Visor

- Los controles se ocultan a los 2,5 s y vuelven al tocar la imagen.
- Tocar durante el pase automatico lo convierte en manual y pausa la rotacion.
- Al cerrar el visor vuelve la galeria y se reanuda la rotacion automatica.

### Rotacion de pantallas

- Ciclo: Clima → Cripto → Imagenes.
- Por defecto 30 s; `0` desactiva.
- Se pausa en Ajustes, en el detalle de cripto y con el visor manual abierto.
- Al entrar en Imagenes se abre una foto a pantalla completa y cada vuelta avanza.
- Guarda el indice de la siguiente imagen para no repetir siempre la primera.

### Rotacion de imagenes

- Por defecto 10 s; `0` desactiva.
- Se detiene al pausar la reproduccion y se reinicia al cambiar manualmente.
- Compatible con JPG, PNG y GIF; no encadenar cambios si el GIF anterior no termino.

### Cripto

- Una moneda: tarjeta grande con precio, cambio, grafica, max/min y rango.
- 2-5 monedas: lista; tocar una fila abre el detalle con boton de volver.
- La grafica usa verde si el periodo sube y rojo si baja.
- 64 puntos, referencia del precio inicial, eje de precio y volumen aproximado.
- 30D y 1A piden `interval=daily`; 24H y 7D usan la granularidad automatica.

### Clima

- La previsión muestra los **3 días siguientes**, sin incluir el día actual.
- Ciudad por defecto: **San Salvador**.
- La barra superior no lleva engranaje: Ajustes está en el dock.
- El tema se cambia solo desde **Ajustes > Interfaz**.
- La barra superior muestra solo **hora a la izquierda** y **estado WiFi a la derecha**.
- El WiFi usa arco + 4 barras según RSSI: verde con buena señal, ámbar media y rojo baja. Sin conexión, el icono se muestra en rojo.
- No muestra ciudad ni IP: la ciudad va en la cabecera de cada página y la IP completa en Ajustes y en la web.

### WiFi

- Teclado tactil a pantalla completa y configuracion tambien desde la web.
- La placa mantiene AP+STA y reintenta la red guardada cada 20 s.
- Sin recovery WiFi: si el OTA falla, se recupera por USB-C.

## LVGL: que se puede llevar y que no

Se puede hacer:

- Gradientes lineales, radios, bordes, opacidad y colores translucidos.
- Iconos de Montserrat y animaciones de pantalla.
- Canvas en PSRAM para dibujar graficas con degradado, linea y volumen.

No conviene llevar:

- `backdrop-filter` / blur real.
- Gradientes radiales complejos por frame.
- Scroll con inercia avanzada.
- Multiples sombras.
- Relleno Bezier degradado nativo; se resuelve con canvas o imagen pre-renderizada.

## Decisiones que cambiaron respecto al DESIGN.md original

| Tema | Propuesta original | Decision actual |
|---|---|---|
| Persistencia | NVS | `/config.json` en LittleFS |
| Particiones | Propuesta OTA dual | Implementado: ota_0 3 MB, ota_1 3 MB, LittleFS ~9.9 MB |
| Rollback | Posible con bootloader | Sin rollback visible; recuperacion USB |
| Recovery WiFi | No | No; USB-C con BOOT + RST |
| microSD | Opcional | No implementada; fuera de alcance |
| Tema claro pantalla | Abierto | Implementado y persistente |
| Cache historico | Por moneda/rango con TTL | Web: 2 min; pantalla: ultimo rango |
| Seguridad OTA | Token + SHA256 | Pendiente; hoy solo tamano/formato |
| 30D | `interval=daily` si disponible | Implementado |

## Que queda solo en el prototipo

El demo `MiPanel-DesignDemo` conserva la portada, los escenarios simulados,
datos falsos y la previsualizacion interactiva. No forma parte del firmware ni
del build de PlatformIO; se mantiene como referencia visual y de aprobacion.

## Documentos relacionados

- [ROADMAP.md](ROADMAP.md): hecho, pendiente y fuera de alcance.
- [ARCHITECTURE.md](ARCHITECTURE.md): diseño interno y flujo de datos.
- [../CHANGELOG.md](../CHANGELOG.md): cambios publicados.
