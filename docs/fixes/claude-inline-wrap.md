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

- El color se mantiene solo en elementos de linea completa: titulos, bloques de
  codigo y separadores.
- El codigo inline, enlaces y enfasis se envian como texto plano ASCII.
- Se conserva el escapado de `#` para que un caracter literal no rompa el
  recolor de LVGL.

## Pruebas

- Caso con `localStorage`, `index.html`, `styles.css` y `script.js`: el detalle
  enviado por `/detail` ya no contiene etiquetas inline.
- El texto visible queda como `index.html, styles.css y script.js`.
- El resto del Markdown (titulos y bloques de codigo) sigue usando color.
