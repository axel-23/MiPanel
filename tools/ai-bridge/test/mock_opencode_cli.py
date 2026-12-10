#!/usr/bin/env python3
"""Small opencode-cli stub used by the bridge tests.

It mimics the handful of commands bridge.py uses and keeps a tiny state file so
permission/form replies can be observed without a live agent.
"""

from __future__ import annotations

import json
import sys
import time
from pathlib import Path

STATE = Path(__file__).with_name(".mock_state.json")
SESSION_ID = "ses_mock"
PERMISSION_ID = "per_mock"
FORM_ID = "frm_mock"


def load_state() -> dict:
    if STATE.exists():
        try:
            data = json.loads(STATE.read_text(encoding="utf-8"))
            if isinstance(data, dict):
                return data
        except (OSError, json.JSONDecodeError):
            pass
    return {"permission": True, "form": True}


def save_state(state: dict) -> None:
    STATE.write_text(json.dumps(state), encoding="utf-8")


def permission() -> dict:
    return {
        "id": PERMISSION_ID,
        "sessionID": SESSION_ID,
        "action": "bash",
        "resources": ["npm test"],
        "message": "Ejecutar las pruebas del proyecto",
    }


def form() -> dict:
    return {
        "id": FORM_ID,
        "sessionID": SESSION_ID,
        "title": "Elige entorno",
        "fields": [
            {
                "key": "env",
                "title": "Entorno de despliegue",
                "description": "Selecciona el entorno de destino",
                "type": "string",
                "required": True,
                "options": [
                    {"value": "dev", "label": "Desarrollo"},
                    {"value": "prod", "label": "Produccion"},
                ],
            }
        ],
    }


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def emit_sse(payload: dict) -> None:
    print("data: " + json.dumps(payload, ensure_ascii=False), flush=True)
    print("", flush=True)


def sse() -> int:
    emit_sse({"type": "server.connected", "data": {"stream": "mock"}})
    emit_sse({"type": "session.created", "data": {"id": SESSION_ID, "title": "Mock project"}})
    emit_sse({"type": "session.execution.started", "data": {"sessionID": SESSION_ID}})
    emit_sse({
        "type": "session.tool.called",
        "data": {"sessionID": SESSION_ID, "name": "bash", "input": {"command": "npm test"}},
    })
    state = load_state()
    if state.get("permission", True):
        emit_sse({"type": "permission.asked", "data": permission()})
    if state.get("form", True):
        emit_sse({"type": "form.created", "data": form()})
    while True:
        time.sleep(5)
        print(": heartbeat", flush=True)
        print("", flush=True)


def main() -> int:
    args = sys.argv[1:]
    if not args or args[0] != "api":
        print("mock: expected 'api'", file=sys.stderr)
        return 2

    method = args[1].lower() if len(args) > 1 else "get"
    path = args[2] if len(args) > 2 else ""
    data = ""
    if "--data" in args:
        index = args.index("--data")
        if index + 1 < len(args):
            data = args[index + 1]

    if method == "get" and path == "/api/info":
        emit({"version": "mock", "pid": 0})
        return 0

    if method == "get" and path == "/api/event":
        return sse()

    if method == "get" and path == "/api/session":
        emit({"data": [{
            "id": SESSION_ID,
            "title": "Mock project",
            "agent": "build",
            "model": "mock-model",
        }]})
        return 0

    if method == "get" and path == "/api/session/active":
        emit({"data": {SESSION_ID: {"type": "running"}}})
        return 0

    if method == "get" and path == "/api/permission/request":
        state = load_state()
        emit({
            "location": {},
            "data": [permission()] if state.get("permission", True) else [],
        })
        return 0

    if method == "get" and path.startswith("/api/session/") and path.endswith("/form"):
        state = load_state()
        sid = path.split("/")[3]
        emit({"data": [form()] if sid == SESSION_ID and state.get("form", True) else []})
        return 0

    if method == "post" and path.endswith("/reply"):
        state = load_state()
        if "/permission/" in path:
            state["permission"] = False
            save_state(state)
            emit({"ok": True, "received": data})
            return 0
        if "/form/" in path:
            state["form"] = False
            save_state(state)
            emit({"ok": True, "received": data})
            return 0

    print(f"mock: unknown request {method} {path}", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
