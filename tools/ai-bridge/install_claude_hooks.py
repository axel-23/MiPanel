#!/usr/bin/env python3
"""Install or remove the MiPanel hooks in Claude Code settings.

The script merges the hooks into ~/.claude/settings.json (or the file passed
with --settings) without touching the rest of the configuration. Existing
MiPanel hook entries are replaced so updating the repository path is safe.
"""

from __future__ import annotations

import argparse
import json
import shlex
import shutil
import sys
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
HOOK_SCRIPT = BASE_DIR / "claude_hook.py"

EVENTS = {
    "SessionStart": 5,
    "UserPromptSubmit": 5,
    "PreToolUse": 135,
    "PermissionRequest": 135,
    "PostToolUse": 5,
    "PostToolUseFailure": 5,
    "Stop": 5,
    "SessionEnd": 5,
    "Notification": 5,
    "PreCompact": 5,
    "SubagentStop": 5,
}


def load_settings(path: Path) -> dict:
    if not path.exists():
        return {}
    try:
        data = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as exc:
        raise SystemExit(f"No se pudo leer {path}: {exc}")
    if not isinstance(data, dict):
        raise SystemExit(f"{path} no contiene un objeto JSON")
    return data


def mipanel_group(timeout: int) -> dict:
    command = f"python3 {shlex.quote(str(HOOK_SCRIPT))}"
    return {
        "matcher": ".*",
        "hooks": [
            {
                "type": "command",
                "command": command,
                "timeout": timeout,
            }
        ],
    }


def is_mipanel_group(group) -> bool:
    if not isinstance(group, dict):
        return False
    for hook in group.get("hooks") or []:
        if isinstance(hook, dict) and "claude_hook.py" in str(hook.get("command") or ""):
            return True
    return False


def apply_hooks(settings: dict) -> None:
    hooks = settings.get("hooks")
    if not isinstance(hooks, dict):
        hooks = {}
        settings["hooks"] = hooks
    for event, timeout in EVENTS.items():
        groups = hooks.get(event)
        if not isinstance(groups, list):
            groups = []
        groups = [group for group in groups if not is_mipanel_group(group)]
        groups.append(mipanel_group(timeout))
        hooks[event] = groups


def remove_hooks(settings: dict) -> None:
    hooks = settings.get("hooks")
    if not isinstance(hooks, dict):
        return
    for event in list(hooks.keys()):
        groups = hooks.get(event)
        if not isinstance(groups, list):
            continue
        groups = [group for group in groups if not is_mipanel_group(group)]
        if groups:
            hooks[event] = groups
        else:
            del hooks[event]
    if not hooks:
        settings.pop("hooks", None)


def main() -> int:
    parser = argparse.ArgumentParser(description="Instala los hooks de Claude Code para MiPanel")
    parser.add_argument("--settings", default="~/.claude/settings.json",
                        help="Archivo de configuracion de Claude Code")
    parser.add_argument("--dry-run", action="store_true", help="No escribir cambios")
    parser.add_argument("--remove", action="store_true", help="Quitar los hooks de MiPanel")
    args = parser.parse_args()

    if not HOOK_SCRIPT.exists():
        raise SystemExit(f"No existe {HOOK_SCRIPT}")
    settings_path = Path(args.settings).expanduser()
    settings = load_settings(settings_path)
    if args.remove:
        remove_hooks(settings)
    else:
        apply_hooks(settings)

    if args.dry_run:
        print(f"Vista previa de {settings_path}; no se escribio nada.")
        return 0

    settings_path.parent.mkdir(parents=True, exist_ok=True)
    if settings_path.exists():
        backup = settings_path.with_name(settings_path.name + ".mipanel.bak")
        if not backup.exists():
            shutil.copy2(settings_path, backup)
            print(f"Respaldo: {backup}")
    settings_path.write_text(json.dumps(settings, indent=2, ensure_ascii=False) + "\n",
                             encoding="utf-8")
    action = "quitados" if args.remove else "instalados"
    print(f"Hooks de MiPanel {action} en {settings_path}")
    print(f"Comando: python3 {shlex.quote(str(HOOK_SCRIPT))}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
