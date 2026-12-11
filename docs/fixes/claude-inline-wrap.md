# Nombres de archivo rotos en el detalle de Claude

## Sintomas

El detalle de una respuesta de Claude mostraba los nombres de archivo pegados
y con el codigo de color visible:

```text
Los cambios estan en index.htmlD97706 styles.css D97706 script.js
```

## Causa

El puente convertia el codigo inline (`` `index.html` ``) a etiquetas de color
de LVGL (`#D97706 index.html#`). Cuando el texto hacia un salto de linea dentro
de una etiqueta inline, LVGL reiniciaba el estado de color por linea y terminaba
pintando el parametro `D97706` como texto.

## Solucion

- El puente vuelve a generar etiquetas de color para codigo inline, enlaces y
  enfasis.
- El detalle del panel usa un `lv_spangroup` en lugar de un `lv_label`: cada
  segmento de color es un span independiente y LVGL puede envolver el texto sin
  mezclar el parametro de color con el contenido.
- El spangroup usa una altura calculada (maximo 2000 px) en vez de
  `LV_SIZE_CONTENT`, que bloqueaba el layout al abrir el detalle.
- Al cambiar el texto, el detalle vuelve al inicio y deja un margen superior
  para que la primera linea no se pegue a la etiqueta **COMANDO/RESPUESTA**.
- Los bloques de codigo se agrupan en un solo span con sus saltos de linea y
  ya no anteponen el encabezado `CODIGO <lenguaje>`.
- Los saltos de linea se arrastran al span siguiente para que no se pierdan
  entre un titulo y un bloque de codigo.
- El detalle limita a 64 spans y el resto se vuelca como texto plano; el scroll
  solo vuelve al inicio si el usuario estaba cerca del principio.
- El color se mantiene tambien en titulos, bloques de codigo y separadores.

## Pruebas

- Caso con `localStorage`, `index.html`, `styles.css` y `script.js`: el detalle
  muestra los nombres completos y coloreados, sin `D97706` pegado.
- Texto largo con varios spans: el ajuste de linea lo resuelve el spangroup.
- El resto del Markdown (titulos y bloques de codigo) sigue usando color.
