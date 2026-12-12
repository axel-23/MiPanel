# Teclado de respuesta libre fuera del modal

## Sintomas

- En una pregunta IA con opciones, **Otra respuesta** abria el modal con el
  campo de texto y los botones **Enviar/Cancelar**, pero el teclado no
  aparecia.
- Las opciones de la pregunta si se podian responder.

## Causa

- LVGL crea `lv_keyboard` alineado a `LV_ALIGN_BOTTOM_MID`: en un modal de
  380 px y un teclado de 180 px queda en `y=200`.
- `lv_obj_set_pos(aiKb, 0, 190)` aplica el offset sobre esa alineacion, no la
  sustituye: el teclado quedaba en `y=390`.
- Al superar la altura del modal (380 px), LVGL lo recortaba y solo se veia el
  fondo del modal.

## Solucion

- `lv_obj_align(aiKb, LV_ALIGN_TOP_LEFT, 0, 190)` fija la posicion sin heredar
  la alineacion inferior.
- Al mostrar el modal se vuelve a asignar el textarea, se enfocan textarea y
  teclado, se trae el teclado al frente y se invalida, igual que el teclado
  WiFi.

## Pruebas

- Pregunta real de Claude con 2 opciones: **Otra respuesta** muestra el
  teclado completo (`y=190`, 480x180) dentro del modal.
- Texto escrito y enviado desde el panel; el hook recibe la respuesta.
- `pio run` y flasheo sin errores.
