# Monitor IA

Pestana **IA** del panel y puente local para controlar sesiones de OpenCode desde
el 480x480.

## Que hace

- Muestra las sesiones activas de OpenCode y la tarea actual.
- Permite cambiar entre sesiones activas.
- Muestra permisos pendientes con **Permitir**, **Siempre** y **Denegar**.
- Permite responder preguntas de OpenCode con opciones, si/no o texto libre.
- Avisa con un badge en el dock cuando hay una solicitud pendiente.

El monitor **no llama a ningun modelo** ni consume tokens/critditos por si
mismo. Solo lee el estado local de OpenCode y envia decisiones a sus endpoints
de permisos/formularios.

## Arquitectura

```text
OpenCode (PC)
  ├─ opencode-cli api ...        (REST autenticado)
  └─ opencode-cli api /api/event (SSE)
                 │
                 ▼
      tools/ai-bridge/bridge.py  (LAN :8787, token)
                 │  HTTP JSON compacto
                 ▼
      MiPanel 480x480 · pestana IA
```

El panel no guarda credenciales de OpenCode. El puente usa `opencode-cli` y
expone un API pequeno con token.

## Puente

Ruta: `tools/ai-bridge/`.

- Arranque manual con `run.bat`.
- Configuracion en `bridge.json` (ignorado por Git).
- SSE de OpenCode con reconexion automatica.
- Reconciliacion REST de sesiones, permisos y formularios.
- Endpoints:
  - `GET /health`
  - `GET /state`
  - `GET /pending`
  - `POST /permission`
  - `POST /form`

Consulta `tools/ai-bridge/README.md` para instalarlo y probarlo.

## Panel

- Quinta pestana del dock: **Clima · Cripto · Imagenes · Ajustes · IA**.
- La pagina IA se construye al abrirla y se libera al salir, para no quitar
  memoria a los TLS de clima/cripto.
- Chips de sesiones activas y boton **Lista** con modal.
- Tarjeta de sesion/tarea actual.
- Tarjeta de permiso pendiente con el comando/recurso visible.
- Tarjeta de pregunta con opciones o teclado para texto libre.
- Badge rojo en el dock y toast cuando llega una solicitud.
- Polling:
  - Pestana IA abierta: cada 2 s.
  - Fuera de IA: cada 10 s solo `/pending` si el aviso esta activo.
- La tarea de red corre en su propia tarea FreeRTOS; la UI no se bloquea.
- La tecla del teclado del panel se reutiliza solo cuando hace falta y se
  destruye al cerrar la respuesta.

## Configuracion

En **Ajustes web > Monitor IA**:

- URL del puente, por ejemplo `http://192.168.0.40:8787`.
- Token del puente.
- Activar/desactivar el badge.
- **Probar** contra `/api/ai/test`.
- **Abrir en el panel** para saltar a la pestana IA.

El token se guarda en Preferences, no en `/config.json`, y `/api/config` no lo
devuelve. Solo se escribe cuando el usuario introduce uno nuevo.

## Seguridad

- El puente escucha en la LAN con token compartido.
- No se debe exponer el puerto a Internet.
- El panel solo usa `http://` en la LAN; no se guardan API keys de OpenAI,
  Gemini o Claude.
- El puente solo expone estado, permisos y respuestas, no toda la API de
  OpenCode.

## Coste

El monitor no hace peticiones nuevas al modelo. El unico consumo es el de la
sesion de OpenCode que ya esta en marcha. Aprobar un permiso o responder una
pregunta desbloquea el turno, pero no crea una peticion adicional al modelo.

## Claude Code

La primera fase integra solo OpenCode. Claude Code puede anadirse despues con
hooks HTTP (`PermissionRequest`, `PreToolUse` sobre `AskUserQuestion`) sobre el
mismo puente; la UI del panel no cambia.

## Limitaciones

- El puente debe estar accesible por IP en la LAN; no hay descubrimiento mDNS
  en esta fase.
- Los formularios de varios campos o tipos complejos se responden en el PC.
- La captura de pantalla y el monitor no incluyen el contenido completo de la
  conversacion, solo estado, tarea y solicitudes pendientes.
- El SSE de OpenCode puede perder eventos durante una desconexion; el puente
  reconcilia por REST.
