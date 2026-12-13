# Monitor IA

Pestana **IA** del panel y puente local para controlar sesiones de OpenCode y
Claude Code desde el 480x480.

## Que hace

- Muestra las sesiones activas de OpenCode y Claude Code y la tarea actual.
- Permite cambiar entre sesiones activas.
- Muestra permisos pendientes con **Permitir**, **Siempre** y **Denegar**.
- Permite responder preguntas con opciones, si/no o texto libre.
- Avisa con un badge en el dock cuando hay una solicitud pendiente.

El monitor **no llama a ningun modelo** ni consume tokens/creditos por si
mismo. Solo lee el estado local de OpenCode y envia decisiones a sus endpoints
de permisos/formularios.

## Arquitectura

```text
OpenCode (PC)                    Claude Code (PC)
  ├─ opencode-cli api ...          ├─ hooks locales
  └─ opencode-cli api /api/event   └─ claude_hook.py
                 │                       │
                 └──────────┬────────────┘
                            ▼
                 tools/ai-bridge/bridge.py  (LAN :8787, token)
                            │  SSE /events (push) + HTTP JSON (respaldo)
                            ▼
                 MiPanel 480x480 · pestana IA
```

El panel no guarda credenciales de OpenCode ni de Claude. El puente usa
`opencode-cli` y los hooks locales, y expone un API pequeno con token.

## Puente

Ruta: `tools/ai-bridge/`.

- Arranque con `python run_bridge.py` desde la raiz del repositorio
  (Windows/Linux/macOS); detecta el sistema y `opencode`/`opencode-cli`.
- Configuracion en `bridge.json` (ignorado por Git).
- SSE de OpenCode con reconexion automatica.
- Reconciliacion REST de sesiones, permisos y formularios.
- Endpoints:
  - `GET /health`
  - `GET /state`
  - `GET /events` (SSE de empuje para el panel)
  - `GET /pending`
  - `GET /detail?session=<id>`
  - `POST /permission`
  - `POST /form`
  - `POST /claude/hook` (interno de los hooks de Claude)
- `/events` mantiene una conexion `text/event-stream` con el panel. Envia el
  estado al conectar, en cada cambio (coalescido a ~8 Hz) y un refresco
  periodico cada 4 s para mantener edades y detectar conexiones muertas.
- Un permiso de OpenCode no se descarta por un unico sondeo REST vacio: se
  conserva 5 min o hasta que llegue `permission.replied` o se responda desde el
  panel.
- `/state` incluye `lastEventAt`, `lastEventAge`, `project`, `phase`, `preview`,
  `previewKind`, `agents`, `tokens`, `elapsed` y `outcome` por sesion.
- El puente sigue el ultimo mensaje de OpenCode (razonamiento, texto y
  herramienta) con `limit=3` y expone una vista corta en `/state`; el texto
  completo se sirve en `/detail`, con un limite de 4 KB.
- El nivel de riesgo del permiso se calcula en el puente y se envia en
  `/pending`; la pantalla conserva el calculo local como respaldo.

Consulta `tools/ai-bridge/README.md` para instalarlo y probarlo.

## Diagnostico del push

- `GET /api/status` incluye `ai_push` (conexion SSE activa) y
  `ai_push_events` (eventos procesados desde el arranque).
- `GET /api/ai-push` es una respuesta minima pensada para pruebas:
  `{ "ok": true, "push": true, "events": 42, "age": 120, "heap": 171000 }`,
  donde `age` son los ms desde el ultimo evento procesado.
- Si `ai_push` es `false`, el panel esta usando el sondeo de respaldo.
- El log del puente muestra `SSE panel conectado`, `SSE panel cortado` y las
  decisiones de permisos.

## Panel

- Cuarta pestana del dock: **Clima · Cripto · Imagenes · IA · Ajustes**.
- La pagina IA se construye al abrirla y se libera al salir, para no quitar
  memoria a los TLS de clima/cripto.
- Cabecera con **pill de estado** (Conectado / Sin conexion / Sin OpenCode),
  boton **Lista** de sesiones y **Act.** para refrescar.
- Chips de sesiones con punto de estado: **maximo 3**, la seleccionada y las
  dos con actividad mas reciente. El boton **Lista** muestra el total y abre
  una hoja con todas las sesiones.
- La hoja **Lista** ordena la pendiente primero, luego la seleccionada y
  despues por actividad reciente. Cada fila muestra agente, estado y
  antiguedad; se desplaza sola a la sesion seleccionada y se refresca si
  llega estado nuevo.
- **Tarjeta de sesion**: titulo, proyecto/agentes/modelo, estado, fase
  (pensando, respondiendo, ejecutando, decidido, completada), vista corta del
  pensamiento/respuesta/comando, tiempo, tokens y agentes.
- **Detalle**: boton **Ver** junto a la etiqueta de respuesta que abre una hoja
  con la respuesta completa en una caja scrollable, contexto de la sesion y
  metricas. El texto completo se pide al puente solo al abrir el detalle para no
  incluir la respuesta completa en el estado que se envia por push.
- **Tarjeta de actividad**: ultimos 3 hitos filtrados (permisos, preguntas,
  herramientas, comandos, ejecuciones), con color y antiguedad.
- **Estados vacios/offline**: tarjeta con el motivo y la accion recomendada
  (configurar Ajustes, arrancar el puente, abrir OpenCode...).
