# Transparencia y disposal de GIF

## Sintoma

Los GIF animados dejaban estelas, partes del frame anterior y, en algunos casos, un fondo verde.

## Causa

1. Se usaba `GIF_DRAW_COOKED` con callback. En ese modo la libreria entrega solo la linea
   del frame actual; los pixeles transparentes conservaban datos del buffer anterior y se
   dibujaban como basura.
2. El `disposal` del frame (restaurar fondo, restaurar anterior, etc.) no se aplicaba de
   forma correcta sobre el canvas.
3. El fondo se rellenaba con `0x0B0F14` como si fuera RGB565. Es un color RGB de 24 bits;
   al truncarlo a 16 bits quedaba un verde.

## Solucion

- Cambiar a `GIF_DRAW_RAW` y componer en `images.cpp`:
  - Se mantiene el indice transparente global.
  - Al empezar cada frame se aplica el disposal del frame anterior:
    - `2`: rellenar el rectangulo anterior con el fondo del canvas.
    - `3`: restaurar una copia completa del canvas previo.
  - Se dibujan solo los pixeles no transparentes con la paleta RGB565 activa.
- Usar `CANVAS_BG565 = 0x0862`, que es `0x0B0F14` convertido correctamente a RGB565.
- Al reiniciar el bucle, rellenar el canvas con el mismo color de fondo para no dejar un
  cuadrado distinto alrededor de GIFs pequenos.

## Verificacion

- GIF 240x240 centrado, sin cuadrado de fondo.
- GIF 480x480 con transparencia y `disposal=2`, sin estelas.
- GIFs opacos siguen reproduciendose correctamente.

## Archivos

- `src/images.cpp` (`gifDrawCB`, `showGif`, `imagesLoop`).
