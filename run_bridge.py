#!/usr/bin/env python3
"""Arranca el puente IA de MiPanel desde la raiz del repositorio.

Detecta el sistema operativo, localiza `tools/ai-bridge/bridge.py`, crea
`bridge.json` si no existe y reutiliza la deteccion de `opencode`/`opencode-cli`
del propio puente. Un solo lanzador para Windows, Linux y macOS.
"""

from __future__ import annotations

import json
import os
import platform
import shlex
import shutil
import socket
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BRIDGE_DIR = ROOT / "tools" / "ai-bridge"
BRIDGE = BRIDGE_DIR / "bridge.py"
CONFIG = BRIDGE_DIR / "bridge.json"
EXAMPLE = BRIDGE_DIR / "bridge.json.example"


def open_editor(path: Path) -> None:
    """Abre el editor del sistema sin bloquear si no es posible."""
    try:
        if os.name == "nt":
            os.startfile(str(path))  # type: ignore[attr-defined]
        elif sys.platform == "darwin":
            subprocess.run(["open", "-e", str(path)], check=False)
        else:
            editor = os.environ.get("EDITOR") or "xdg-open"
            subprocess.run([*shlex.split(editor), str(path)], check=False)
    except Exception as exc:  # noqa: BLE001
        print(f"No se pudo abrir el editor: {exc}")


def configured_net() -> tuple[str, int]:
    """Devuelve host/puerto locales para comprobar si el puente ya corre."""
    host = "127.0.0.1"
    port = 8787
    try:
        raw = json.loads(CONFIG.read_text(encoding="utf-8-sig"))
        port = int(raw.get("port") or 8787)
        bind = str(raw.get("bind") or "0.0.0.0")
        if bind not in ("", "0.0.0.0", "::"):
            host = bind
    except Exception:
        pass
    return host, port


def port_in_use(host: str, port: int) -> bool:
    try:
        with socket.create_connection((host, port), timeout=0.6):
            return True
    except OSError:
        return False


def detect_cli() -> str | None:
    """Usa la misma deteccion que bridge.py para no duplicar rutas."""
    sys.path.insert(0, str(BRIDGE_DIR))
    try:
        import bridge  # type: ignore
    except Exception as exc:  # noqa: BLE001
        print(f"No se pudo importar bridge.py: {exc}")
        return None
    configured = ""
    try:
        raw = json.loads(CONFIG.read_text(encoding="utf-8-sig"))
        configured = str(raw.get("opencode_cli") or "")
    except Exception:
        pass
    return bridge.find_opencode_cli({"opencode_cli": configured}, BRIDGE_DIR)


def main() -> int:
    if sys.version_info < (3, 10):
        print("Se requiere Python 3.10 o superior.")
        return 1

    print("MiPanel AI bridge")
    print(f"  Sistema:  {platform.system()} {platform.release()} ({platform.machine()})")
    print(f"  Python:   {sys.version.split()[0]} ({sys.executable})")

    if not BRIDGE.exists():
        print(f"No se encontro {BRIDGE}.")
        print("Ejecuta este script desde la raiz del repositorio MiPanel.")
        return 1

    if not CONFIG.exists():
        if not EXAMPLE.exists():
            print(f"No se encontro {EXAMPLE}.")
            return 1
        shutil.copyfile(EXAMPLE, CONFIG)
        print(f"Se creo {CONFIG}.")
        print("Edita el token y vuelve a ejecutar este script.")
        open_editor(CONFIG)
        return 1

    host, port = configured_net()
    if port_in_use(host, port):
        print(f"El puerto {port} ya esta en uso en {host}.")
        print("Cierra el otro puente (o cambia 'port' en bridge.json) antes de arrancar.")
        return 3

    cli = detect_cli()
    print(f"  Puente:   {BRIDGE}")
    print(f"  Config:   {CONFIG}")
    print(f"  OpenCode: {cli or 'no encontrado (el puente arrancara sin OpenCode)'}")
    print()

    cmd = [sys.executable, str(BRIDGE), "--config", "bridge.json"]
    try:
        return subprocess.call(cmd, cwd=str(BRIDGE_DIR))
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