- **Permisos y preguntas**: modal a pantalla completa que se abre al llegar una
  solicitud. Muestra sesion, comando/recurso en una caja scrollable, nivel de
  riesgo (BAJO/MEDIO/ALTO) y botones grandes **Permitir / Siempre / Denegar**.
  **Siempre** pide una segunda confirmacion. **Luego** lo deja en la tarjeta de
  aviso con boton **Revisar**.
- **Preguntas**: opciones o si/no como botones; texto libre con teclado. Los
  formularios de varios campos se responden en el PC.
- Badge rojo en el dock y toast cuando llega una solicitud.
- Modo push (SSE):
  - Una tarea propia de baja prioridad (`aiPush`) mantiene la conexion
    `GET /events` y actualiza el estado bajo mutex.
  - La UI solo redibuja en el bucle principal cuando cambia la version.
  - Latencia medida en LAN: **~60-90 ms p50 / ~85-125 ms p95** desde que el
    puente publica el cambio hasta que la placa lo procesa.
  - Si el push se cae, se vuelve automaticamente al sondeo siguiente.
- Respaldo por sondeo (solo si el push no esta conectado):
  - Pestana IA abierta: cada 2 s.
  - Fuera de IA: cada 10 s solo `/pending` si el aviso esta activo.
  - Sin aviso: cada 60 s.
- El servicio de IA corre dentro de la tarea de clima para no reservar otra
  pila interna; el push usa una tarea aparte que nunca toca LVGL.
- El teclado de respuesta se crea solo cuando hace falta y se destruye al
  cerrar la respuesta.

## Configuracion

En **Ajustes web > Monitor IA**:

- URL del puente, por ejemplo `http://192.168.0.40:8787`.
- Token del puente.
- PIN de acceso a IA: 4-8 digitos. Se pide al abrir la pestana y se puede
  borrar desde la web.
- Activar/desactivar el badge.
- **Abrir en el panel** para saltar a la pestana IA.

El boton **Probar** y `/api/ai/test` estan deshabilitados por ahora; las pruebas
se hacen desde el puente con `/health` y `/state`.

El token se guarda en Preferences, no en `/config.json`, y `/api/config` no lo
devuelve. Solo se escribe cuando el usuario introduce uno nuevo.

El PIN de IA tambien se guarda en Preferences. `/api/config` solo devuelve
`aiPinConfigured`; el valor del PIN nunca se expone. Si se olvida, se puede
borrar desde la web y volver a configurar.

## Seguridad

- El PIN protege el acceso visual a la pestana IA, pero no cifra la conexion ni
  sustituye la seguridad de la red local.

- El puente escucha en la LAN con token compartido.
- El push SSE (`GET /events`) usa el mismo token `X-MiPanel-Token` y el mismo
  puerto; no abre ningun puerto nuevo.
- No se debe exponer el puerto a Internet.
- El panel solo usa `http://` en la LAN; no se guardan API keys de OpenAI,
  Gemini o Claude.
- El puente solo expone estado, permisos y respuestas, no toda la API de
  OpenCode.

## Coste

El monitor no hace peticiones nuevas al modelo. El unico consumo es el de la
sesion de OpenCode o Claude que ya esta en marcha. Aprobar un permiso o
responder una pregunta desbloquea el turno, pero no crea una peticion adicional
al modelo.

## Claude Code

Claude Code se integra con hooks locales. El instalador mergea los eventos en
`~/.claude/settings.json` y deja un respaldo:

```bash
cd tools/ai-bridge
python3 install_claude_hooks.py
```

`claude_hook.py` reenvia `SessionStart`, `UserPromptSubmit`, `PreToolUse`,
`PermissionRequest`, `PostToolUse`, `PostToolUseFailure`, `Stop`, `SessionEnd`,
`Notification`, `PreCompact` y `SubagentStop`.

- El puente mezcla las sesiones de Claude con las de OpenCode.
- El titulo, modelo, tokens y detalle se leen del transcript local.
- Los permisos se responden con **Permitir / Denegar**. **Siempre** no se
  muestra para Claude.
- `AskUserQuestion` con una sola pregunta se responde desde el panel; si hay
  varias, Claude muestra su dialogo normal.
- Si el panel no responde en 90 s, el hook no emite decision y Claude vuelve a
  su dialogo normal.
- Para quitar los hooks: `python3 install_claude_hooks.py --remove`.

La UI del panel no cambia: el puente presenta Claude con el mismo formato de
sesion, permisos y formularios.

## Limitaciones

- El puente debe estar accesible por IP en la LAN; no hay descubrimiento mDNS
  en esta fase.
- Los formularios de varios campos o tipos complejos se responden en el PC.
- En Claude, las preguntas con varias preguntas a la vez se responden en el PC.
- La velocidad `tok/s` se calcula para OpenCode; en Claude se muestran los
  tokens de la tarea pero no una tasa fiable.
- La captura de pantalla y el monitor no incluyen el contenido completo de la
  conversacion, solo estado, tarea y solicitudes pendientes.
- El SSE de OpenCode (puente ↔ OpenCode) puede perder eventos durante una
  desconexion; el puente reconcilia por REST.
- El push del panel tampoco garantiza entrega si la placa esta desconectada: al
  reconectar recibe el estado completo y, mientras tanto, usa el sondeo.
