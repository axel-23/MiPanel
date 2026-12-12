# Monitor IA tras OpenCode 2.5.1

## Sintomas

- La placa mostraba **Sin OpenCode** despues de actualizar el escritorio.
- Los tokens del panel no coincidian con la sesion del PC y no se veia la
  velocidad en `tok/s`.
- El detalle mostraba Markdown crudo y los acentos salian como cuadros.
- La respuesta final podia aparecer como `tool.success` en lugar del texto.
- El detalle abierto iba con retraso respecto a la sesion.
- Al responder un formulario `multiselect` desde la pantalla, los botones
  quedaban deshabilitados, no se mostraba error y la sesion no avanzaba.

## Causa

- `tools/ai-bridge/bridge.json` apuntaba a la carpeta versionada
  `cli/2.5.0-x64/opencode-cli`. La actualizacion la reemplazo por
  `cli/2.5.1-x64/`, por lo que el puente se quedo sin CLI.
- El conteo de tokens usaba solo `input + output` y el delta desde que arrancaba
  el puente, no el acumulado real de la tarea.
- La velocidad se calculaba incluyendo esperas de herramientas; OpenCode mide
  solo el tiempo de generacion de razonamiento/texto.
- El detalle enviaba el Markdown tal cual y la fuente Montserrat no tiene
  glifos para acentos.
- OpenCode espera un array para los campos `multiselect`, pero el panel enviaba
  un string. El puente devolvia 502 y la UI no mostraba el error.
- Algunas versiones nuevas de OpenCode cambiaron la clave del cuerpo de
  respuesta de permisos de `decision` a `reply`.

## Solucion

- Actualizar la ruta de `opencode_cli` a `cli/2.5.1-x64/opencode-cli` en la
  configuracion local del puente y reiniciarlo.
- Calcular tokens y `tok/s` desde los mensajes de la tarea, descontando el
  tiempo de espera de herramientas.
- Usar el ultimo texto real de la respuesta en lugar de eventos como
  `tool.success`.
- Convertir Markdown a texto con etiquetas de color de LVGL en el puente. El
  panel solo activa `lv_label_set_recolor` en el label existente; no crea
  objetos nuevos.
- Normalizar el texto a ASCII antes de enviarlo al panel.
- Refrescar el detalle abierto cada 4 s y forzar una consulta fresca al abrirlo.
- Enviar arrays en los formularios `multiselect` y aceptar un valor suelto en
  el puente para no romper paneles antiguos.
- Mostrar un aviso en el panel cuando falla una respuesta.
- Reintentar la respuesta de permisos con `reply` si la version de OpenCode
  responde que falta esa clave.
- Deshabilitar temporalmente `/api/ai/test` y `/api/debug`, y quitar el boton
  **Probar** de Ajustes web.

## Pruebas

- `/health` del puente: `opencode: true`, `sessions: 1`.
- Formulario real de OpenCode:
  - string en un campo `multiselect` -> el puente lo convierte y responde 200;
  - array -> responde 200 y el formulario desaparece.
- `/api/ai/test` y `/api/debug` -> 404; `/api/status` y `/api/tab` -> 200.
- `pio run` y `pio run -t upload` sin errores.
- Panel conectado y actualizando tokens, velocidad, fase y detalle.

## Nota

`bridge.json` y los archivos de prueba del puente no se versionan. La ruta del
CLI debe revisarse si una futura actualizacion del escritorio vuelve a cambiar
la carpeta versionada.

## Actualizacion 1.7.0

El monitor ya no depende del sondeo de 2 s para permisos y preguntas: el puente
publica los cambios por SSE (`/events`) y la placa los recibe en ~100 ms. El
detalle sigue pidiendose bajo demanda y refrescandose cada 4 s, y el sondeo
queda como respaldo si el push cae. No cambian los endpoints de respuesta ni el
formato del detalle.
