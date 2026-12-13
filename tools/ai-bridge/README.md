# MiPanel AI bridge

Puente local entre **OpenCode** y la pestana **IA** del MiPanel.

- Lee sesiones, eventos, permisos y formularios de OpenCode mediante
  `opencode-cli api ...`.
- Expone un API HTTP pequeno en la LAN para el panel.
- No llama a ningun modelo ni consume tokens/creditos por si mismo.
- No guarda API keys de OpenAI/Gemini/Claude.

## Requisitos

- Python 3.10 o superior.
- OpenCode en ejecucion en el mismo PC (la CLI `opencode-cli` se detecta sola).
- Claude Code instalado si se quiere monitorizar Claude.
- El panel y el PC en la misma red local.

## Configuracion

1. Copia `bridge.json.example` a `bridge.json`.
2. Genera un token largo:

   ```bat
   python -c "import secrets; print(secrets.token_urlsafe(24))"
   ```

3. Pon ese token en `bridge.json`.
4. Si hace falta, pon la ruta de `opencode-cli` en `opencode_cli`. Si se deja
   vacio, el puente lo busca en el `PATH` y en las rutas habituales de Windows
   (`%APPDATA%\ai.opencode.desktop\cli\*\opencode-cli.exe`) y Linux
   (`~/.opencode/bin/opencode`, `~/.config/ai.opencode.desktop/cli/*/opencode-cli`,
   `/usr/local/bin/opencode`...).

## Arranque

Desde la raiz del repositorio `MiPanel`:

```bash
python run_bridge.py       # Windows
python3 run_bridge.py      # Linux / macOS
```

El lanzador detecta el sistema operativo, localiza `tools/ai-bridge/bridge.py`
y reutiliza la deteccion de `opencode`/`opencode-cli` del puente. Si falta
`bridge.json`, lo crea desde `bridge.json.example` y abre el editor para que
pongas el token.

Si no encuentra OpenCode, comprueba la ruta real con `which opencode` o
`which opencode-cli` y ponla en `opencode_cli`.

El puente imprime la URL LAN, por ejemplo:

```text
URL para el panel: http://192.168.0.40:8787
Token: **** (esta en bridge.json)
```

En **Ajustes web** del MiPanel:

- URL del puente: `http://192.168.0.40:8787`
- Token: el de `bridge.json`
- Aviso: activado si quieres badge en el dock.

Firewall:

- **Windows**: si pregunta, permite el acceso en redes privadas.
- **Linux (ufw)**: `sudo ufw allow from 192.168.0.0/24 to any port 8787 proto tcp`
  (ajusta la subred a la de tu LAN).

No abras el puerto en el router.

## API para el panel

Todas las rutas requieren la cabecera `X-MiPanel-Token`.

| Metodo | Ruta | Descripcion |
|---|---|---|
| GET | `/health` | Estado del puente, de OpenCode/Claude y `sse_clients` |
| GET | `/state` | Sesiones, fase, preview, tokens, agentes y pendiente |
| GET | `/events` | SSE de empuje para el panel (`text/event-stream`) |
| GET | `/pending` | Solo el contador y el primer pendiente (badge) |
| GET | `/detail?session=<id>` | Respuesta/pensamiento completo de una sesion |
| POST | `/permission` | `{ "id": "...", "decision": "once\|always\|reject" }` |
| POST | `/form` | `{ "id": "...", "answer": { ... } }` |
| POST | `/claude/hook` | evento interno de los hooks de Claude Code |

Los permisos de OpenCode se eliminan al responder desde el panel o con el evento
`permission.replied`. Si una consulta REST deja de listarlos, se conservan
`permission_grace_ms` (5 min por defecto) para que el modal no desaparezca.

### Push SSE (`/events`)

`/events` mantiene una conexion HTTP abierta y envia un evento `state` con el
mismo JSON que `/state`:

```text
retry: 1000

event: state
id: 42
data: {"ok":true,...}

```

