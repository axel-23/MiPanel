#!/usr/bin/env python3
"""Claude Code hook forwarder for the MiPanel AI bridge.

Claude Code runs this script for the configured hook events. The event JSON is
read from stdin, forwarded to the local bridge and, for permissions/questions,
the script waits for the decision made on the MiPanel screen.

Only JSON for Claude Code is written to stdout. Everything else goes to stderr
so Claude Code can still fall back to its normal prompt if the bridge is down.
"""

from __future__ import annotations

import json
import sys
import urllib.error
import urllib.request
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
CONFIG_PATH = BASE_DIR / "bridge.json"


def bridge_config() -> tuple[str, str]:
    try:
        cfg = json.loads(CONFIG_PATH.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError):
        return "", ""
    token = str(cfg.get("token") or "").strip()
    port = int(cfg.get("port") or 8787)
    return f"http://127.0.0.1:{port}", token


def post_event(event: dict, wait: bool) -> dict | None:
    base, token = bridge_config()
    if not base or not token:
        return None
    body = json.dumps({"wait": wait, "event": event}, ensure_ascii=False).encode("utf-8")
    request = urllib.request.Request(
        base + "/claude/hook",
        data=body,
        method="POST",
        headers={
            "Content-Type": "application/json",
            "X-MiPanel-Token": token,
        },
    )
    timeout = 135 if wait else 3
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            raw = response.read()
    except (OSError, urllib.error.URLError, TimeoutError) as exc:
        print(f"mipanel hook: {exc}", file=sys.stderr)
        return None
    if not raw:
        return {}
    try:
        return json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        return {}


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def permission_output(event: dict, action: str) -> None:
    if action == "allow":
        emit({
            "hookSpecificOutput": {
                "hookEventName": "PermissionRequest",
                "decision": {"behavior": "allow"},
            }
        })
    elif action == "deny":
        emit({
            "hookSpecificOutput": {
                "hookEventName": "PermissionRequest",
                "decision": {
                    "behavior": "deny",
                    "message": "Denegado desde MiPanel",
                },
            }
        })


def question_output(event: dict, answer: dict) -> None:
    tool_input = event.get("tool_input")
    if not isinstance(tool_input, dict):
        tool_input = {}
    updated = dict(tool_input)
    updated["answers"] = answer
    emit({
        "hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": "allow",
            "updatedInput": updated,
        }
    })


def main() -> int:
    try:
        event = json.load(sys.stdin)
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        print(f"mipanel hook: JSON invalido: {exc}", file=sys.stderr)
        return 0
    if not isinstance(event, dict):
        return 0

    hook = str(event.get("hook_event_name") or event.get("hookEventName") or "")
    tool = str(event.get("tool_name") or "")

    if hook == "PermissionRequest":
        if tool == "AskUserQuestion":
            # PreToolUse handles AskUserQuestion; do not open a second form.
            post_event(event, wait=False)
            return 0
        response = post_event(event, wait=True)
        if response:
            permission_output(event, str(response.get("action") or ""))
        return 0

    if hook == "PreToolUse":
        if tool == "AskUserQuestion":
            response = post_event(event, wait=True)
            if response and response.get("action") == "answer":
                answers = response.get("answers")
                if isinstance(answers, dict):
                    question_output(event, answers)
            return 0
        post_event(event, wait=False)
        return 0

    post_event(event, wait=False)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
