# Permisos de OpenCode que desaparecen

## Sintomas

- El modal de permiso de OpenCode aparecia y se ocultaba a los pocos segundos.
- Si se respondia a tiempo, el puente devolvia **404** (`permiso pendiente no
  encontrado`).

## Causa

- El reconciliador consulta `/api/permission/request` cada 5 s y borraba
  cualquier permiso que no apareciera en esa lista.
- El SSE `permission.asked` y la consulta REST no siempre coinciden: un permiso
  recien anunciado por SSE podia no estar todavia en el REST. El siguiente
  reconcile lo eliminaba, el panel recibia el estado sin pendiente y ocultaba el
  modal. La respuesta posterior ya no encontraba el id y devolvia 404.

## Solucion

- Los permisos de OpenCode se conservan aunque un sondeo REST no los liste.
- Se eliminan al responder desde el panel, con el evento `permission.replied` o
  al superar `permission_grace_ms` (5 min por defecto).
- Logs nuevos para permiso creado, respondido y caducado.

## Pruebas

- Prueba real en la terminal de OpenCode con `read *.env`: tres permisos
  visibles **28 s, 24 s y 14 s**; dos aprobados (`once`) y uno denegado
  (`reject`) desde el panel, sin 404.
- Puente mock: permiso visible durante mas de 12 s y respuesta 200.
- Permiso Claude: visible a los 15 s y respuesta 200.
- Prueba de `prune_permissions`: un permiso reciente se conserva, uno antiguo
  caduca y los de Claude no se tocan.