- Envia el estado inicial al conectar y otro en cada cambio.
- Coalesce los cambios rapidos (maximo ~8 eventos/s).
- Refresca el estado cada 4 s aunque no haya cambios, para mantener edades y
  detectar conexiones muertas.
- Admite hasta 2 clientes SSE; el panel usa uno.
- El panel lo usa como modo principal y deja `/state` y `/pending` como
  respaldo cuando la conexion cae.

Prueba manual:

```bat
curl -H "X-MiPanel-Token: TU_TOKEN" http://127.0.0.1:8787/health
curl -H "X-MiPanel-Token: TU_TOKEN" http://127.0.0.1:8787/state
curl -N -H "X-MiPanel-Token: TU_TOKEN" http://127.0.0.1:8787/events
```

## Prueba sin OpenCode

El modo de prueba usa un CLI simulado:

```bat
python bridge.py --config test/bridge.test.json
```

Luego:

```bat
curl -H "X-MiPanel-Token: test-token" http://127.0.0.1:8788/state
curl -X POST -H "X-MiPanel-Token: test-token" -H "Content-Type: application/json" ^
  -d "{\"id\":\"per_mock\",\"decision\":\"once\"}" ^
  http://127.0.0.1:8788/permission
```

El simulador guarda el estado en `test/.mock_state.json`; borralo para
reiniciar las solicitudes pendientes.

## Seguridad

- El puente escucha en `0.0.0.0:8787`; el token protege las rutas.
- Usalo solo en la LAN. No hagas port-forward ni lo expongas a Internet.
- El token del puente no es una API key de OpenCode; la autenticacion con
  OpenCode la resuelve `opencode-cli`.
- El panel guarda el token en Preferences y no lo devuelve en `/api/config`.

## Claude Code

Claude Code se integra con los hooks locales del puente. El instalador mergea
los hooks en `~/.claude/settings.json` sin tocar el resto de la configuracion:

```bash
cd tools/ai-bridge
python3 install_claude_hooks.py
```

Deja un respaldo `settings.json.mipanel.bak`. Para quitarlos:

```bash
python3 install_claude_hooks.py --remove
```

`claude_hook.py` reenvia estos eventos al puente:

- `SessionStart`, `UserPromptSubmit`, `PreToolUse`, `PermissionRequest`
- `PostToolUse`, `PostToolUseFailure`, `Stop`, `SessionEnd`
- `Notification`, `PreCompact`, `SubagentStop`

Las sesiones de Claude aparecen mezcladas con las de OpenCode en el panel.
El detalle y los tokens se leen del transcript local de Claude.

Permisos y preguntas:

- `PermissionRequest` espera la decision del panel (Permitir/Denegar). El boton
  **Siempre** no se muestra para Claude.
- `AskUserQuestion` se responde desde el panel cuando hay **una** pregunta con
  opciones. Si hay varias preguntas, Claude muestra su dialogo normal.
- Si el panel no responde en `claude_wait_ms` (90 s por defecto), el hook no
  emite decision y Claude vuelve a su dialogo normal.

El comando del hook usa la ruta absoluta del repositorio. Si mueves el
proyecto, vuelve a ejecutar el instalador.

## Problemas comunes

- **`opencode-cli no encontrado`**: define `opencode_cli` con la ruta completa.
- **401**: el token del panel no coincide con `bridge.json`.
- **`OpenCode no disponible`**: comprueba que OpenCode esta abierto y que
  `opencode-cli api get /api/info` responde.
- **SSE desconectado**: el panel reintenta con espera creciente (1,5-10 s) y
  mientras tanto usa el sondeo de respaldo; el SSE de OpenCode en el PC se
  reintenta cada 2 s. Revisa la consola del puente y `/api/ai-push` en el panel.
- **El push no llega pero el panel responde**: comprueba `sse_clients` en
  `/health` del puente y que no haya mas de 2 clientes SSE conectados.
- **No aparece en el panel**: comprueba que el PC y el panel estan en la misma
  red y que el firewall permite el puerto.
