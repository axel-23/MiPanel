#!/usr/bin/env python3
"""MiPanel AI bridge.

Reads the local OpenCode session/event stream through opencode-cli and exposes
a small token-protected HTTP API for the MiPanel device. The bridge never calls
a model and never stores provider API keys; it only relays state, permission
decisions and form answers.
"""

from __future__ import annotations

import argparse
import hmac
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import threading
import time
import unicodedata
import uuid
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

VERSION = "1.3.1"

DEFAULTS = {
    "bind": "0.0.0.0",
    "port": 8787,
    "token": "",
    "opencode_cli": "",
    "sse_retry_ms": 2000,
    "reconcile_ms": 5000,
    "forms_refresh_ms": 15000,
    "titles_refresh_ms": 60000,
    "meta_refresh_ms": 10000,
    "message_refresh_ms": 4000,
    "message_idle_refresh_ms": 20000,
    "http_timeout_ms": 8000,
    "claude_wait_ms": 90000,
    "permission_grace_ms": 300000,
    "max_sessions": 5,
    "max_text": 160,
}


def now() -> float:
    return time.time()


def log(msg: str) -> None:
    print(f"[{datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


def ascii_text(value) -> str:
    if value is None:
        return ""
    text = unicodedata.normalize("NFKD", str(value))
    return text.encode("ascii", "ignore").decode("ascii")


def short(value, limit: int = 160) -> str:
    if value is None:
        return ""
    text = ascii_text(value).replace("\r", " ").replace("\n", " ").strip()
    if len(text) <= limit:
        return text
    return text[: max(0, limit - 3)] + "..."


# Colores elegidos para que se lean tanto en tema oscuro como claro.
LVGL_HEAD_COLOR = "0EA5E9"
LVGL_BOLD_COLOR = "0EA5E9"
LVGL_CODE_COLOR = "D97706"
LVGL_LINK_COLOR = "2563EB"
LVGL_MUTED_COLOR = "64748B"

_INLINE_RE = re.compile(
    r"(`[^`\n]+`"
    r"|!\[[^\]\n]*\]\([^)\n]*\)"
    r"|\[[^\]\n]+\]\([^)\n]*\)"
    r"|\*\*[^*\n]+\*\*"
    r"|(?<!\w)__[^_\n]+__(?!\w)"
    r"|~~[^~\n]+~~"
    r"|(?<!\w)\*[^*\n]+\*(?!\w)"
    r"|(?<!\w)_[^_\n]+_(?!\w)"
    r"|<https?://[^>\s]+>)"
)
_LINK_RE = re.compile(r"^(!?)\[([^\]]*)\]\(([^)]*)\)$")


def lvgl_escape_text(value) -> str:
    """Escapa el caracter de comando de color de LVGL."""
    return ascii_text(value).replace("#", "##")


def _lvgl_escape(text: str) -> str:
    return text.replace("#", "##")


def _lvgl_color(text: str, color: str) -> str:
    if not text:
        return ""
    return f"#{color} {_lvgl_escape(text)}#"


def _strip_md(text: str) -> str:
    text = re.sub(r"`([^`\n]*)`", r"\1", text)
    text = re.sub(r"!\[([^\]]*)\]\([^)]*\)", r"\1", text)
    text = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", text)
    text = re.sub(r"(?<!\w)__([^_\n]+)__(?!\w)", r"\1", text)
    text = re.sub(r"\*\*([^*\n]+)\*\*", r"\1", text)
    text = re.sub(r"~~([^~\n]+)~~", r"\1", text)
    text = re.sub(r"(?<!\w)\*([^*\n]+)\*(?!\w)", r"\1", text)
    text = re.sub(r"(?<!\w)_([^_\n]+)_(?!\w)", r"\1", text)
    return text


def _inline_markdown(text: str) -> str:
    out: list[str] = []
    pos = 0
    for match in _INLINE_RE.finditer(text):
        out.append(_lvgl_escape(text[pos:match.start()]))
        token = match.group(0)
        if token.startswith("`") and token.endswith("`") and len(token) >= 2:
            out.append(_lvgl_color(token[1:-1], LVGL_CODE_COLOR))
        elif token.startswith("![") or token.startswith("["):
            link = _LINK_RE.match(token)
            if link:
                image, label, url = link.groups()
                label = _strip_md(label).strip()
                url = url.strip()
                shown = label or url
                if label and url and label != url:
                    shown = f"{label} ({url})"
                if image:
                    shown = "Imagen: " + shown
                out.append(_lvgl_color(shown, LVGL_LINK_COLOR))
            else:
                out.append(_lvgl_escape(token))
        elif token.startswith("**") and token.endswith("**"):
            out.append(_lvgl_color(_strip_md(token[2:-2]).strip(), LVGL_BOLD_COLOR))
        elif token.startswith("__") and token.endswith("__"):
            out.append(_lvgl_color(_strip_md(token[2:-2]).strip(), LVGL_BOLD_COLOR))
        elif token.startswith("~~") and token.endswith("~~"):
            out.append(_lvgl_escape(_strip_md(token[2:-2])))
        elif token.startswith("<http"):
            out.append(_lvgl_color(token[1:-1], LVGL_LINK_COLOR))
        elif token.startswith("*") and token.endswith("*"):
            out.append(_lvgl_escape(_strip_md(token[1:-1])))
        elif token.startswith("_") and token.endswith("_"):
            out.append(_lvgl_escape(_strip_md(token[1:-1])))
        else:
            out.append(_lvgl_escape(token))
        pos = match.end()
    out.append(_lvgl_escape(text[pos:]))
    return "".join(out)


def markdown_to_lvgl(value, limit: int = 4096) -> str:
    """Convierte Markdown a texto con etiquetas de color de LVGL.

    El panel lo convierte en spans: los bloques de codigo se agrupan en un solo
    span con sus saltos de linea dentro para que LVGL no los colapse.
    """
    text = ascii_text(value or "")
    text = text.replace("\r\n", "\n").replace("\r", "\n").expandtabs(4)
    lines = text.split("\n")
    out: list[str] = []
    in_code = False
    code_lines: list[str] = []
    for raw in lines:
        line = raw.rstrip()
        stripped = line.lstrip()
        fence = re.match(r"^(```+|~~~+)", stripped)
        if fence:
            if not in_code:
                in_code = True
                code_lines = []
            else:
                in_code = False
                if code_lines:
                    out.append(_lvgl_color("\n".join(code_lines), LVGL_CODE_COLOR))
                code_lines = []
                out.append("")
            continue
        if in_code:
            code_lines.append(line)
            continue
        if not stripped:
            out.append("")
            continue

        line = re.sub(r"<!--.*?-->", "", line)
        line = re.sub(r"</?[a-zA-Z][a-zA-Z0-9-]*(?:\s[^>]*)?>", "", line)

        if re.match(r"^\s*([-*_])(?:\s*\1){2,}\s*$", line):
            out.append(_lvgl_color("-----", LVGL_MUTED_COLOR))
            continue

        heading = re.match(r"^\s{0,3}(#{1,6})\s+(.*?)\s*#*\s*$", line)
        if heading:
            content = _strip_md(heading.group(2)).strip()
            if content:
                out.append(_lvgl_color(content.upper(), LVGL_HEAD_COLOR))
            continue

        quote = re.match(r"^\s*>\s?(.*)$", line)
        if quote:
            out.append("> " + _inline_markdown(quote.group(1)))
            continue

        if ("|" in line and
                re.match(r"^\s*\|?\s*:?-{2,}:?\s*(\|\s*:?-{2,}:?\s*)+\|?\s*$", line)):
            out.append(_lvgl_color("-----", LVGL_MUTED_COLOR))
            continue

        if stripped.startswith("|") or (stripped.count("|") >= 2 and stripped.endswith("|")):
            cells = [cell.strip() for cell in stripped.strip("|").split("|")]
            out.append(_inline_markdown(" | ".join(cells)))
            continue

        item = re.match(r"^(\s*)([-*+]|\d+[.)])\s+(.*)$", line)
        if item:
            indent, marker, content = item.groups()
            marker = "-" if marker in ("-", "*", "+") else marker
            out.append(indent + marker + " " + _inline_markdown(content))
            continue

        out.append(_inline_markdown(line))

    if in_code and code_lines:
        out.append(_lvgl_color("\n".join(code_lines), LVGL_CODE_COLOR))

    collapsed: list[str] = []
    for line in out:
        if line == "" and collapsed and collapsed[-1] == "":
            continue
        collapsed.append(line)
    while collapsed and collapsed[0] == "":
        collapsed.pop(0)
    while collapsed and collapsed[-1] == "":
        collapsed.pop()

    kept: list[str] = []
    total = 0
    for line in collapsed:
        if total + len(line) + 1 > limit:
            kept.append("...")
            break
        kept.append(line)
        total += len(line) + 1
    return "\n".join(kept)



def first(data: dict, *keys):
    for key in keys:
        if key in data and data[key] is not None:
            return data[key]
    return None


def token_total(tokens) -> int:
    if not isinstance(tokens, dict):
        return 0
    return (int(tokens.get("input") or 0) + int(tokens.get("output") or 0) +
            int(tokens.get("reasoning") or 0))


def risk_level(action, resources, message: str = "") -> str:
    parts = [str(action or "")]
    if isinstance(resources, list):
        parts.extend(str(item) for item in resources if item is not None)
    parts.append(str(message or ""))
    text = " ".join(parts).lower()
    high = ("rm -rf", "sudo ", "mkfs", "format ", "shutdown", "reboot",
            "dd if=", "chmod 777", "diskutil")
    medium = ("bash", "shell", "write", "edit", "delete", "patch", "install")
    if any(marker in text for marker in high):
        return "high"
    if any(marker in text for marker in medium):
        return "medium"
    return "low"


def message_created(message: dict) -> float:
    if not isinstance(message, dict):
        return 0.0
    time_info = message.get("time")
    if isinstance(time_info, dict):
        created = time_info.get("created")
        if isinstance(created, (int, float)):
            return float(created)
    return 0.0


def lan_ip() -> str:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.connect(("8.8.8.8", 80))
        return sock.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        sock.close()


def newest_executable(paths: list[Path]) -> str | None:
    existing = [path for path in paths if path.is_file()]
    if os.name != "nt":
        existing = [path for path in existing if os.access(path, os.X_OK)]
    if not existing:
        return None

    def version_key(path: Path):
        text = path.parent.name + " " + path.name
        return tuple(int(part) for part in re.findall(r"\d+", text))

    return str(sorted(existing, key=version_key)[-1])


def find_opencode_cli(cfg: dict, base_dir: Path) -> str | None:
    configured = str(cfg.get("opencode_cli") or "").strip()
    if configured:
        path = Path(configured).expanduser()
        if not path.is_absolute():
            path = (base_dir / path).resolve()
        return str(path) if path.exists() else None

    for name in ("opencode-cli", "opencode"):
        found = shutil.which(name)
        if found:
            return found

    if os.name == "nt":
        root = Path(os.environ.get("APPDATA", "")) / "ai.opencode.desktop" / "cli"
        if root.exists():
            found = newest_executable(list(root.glob("*/opencode-cli.exe")))
            if found:
                return found
    else:
        home = Path.home()
        candidates: list[Path] = []
        for rel in (
            "~/.opencode/bin/opencode-cli",
            "~/.opencode/bin/opencode",
            "~/.local/bin/opencode-cli",
            "~/.local/bin/opencode",
            "~/.local/share/opencode/bin/opencode",
            "~/.cache/opencode/bin/opencode-cli",
            "~/.cache/opencode/bin/opencode",
        ):
            candidates.append(Path(rel).expanduser())
        for root in (
            home / ".config" / "ai.opencode.desktop" / "cli",
            home / ".local" / "share" / "ai.opencode.desktop" / "cli",
            home / ".cache" / "ai.opencode.desktop" / "cli",
        ):
            if root.exists():
                candidates.extend(root.glob("*/opencode-cli"))
                candidates.extend(root.glob("*/opencode"))
                candidates.extend(root.glob("opencode-cli"))
                candidates.extend(root.glob("opencode"))
        for system_path in (
            "/usr/local/bin/opencode-cli",
            "/usr/bin/opencode-cli",
            "/usr/local/bin/opencode",
            "/usr/bin/opencode",
            "/opt/opencode/opencode",
            "/snap/bin/opencode",
        ):
            candidates.append(Path(system_path))
        found = newest_executable(candidates)
        if found:
            return found

    return None


def format_tool(tool, payload) -> str:
    if not tool and isinstance(payload, dict):
        if payload.get("command") or payload.get("cmd"):
            tool = "shell"
        elif payload.get("filePath") or payload.get("file_path") or payload.get("path") or payload.get("file"):
            tool = "file"
    name = short(tool or "tool", 40)
    if isinstance(payload, dict):
        for key in ("command", "cmd"):
            if payload.get(key):
                return short(f"{name}: {payload[key]}", 120)
        for key in ("filePath", "file_path", "path", "file"):
            if payload.get(key):
                return short(f"{name}: {payload[key]}", 120)
        if payload.get("description"):
            return short(f"{name}: {payload['description']}", 120)
        try:
            return short(f"{name}: {json.dumps(payload, ensure_ascii=False)}", 120)
        except (TypeError, ValueError):
            return short(f"{name}: {payload}", 120)
    if payload:
        return short(f"{name}: {payload}", 120)
    return name


def claude_timestamp(value) -> float:
    if not value:
        return 0.0
    try:
        text = str(value).replace("Z", "+00:00")
        return datetime.fromisoformat(text).timestamp()
    except (TypeError, ValueError):
        return 0.0


def claude_content_text(message: dict) -> tuple[str, str]:
    """Devuelve (texto visible, pensamiento) de un mensaje de Claude."""
    if not isinstance(message, dict):
        return "", ""
    content = message.get("content")
    if isinstance(content, str):
        return content.strip(), ""
    texts: list[str] = []
    thoughts: list[str] = []
    tools: list[str] = []
    if isinstance(content, list):
        for part in content:
            if not isinstance(part, dict):
                continue
            ptype = part.get("type")
            if ptype == "text":
                text = str(part.get("text") or "").strip()
                if text:
                    texts.append(text)
            elif ptype == "thinking":
                text = str(part.get("thinking") or part.get("text") or "").strip()
                if text:
                    thoughts.append(text)
            elif ptype == "tool_use":
                tools.append(format_tool(part.get("name"), part.get("input") or {}))
    if texts:
        return "\n\n".join(texts), "\n\n".join(thoughts)
    if thoughts:
        return "\n\n".join(thoughts), ""
    if tools:
        return tools[-1], ""
    return "", ""


def claude_usage_tokens(usage) -> int:
    if not isinstance(usage, dict):
        return 0
    return (int(usage.get("input_tokens") or 0) +
            int(usage.get("output_tokens") or 0) +
            int(usage.get("cache_creation_input_tokens") or 0))


def read_jsonl_tail(path: str, max_bytes: int = 524288) -> list[dict]:
    start = 0
    data = b""
    try:
        file_path = Path(path)
        if not file_path.exists():
            return []
        with file_path.open("rb") as handle:
            handle.seek(0, os.SEEK_END)
            size = handle.tell()
            start = max(0, size - max_bytes)
            handle.seek(start)
            data = handle.read()
    except OSError:
        return []
    lines = data.splitlines()
    if start > 0 and lines:
        lines = lines[1:]
    items: list[dict] = []
    for raw in lines:
        try:
            value = json.loads(raw.decode("utf-8", "replace"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            continue
        if isinstance(value, dict):
            items.append(value)
    return items


class Bridge:
    def __init__(self, config: dict, base_dir: Path):
        self.cfg = config
        self.base_dir = base_dir
        self.lock = threading.RLock()
        self.state_cond = threading.Condition()
        self.state_version = 0
        self.sse_clients = 0
        self.started = now()
        self.updated = now()
        self.opencode_online = False
        self.sessions: dict[str, dict] = {}
        self.titles: dict[str, str] = {}
        self.meta: dict[str, dict] = {}
        self.meta_items: dict[str, dict] = {}
        self.permissions: dict[str, dict] = {}
        self.forms: dict[str, dict] = {}
        self.last_event = ""
        self.last_event_at = 0.0
        self.events: list[dict] = []
        self.last_cli_error = ""
        self.cli = find_opencode_cli(config, base_dir)
        self.cli_prefix = [sys.executable] if self.cli and self.cli.lower().endswith(".py") else []
        self._stop = threading.Event()
        self._sse_proc: subprocess.Popen | None = None
        self._sse_thread: threading.Thread | None = None
        self._reconcile_thread: threading.Thread | None = None
        self._titles_at = 0.0
        self._meta_at = 0.0
        self._forms_at = 0.0

    # ---------------------------------------------------------------- state

    def touch(self) -> None:
        self.updated = now()
        with self.state_cond:
            self.state_version += 1
            self.state_cond.notify_all()

    def ensure_session(self, sid: str, title: str | None = None) -> dict:
        if not sid:
            sid = "unknown"
        session = self.sessions.get(sid)
        if session is None:
            meta = self.meta.get(sid) or {}
            session = {
                "id": sid,
                "title": title or self.titles.get(sid) or f"Sesion {sid[-6:]}",
                "status": "running",
                "agent": short(meta.get("agent") or "", 30),
                "model": short(meta.get("model") or "", 40),
                "task": "",
                "taskSince": 0.0,
                "lastEvent": "",
                "lastEventAt": 0.0,
                "project": "",
                "phase": "",
                "preview": "",
                "previewKind": "",
                "agents": "",
                "detail": "",
                "detailKind": "",
                "tokensTotal": 0,
                "taskTokens": 0,
                "tokensPerSec": 0.0,
                "taskStartedAt": 0.0,
                "messageStats": {},
                "messageStatsKey": 0.0,
                "taskElapsed": 0,
                "outcome": "",
                "messagesAt": 0.0,
            }
            self.sessions[sid] = session
        elif title and not session.get("title"):
            session["title"] = title
        return session

    def ensure_claude_session(self, sid: str, event: dict) -> dict:
        key = "claude:" + sid
        cwd = str(event.get("cwd") or "").strip()
        project = short(Path(cwd.rstrip("\\/")).name if cwd else "Claude Code", 40)
        with self.lock:
            session = self.sessions.get(key)
            if session is None:
                session = {
                    "id": key,
                    "title": project or "Claude Code",
                    "status": "idle",
                    "agent": "claude",
                    "model": "",
                    "task": "",
                    "taskSince": 0.0,
                    "lastEvent": "",
                    "lastEventAt": 0.0,
                    "project": project,
                    "phase": "waiting",
                    "preview": "",
                    "previewKind": "text",
                    "agents": "claude",
                    "detail": "",
                    "detailKind": "text",
                    "tokensTotal": 0,
                    "taskTokens": 0,
                    "tokensPerSec": 0.0,
                    "taskStartedAt": 0.0,
                    "taskElapsed": 0,
                    "outcome": "",
                    "messagesAt": 0.0,
                    "transcriptAt": 0.0,
                    "source": "claude",
                    "claudeSessionID": sid,
                    "transcript": str(event.get("transcript_path") or ""),
                }
                self.sessions[key] = session
            if event.get("transcript_path"):
                session["transcript"] = str(event["transcript_path"])
            if cwd:
                session["project"] = project
            self.touch()
            return session

    def refresh_claude_transcript(self, session: dict, force: bool = False) -> None:
        path = str(session.get("transcript") or "").strip()
        if not path:
            return
        current = now()
        if not force and current - float(session.get("transcriptAt") or 0.0) < 2.0:
            return
        items = read_jsonl_tail(path)
        if not items:
            session["transcriptAt"] = current
            return

        custom_title = ""
        first_prompt = ""
        last_model = ""
        last_assistant: dict | None = None
        last_assistant_at = 0.0
        last_user_index = -1
        last_user_at = 0.0
        last_at = 0.0
        total_tokens = 0
        task_tokens = 0

        for index, item in enumerate(items):
            itype = item.get("type")
            ts = claude_timestamp(item.get("timestamp"))
            if ts:
                last_at = max(last_at, ts)
            if itype in ("custom-title", "agent-name"):
                title = item.get("customTitle") or item.get("agentName")
                if title:
                    custom_title = str(title).strip()
            elif itype == "user":
                msg = item.get("message") if isinstance(item.get("message"), dict) else {}
                text, _ = claude_content_text(msg)
                if text and not text.startswith("<") and not first_prompt:
                    first_prompt = text
                if not item.get("isSidechain"):
                    last_user_index = index
                    if ts:
                        last_user_at = ts
            elif itype == "assistant":
                msg = item.get("message") if isinstance(item.get("message"), dict) else {}
                model = msg.get("model")
                if model:
                    last_model = str(model)
                usage = claude_usage_tokens(msg.get("usage"))
                total_tokens += usage
                last_assistant = item
                if ts:
                    last_assistant_at = ts
                if index > last_user_index:
                    task_tokens += usage

        detail = ""
        detail_kind = "text"
        if last_assistant:
            msg = last_assistant.get("message") if isinstance(last_assistant.get("message"), dict) else {}
            text, thought = claude_content_text(msg)
            if text:
                detail = text
                detail_kind = "answer" if session.get("status") == "idle" else "text"
            elif thought:
                detail = thought
                detail_kind = "think"
            else:
                content = msg.get("content") if isinstance(msg.get("content"), list) else []
                tools = [format_tool(part.get("name"), part.get("input") or {})
                         for part in content
                         if isinstance(part, dict) and part.get("type") == "tool_use"]
                if tools:
                    detail = tools[-1]
                    detail_kind = "tool"

        with self.lock:
            if self.sessions.get(session.get("id")) is not session:
                return
            if custom_title:
                session["title"] = short(custom_title, 60)
            elif first_prompt:
                session["title"] = short(first_prompt, 60)
            if last_model:
                session["model"] = short(last_model, 40)
                session["agent"] = "claude"
                session["agents"] = "claude"
            if total_tokens:
                session["tokensTotal"] = total_tokens
            if task_tokens or last_user_index >= 0:
                session["taskTokens"] = task_tokens
            if detail:
                start = float(session.get("taskStartedAt") or 0.0)
                if not start or last_assistant_at >= start - 1.0:
                    session["detail"] = ascii_text(detail)[:8192]
                    session["detailKind"] = detail_kind
                    session["preview"] = short(detail, 180)
                    session["previewKind"] = detail_kind
                    if session.get("status") == "running" and session.get("phase") not in ("executing", "tool", "waiting"):
                        session["phase"] = "responding"
                    elif session.get("status") == "idle" and session.get("phase") in ("thinking", "responding", "executing", "tool"):
                        session["phase"] = "done"
            start = float(session.get("taskStartedAt") or 0.0) or last_user_at
            if start:
                session["taskElapsed"] = int(max(0, current - start))
            if last_at:
                session["lastEventAt"] = max(float(session.get("lastEventAt") or 0.0), last_at)
            session["transcriptAt"] = current
            self.touch()

    def update_claude_session(self, session: dict, event: dict, hook: str) -> None:
        now_ts = now()
        tool = str(event.get("tool_name") or "").strip()
        tool_input = event.get("tool_input") if isinstance(event.get("tool_input"), dict) else {}
        with self.lock:
            session["status"] = "running"
            session["lastEventAt"] = now_ts
            if hook == "SessionStart":
                session["status"] = "idle"
                session["phase"] = "waiting"
                session["lastEvent"] = "Sesion iniciada"
                session["preview"] = "Sesion iniciada"
                session["previewKind"] = "text"
            elif hook == "UserPromptSubmit":
                prompt = str(event.get("prompt") or "").strip()
                session["phase"] = "thinking"
                session["task"] = short(prompt, 120)
                session["taskSince"] = now_ts
                session["taskStartedAt"] = now_ts
                session["taskElapsed"] = 0
                session["taskTokens"] = 0
                session["tokensPerSec"] = 0.0
                session["outcome"] = ""
                session["lastEvent"] = "Prompt enviado"
                session["preview"] = short(prompt or "Prompt enviado", 180)
                session["previewKind"] = "text"
                session["detail"] = ascii_text(prompt)[:8192]
                session["detailKind"] = "text"
                self.set_event("Prompt enviado")
            elif hook == "PreToolUse":
                formatted = format_tool(tool, tool_input)
                session["phase"] = "waiting" if tool == "AskUserQuestion" else "executing"
                session["task"] = formatted
                if not session.get("taskSince"):
                    session["taskSince"] = now_ts
                if not session.get("taskStartedAt"):
                    session["taskStartedAt"] = now_ts
                session["lastEvent"] = "Herramienta " + short(tool or "claude", 40)
                session["preview"] = formatted
                session["previewKind"] = "tool"
                session["detail"] = ascii_text(formatted)[:8192]
                session["detailKind"] = "tool"
                self.set_event("Herramienta " + short(tool or "claude", 40))
            elif hook == "PermissionRequest":
                formatted = format_tool(tool, tool_input)
                session["phase"] = "waiting"
                session["lastEvent"] = "Permiso pendiente"
                session["preview"] = formatted
                session["previewKind"] = "tool"
                session["detail"] = ascii_text(formatted)[:8192]
                session["detailKind"] = "tool"
            elif hook == "PostToolUse":
                session["phase"] = "responding"
                session["lastEvent"] = "Herramienta completada"
                self.set_event("Herramienta completada")
            elif hook == "PostToolUseFailure":
                session["phase"] = "thinking"
                session["lastEvent"] = "Herramienta fallida"
                self.set_event("Herramienta fallida")
            elif hook == "Stop":
                session["status"] = "idle"
                session["phase"] = "done"
                session["outcome"] = "succeeded"
                session["task"] = ""
                session["lastEvent"] = "Respuesta completada"
                self.set_event("Respuesta completada")
            elif hook == "SessionEnd":
                session["status"] = "idle"
                session["phase"] = "done"
                session["lastEvent"] = "Sesion finalizada"
            elif hook == "Notification":
                message = str(event.get("message") or "Notificacion de Claude").strip()
                session["lastEvent"] = short(message, 120)
                if "permission" in message.lower() or "approval" in message.lower():
                    session["phase"] = "waiting"
            elif hook == "PreCompact":
                session["lastEvent"] = "Compactando contexto"
            elif hook == "SubagentStop":
                session["lastEvent"] = "Subagente completado"
            self.touch()

    def wait_claude_permission(self, session: dict, event: dict) -> dict:
        tool = str(event.get("tool_name") or "claude").strip()
        tool_input = event.get("tool_input") if isinstance(event.get("tool_input"), dict) else {}
        formatted = format_tool(tool, tool_input)
        rid = "clperm_" + uuid.uuid4().hex[:12]
        waiter = threading.Event()
        item = {
            "kind": "permission",
            "id": rid,
            "sessionID": session.get("id"),
            "created": now(),
            "action": short(tool or "permiso", 80),
            "resources": [formatted],
            "message": "Permiso solicitado por Claude Code",
            "source": "claude",
            "canAlways": False,
            "waiter": waiter,
            "decision": "",
        }
        with self.lock:
            self.permissions[rid] = item
            self.set_event("Permiso pendiente")
            self.touch()
        waiter.wait(max(1.0, float(self.cfg.get("claude_wait_ms") or 90000) / 1000.0))
        with self.lock:
            self.permissions.pop(rid, None)
            decision = str(item.get("decision") or "")
            self.touch()
        if decision == "allow":
            return {"ok": True, "action": "allow"}
        if decision == "deny":
            return {"ok": True, "action": "deny"}
        return {"ok": True, "action": "ask"}

    def wait_claude_question(self, session: dict, event: dict) -> dict:
        tool_input = event.get("tool_input") if isinstance(event.get("tool_input"), dict) else {}
        questions = tool_input.get("questions") if isinstance(tool_input.get("questions"), list) else []
        if len(questions) != 1 or not isinstance(questions[0], dict):
            return {"ok": True, "action": "ask"}
        question = questions[0]
        question_text = str(question.get("question") or question.get("header") or "Pregunta").strip()
        multi = bool(question.get("multiSelect"))
        options = []
        for option in (question.get("options") or []):
            if not isinstance(option, dict):
                continue
            label = str(option.get("label") or option.get("value") or "").strip()
            if label:
                options.append({"value": label, "label": label})
        fid = "clq_" + uuid.uuid4().hex[:12]
        waiter = threading.Event()
        item = {
            "kind": "form",
            "id": fid,
            "sessionID": session.get("id"),
            "created": now(),
            "title": short(question.get("header") or "Pregunta de Claude", 80),
            "fields": [{
                "key": "q0",
                "title": short(question_text, 180),
                "description": "",
                "type": "multiselect" if multi else "string",
                "required": True,
                "placeholder": "",
                "default": None,
                "custom": True,
                "options": options[:4],
            }],
            "source": "claude",
            "questionText": question_text,
            "multi": multi,
            "waiter": waiter,
            "answers": {},
        }
        with self.lock:
            self.forms[fid] = item
            self.set_event("Pregunta pendiente")
            self.touch()
        waiter.wait(max(1.0, float(self.cfg.get("claude_wait_ms") or 90000) / 1000.0))
        with self.lock:
            self.forms.pop(fid, None)
            answers = item.get("answers") if isinstance(item.get("answers"), dict) else {}
            self.touch()
        if not answers:
            return {"ok": True, "action": "ask"}
        value = answers.get("q0")
        if multi:
            if isinstance(value, list):
                selected = [str(v) for v in value]
            else:
                selected = [str(value)] if value is not None else []
            answer_value = selected
        else:
            answer_value = str(value if value is not None else "")
        return {"ok": True, "action": "answer", "answers": {question_text: answer_value}}

    def handle_claude_hook(self, event: dict, wait: bool = True):
        if not isinstance(event, dict):
            return 400, {"ok": False, "error": "evento invalido"}
        hook = str(event.get("hook_event_name") or event.get("hookEventName") or "").strip()
        sid = str(event.get("session_id") or event.get("sessionId") or "").strip()
        if not hook or not sid:
            return 400, {"ok": False, "error": "faltan hook_event_name o session_id"}
        session = self.ensure_claude_session(sid, event)
        self.update_claude_session(session, event, hook)
        self.refresh_claude_transcript(session, force=True)
        if wait and hook == "PermissionRequest":
            tool = str(event.get("tool_name") or "")
            if tool == "AskUserQuestion":
                return 200, {"ok": True, "action": "ask"}
            return 200, self.wait_claude_permission(session, event)
        if wait and hook == "PreToolUse" and str(event.get("tool_name") or "") == "AskUserQuestion":
            return 200, self.wait_claude_question(session, event)
        return 200, {"ok": True, "action": "ask"}

    def update_session_from_event(self, sid: str, data: dict) -> dict:
        session = self.ensure_session(sid)
        agent = first(data, "agent", "agentID")
        model = first(data, "model", "modelID")
        if isinstance(agent, dict):
            agent = first(agent, "id", "name")
        if isinstance(model, dict):
            model = first(model, "id", "name")
        if agent:
            session["agent"] = short(agent, 30)
        if model:
            session["model"] = short(model, 40)
        return session

    def set_event(self, text: str) -> None:
        text = short(text, 160)
        self.last_event = text
        self.last_event_at = now()
        if (not self.events or self.events[-1]["text"] != text or
                self.last_event_at - self.events[-1]["at"] > 2):
            self.events.append({"text": text, "at": self.last_event_at})
            if len(self.events) > 12:
                self.events = self.events[-12:]
        self.touch()

    def apply_session_meta(self, session: dict, item: dict, current: float) -> None:
        tokens = token_total(item.get("tokens"))
        session["tokensTotal"] = tokens

        outcome = str(item.get("outcome") or "")
        if outcome:
            session["outcome"] = outcome

        location = item.get("location") if isinstance(item.get("location"), dict) else {}
        directory = str(location.get("directory") or "").strip()
        if directory:
            session["project"] = short(Path(directory.rstrip("\\/")).name, 40)

        time_info = item.get("time") if isinstance(item.get("time"), dict) else {}
        busy = time_info.get("busy") or 0
        idle = time_info.get("idle") or 0
        if isinstance(busy, (int, float)) and busy:
            session["taskStartedAt"] = float(busy) / 1000.0
        if session.get("status") == "running" and isinstance(busy, (int, float)) and busy:
            session["taskElapsed"] = int(max(0, current * 1000 - busy) / 1000)
        elif (isinstance(idle, (int, float)) and idle and
              isinstance(busy, (int, float)) and busy and idle >= busy):
            session["taskElapsed"] = int((idle - busy) / 1000)

        if not session.get("phase"):
            if session.get("status") == "running":
                session["phase"] = "thinking"
            elif outcome == "succeeded":
                session["phase"] = "done"
            elif outcome == "failed":
                session["phase"] = "done"
            else:
                session["phase"] = "waiting"
        if not session.get("agents"):
            session["agents"] = session.get("agent") or ""

    def refresh_messages(self, current: float, force: bool = False) -> None:
        with self.lock:
            sessions = list(self.sessions.values())
        for session in sessions:
            sid = session.get("id")
            if not sid:
                continue
            if session.get("source") == "claude":
                continue
            interval = self.cfg["message_refresh_ms"] if session.get("status") == "running" else self.cfg["message_idle_refresh_ms"]
            if not force and current - float(session.get("messagesAt") or 0) < interval / 1000.0:
                continue
            task_start = float(session.get("taskStartedAt") or 0.0)
            stats_key = round(task_start, 3)
            stats = session.get("messageStats")
            if not isinstance(stats, dict):
                stats = {}
                session["messageStats"] = stats
            if round(float(session.get("messageStatsKey") or 0.0), 3) != stats_key:
                stats.clear()
                session["messageStatsKey"] = stats_key
            # Al reiniciar el puente hay que reconstruir el acumulado de la
            # tarea; luego basta con refrescar los ultimos mensajes.
            limit = 100 if not stats else 3
            data, err = self.run_cli(["api", "get", f"/api/session/{sid}/message?limit={limit}"])
            if err or not data:
                continue
            items = data.get("data") if isinstance(data, dict) else data
            if not isinstance(items, list) or not items:
                continue

            for message in items:
                if not isinstance(message, dict) or message.get("type") != "assistant":
                    continue
                tokens = message.get("tokens")
                if not isinstance(tokens, dict):
                    continue
                created = message_created(message) / 1000.0
                if task_start and created and created < task_start - 1.0:
                    continue
                gen_tokens = int(tokens.get("output") or 0) + int(tokens.get("reasoning") or 0)
                task_tokens_item = (int(tokens.get("input") or 0) +
                                    int(tokens.get("output") or 0) +
                                    int(tokens.get("reasoning") or 0))
                # La tasa real de OpenCode mide solo el tiempo generando
                # (reasoning/texto), no las esperas de herramientas.
                duration_ms = 0.0
                parts = message.get("content") if isinstance(message.get("content"), list) else []
                for part in parts:
                    if not isinstance(part, dict):
                        continue
                    if part.get("type") not in ("reasoning", "text"):
                        continue
                    part_time = part.get("time") if isinstance(part.get("time"), dict) else {}
                    started = part_time.get("created")
                    finished = part_time.get("completed")
                    if (isinstance(started, (int, float)) and isinstance(finished, (int, float)) and
                            finished > started):
                        duration_ms += float(finished - started)
                if duration_ms <= 0:
                    gen_tokens = 0
                key = str(message.get("id") or message_created(message))
                stats[key] = {
                    "tokens": task_tokens_item,
                    "gen": gen_tokens,
                    "ms": duration_ms,
                }

            task_tokens = sum(int(value.get("tokens") or 0) for value in stats.values())
            gen_tokens = sum(int(value.get("gen") or 0) for value in stats.values())
            gen_ms = sum(float(value.get("ms") or 0.0) for value in stats.values())
            tokens_per_sec = (gen_tokens / (gen_ms / 1000.0)) if gen_ms > 0 else 0.0

            assistant_items: list[dict] = []
            agents: list[str] = []
            for message in items:
                if not isinstance(message, dict) or message.get("type") != "assistant":
                    continue
                agent = str(message.get("agent") or "").strip()
                if agent and agent not in agents:
                    agents.append(agent)
                assistant_items.append(message)
            if not assistant_items:
                continue
            assistant_items.sort(key=message_created, reverse=True)
            latest = assistant_items[0]

            parts = latest.get("content") if isinstance(latest.get("content"), list) else []
            running_tool = None
            last_text = ""
            last_reason = ""
            texts: list[str] = []
            for part in parts:
                if not isinstance(part, dict):
                    continue
                ptype = part.get("type")
                if ptype == "text":
                    text = str(part.get("text") or "").strip()
                    if text:
                        texts.append(text)
            for part in reversed(parts):
                if not isinstance(part, dict):
                    continue
                ptype = part.get("type")
                if ptype == "text":
                    if not last_text:
                        last_text = str(part.get("text") or "").strip()
                elif ptype == "reasoning":
                    if not last_reason:
                        last_reason = str(part.get("text") or "").strip()
                elif ptype == "tool":
                    state = part.get("state") if isinstance(part.get("state"), dict) else {}
                    if state.get("status") in ("running", "started", "pending"):
                        running_tool = part
                        break

            # Si el mensaje mas reciente no trae texto (por ejemplo, solo una
            # herramienta), usa la ultima respuesta de texto anterior.
            if not texts and not running_tool:
                for message in assistant_items[1:]:
                    prev_parts = message.get("content") if isinstance(message.get("content"), list) else []
                    for part in prev_parts:
                        if not isinstance(part, dict):
                            continue
                        if part.get("type") == "text":
                            text = str(part.get("text") or "").strip()
                            if text:
                                texts.append(text)
                    if texts:
                        break
            if not last_text:
                for message in assistant_items[1:]:
                    prev_parts = message.get("content") if isinstance(message.get("content"), list) else []
                    for part in reversed(prev_parts):
                        if isinstance(part, dict) and part.get("type") == "text" and not last_text:
                            last_text = str(part.get("text") or "").strip()
                    if last_text:
                        break
            if not last_reason:
                for message in assistant_items[1:]:
                    prev_parts = message.get("content") if isinstance(message.get("content"), list) else []
                    for part in reversed(prev_parts):
                        if isinstance(part, dict) and part.get("type") == "reasoning" and not last_reason:
                            last_reason = str(part.get("text") or "").strip()
                    if last_reason:
                        break

            phase = session.get("phase") or ""
            kind = "text"
            preview = ""
            if running_tool:
                state = running_tool.get("state") if isinstance(running_tool.get("state"), dict) else {}
                preview = format_tool(running_tool.get("name"), state.get("input") or {})
                phase = "executing"
                kind = "tool"
            elif last_text:
                preview = last_text
                if session.get("status") == "running":
                    phase = "responding"
                    kind = "text"
                elif session.get("outcome") == "succeeded":
                    phase = "done"
                    kind = "answer"
                else:
                    phase = "waiting"
                    kind = "answer"
            elif last_reason:
                preview = last_reason
                if session.get("status") == "running":
                    phase = "thinking"
                    kind = "think"
                else:
                    phase = "done"
                    kind = "answer"
            else:
                preview = session.get("lastEvent") or session.get("task") or ""
                if session.get("status") == "running":
                    phase = "thinking"

            if running_tool:
                detail = preview
            else:
                detail = "\n\n".join(texts) if texts else last_reason
            if not detail:
                detail = preview
            detail = ascii_text(detail)[:4096]
            agents_text = " + ".join(agents[:3]) if agents else (session.get("agent") or "")

            with self.lock:
                current_session = self.sessions.get(sid)
                if current_session is not session:
                    continue
                session["phase"] = phase
                session["preview"] = short(preview, 180)
                session["previewKind"] = kind
                session["detail"] = detail
                session["detailKind"] = kind
                session["agents"] = short(agents_text, 60)
                session["taskTokens"] = task_tokens
                session["tokensPerSec"] = round(tokens_per_sec, 1)
                session["messagesAt"] = current
                created = message_created(latest) / 1000.0
                if created > float(session.get("lastEventAt") or 0):
                    session["lastEventAt"] = created
                self.touch()

    # ------------------------------------------------------------- pending

    def add_permission(self, data: dict) -> None:
        rid = first(data, "id", "requestID", "requestId")
        if not rid:
            return
        sid = first(data, "sessionID", "sessionId", "session") or ""
        self.ensure_session(sid)
        existing = self.permissions.get(rid)
        self.permissions[rid] = {
            "kind": "permission",
            "id": rid,
            "sessionID": sid,
            "created": (existing or {}).get("created") or now(),
            "seen": now(),
            "action": short(first(data, "action") or "permiso", 80),
            "resources": [short(x, 160) for x in (first(data, "resources") or []) if x is not None],
            "message": short(first(data, "message") or "", 200),
            "metadata": first(data, "metadata") or {},
            "source": first(data, "source") or {},
        }
        self.touch()

    def remove_permission(self, data: dict) -> None:
        for key in ("id", "requestID", "requestId", "permissionID"):
            rid = data.get(key)
            if rid and rid in self.permissions:
                del self.permissions[rid]
                self.touch()
                return

    def prune_permissions(self, seen: set[str], current: float) -> None:
        """No borrar un permiso por un unico sondeo REST vacio.

        El SSE de OpenCode puede anunciar un permiso que la consulta REST no
        lista todavia. Se conserva hasta que pase la ventana de gracia o llegue
        un evento permission.replied.
        """
        grace = max(30.0, float(self.cfg.get("permission_grace_ms") or 300000) / 1000.0)
        for rid, item in list(self.permissions.items()):
            if item.get("source") == "claude" or rid in seen:
                continue
            last = float(item.get("seen") or item.get("created") or 0)
            if current - last > grace:
                del self.permissions[rid]
                log(f"Permiso OpenCode {rid} caducado")
                self.touch()

    def add_form(self, data: dict) -> None:
        fid = first(data, "id", "formID", "formId")
        if not fid:
            return
        sid = first(data, "sessionID", "sessionId", "session") or ""
        self.ensure_session(sid)
        fields = []
        for field in (first(data, "fields") or []):
            if not isinstance(field, dict):
                continue
            options = []
            for option in (field.get("options") or []):
                if isinstance(option, dict):
                    options.append({
                        "value": short(option.get("value"), 80),
                        "label": short(option.get("label"), 60),
                    })
            if field.get("hidden"):
                continue
            fields.append({
                "key": short(field.get("key"), 60),
                "title": short(field.get("title") or field.get("key"), 80),
                "description": short(field.get("description") or "", 160),
                "type": short(field.get("type") or "string", 20),
                "required": bool(field.get("required", False)),
                "placeholder": short(field.get("placeholder") or "", 80),
                "default": field.get("default"),
                "custom": bool(field.get("custom", False)),
                "options": options[:4],
            })
        self.forms[fid] = {
            "kind": "form",
            "id": fid,
            "sessionID": sid,
            "created": now(),
            "title": short(first(data, "title") or "Pregunta", 120),
            "fields": fields[:3],
            "metadata": first(data, "metadata") or {},
        }
        self.touch()

    def remove_form(self, data: dict) -> None:
        for key in ("id", "formID", "formId"):
            fid = data.get(key)
            if fid and fid in self.forms:
                del self.forms[fid]
                self.touch()
                return

    # -------------------------------------------------------------- events

    def handle_event(self, event: dict) -> None:
        etype = str(event.get("type") or event.get("event") or "")
        data = event.get("data")
        if not isinstance(data, dict):
            data = {}

        with self.lock:
            if etype == "server.connected":
                self.opencode_online = True
                return
            if etype == "permission.asked":
                self.add_permission(data)
                log(f"Permiso OpenCode {data.get('id') or '?'} ({data.get('action') or ''})")
                self.set_event(f"Permiso: {data.get('action') or ''}")
                return
            if etype == "permission.replied":
                self.remove_permission(data)
                log(f"Permiso OpenCode {data.get('id') or '?'} respondido")
                self.set_event("Permiso respondido")
                return
            if etype == "form.created":
                self.add_form(data)
                self.set_event(f"Pregunta: {data.get('title') or ''}")
                return
            if etype in ("form.replied", "form.cancelled"):
                self.remove_form(data)
                self.set_event("Pregunta respondida" if etype == "form.replied" else "Pregunta cancelada")
                return

            sid = first(data, "sessionID", "sessionId", "session")
            if etype in ("session.created", "session.renamed"):
                title = first(data, "title", "name")
                if sid and title:
                    self.titles[sid] = short(title, 80)
                    session = self.ensure_session(sid)
                    session["title"] = self.titles[sid]
                self.set_event("Sesion actualizada")
                return

            if etype == "session.tool.called":
                if sid:
                    session = self.update_session_from_event(sid, data)
                    tool = first(data, "name", "tool", "toolName")
                    tool_input = first(data, "input", "args", "arguments") or {}
                    task = format_tool(tool, tool_input)
                    session["task"] = task
                    session["taskSince"] = now()
                    session["lastEvent"] = task
                    session["lastEventAt"] = now()
                    session["status"] = "running"
                self.set_event("Herramienta en ejecucion")
                return

            if etype in ("session.tool.success", "session.tool.failed"):
                if sid:
                    session = self.update_session_from_event(sid, data)
                    done = "completada" if etype == "session.tool.success" else "fallida"
                    task = str(session.get("task") or "").strip()
                    name = str(first(data, "name", "tool", "toolName") or "").strip()
                    if task:
                        session["lastEvent"] = f"{task} ({done})"
                    elif name:
                        session["lastEvent"] = f"Herramienta {name} {done}"
                    else:
                        session["lastEvent"] = f"Herramienta {done}"
                    session["lastEventAt"] = now()
                    session["status"] = "running"
                self.set_event("Herramienta completada" if etype == "session.tool.success" else "Herramienta fallida")
                return

            if etype == "session.execution.started":
                if sid:
                    session = self.update_session_from_event(sid, data)
                    session["status"] = "running"
                self.set_event("Ejecucion iniciada")
                return

            if etype in ("session.execution.succeeded", "session.execution.failed", "session.execution.interrupted"):
                if sid:
                    session = self.update_session_from_event(sid, data)
                    session["status"] = "idle"
                    session["task"] = ""
                if etype == "session.execution.succeeded":
                    self.set_event("Ejecucion completada")
                elif etype == "session.execution.failed":
                    self.set_event("Ejecucion fallida")
                else:
                    self.set_event("Ejecucion interrumpida")
                return

            if etype == "session.idle":
                if sid:
                    session = self.update_session_from_event(sid, data)
                    session["status"] = "idle"
                    session["task"] = ""
                self.set_event("Sesion en reposo")
                return

            if etype in ("session.agent.selected", "session.model.selected"):
                if sid:
                    self.update_session_from_event(sid, data)
                self.set_event("Agente o modelo actualizado")
                return

            if etype == "experimental.job.updated":
                info = data.get("info") if isinstance(data.get("info"), dict) else {}
                job_sid = first(info, "sessionID", "sessionId") or sid
                status = str(first(info, "status") or "")
                if job_sid:
                    session = self.update_session_from_event(job_sid, info)
                    kind = short(first(info, "kind") or "job", 20)
                    title = short(first(info, "title", "command") or "", 120)
                    if status in ("running", "started", "pending"):
                        session["status"] = "running"
                        session["task"] = short(f"{kind}: {title}", 120)
                        started = (info.get("time") or {}).get("started") if isinstance(info.get("time"), dict) else None
                        if isinstance(started, (int, float)) and started > 1e12:
                            session["taskSince"] = started / 1000.0
                        else:
                            session["taskSince"] = now()
                    elif status in ("completed", "exited", "failed", "cancelled"):
                        session["lastEvent"] = short(f"{kind}: {status}", 120)
                        session["lastEventAt"] = now()
                if status in ("running", "started", "pending"):
                    self.set_event("Comando en ejecucion")
                elif status in ("completed", "exited"):
                    self.set_event("Comando completado")
                elif status == "failed":
                    self.set_event("Comando fallido")
                elif status == "cancelled":
                    self.set_event("Comando cancelado")
                else:
                    self.set_event(f"Comando: {status}")
                return

            # Ignore verbose stream events (reasoning/text/step deltas) in the
            # activity feed so the panel only shows meaningful milestones.

    # ---------------------------------------------------------- CLI / REST

    def run_cli(self, args: list[str], timeout: float | None = None):
        if not self.cli:
            return None, "opencode-cli no encontrado"
        cmd = list(self.cli_prefix) + [self.cli] + args
        try:
            proc = subprocess.run(
                cmd,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=timeout or (self.cfg["http_timeout_ms"] / 1000.0),
            )
        except subprocess.TimeoutExpired:
            return None, "opencode-cli agoto el tiempo"
        except OSError as exc:
            return None, f"no se pudo ejecutar opencode-cli: {exc}"

        if proc.returncode != 0:
            message = (proc.stderr or proc.stdout or "").strip()
            return None, message or f"opencode-cli salio con {proc.returncode}"

        out = (proc.stdout or "").strip()
        if not out:
            return {}, None
        try:
            return json.loads(out), None
        except json.JSONDecodeError:
            start = out.find("{")
            end = out.rfind("}")
            if start >= 0 and end > start:
                try:
                    return json.loads(out[start : end + 1]), None
                except json.JSONDecodeError:
                    pass
            return None, f"respuesta no JSON: {short(out, 200)}"

    def reconcile(self) -> None:
        if not self.cli:
            return

        current = time.time()
        if current - self._meta_at >= self.cfg["meta_refresh_ms"] / 1000.0:
            self._meta_at = current
            self._titles_at = current
            data, err = self.run_cli(["api", "get", "/api/session"])
            if err:
                self.last_cli_error = err
            elif data:
                items = data.get("data") if isinstance(data, dict) else data
                if isinstance(items, list):
                    for item in items:
                        if not isinstance(item, dict):
                            continue
                        sid = item.get("id")
                        if not sid:
                            continue
                        self.titles[sid] = short(item.get("title") or self.titles.get(sid) or "", 80)
                        agent = first(item, "agent", "agentID")
                        model = first(item, "model", "modelID")
                        if isinstance(agent, dict):
                            agent = first(agent, "id", "name")
                        if isinstance(model, dict):
                            model = first(model, "id", "name")
                        self.meta[sid] = {
                            "agent": short(agent or "", 30),
                            "model": short(model or "", 40),
                        }
                        self.meta_items[sid] = item

        data, err = self.run_cli(["api", "get", "/api/session/active"])
        active: set[str] = set()
        if err:
            self.last_cli_error = err
        elif data:
            payload = data.get("data") if isinstance(data, dict) else data
            if isinstance(payload, dict):
                active = {str(key) for key in payload.keys()}
            self.opencode_online = True

        with self.lock:
            for sid in active:
                session = self.ensure_session(sid, self.titles.get(sid))
                if session.get("status") != "running":
                    session["taskTokens"] = 0
                    session["tokensPerSec"] = 0.0
                    session["taskStartedAt"] = 0.0
                    session["messageStats"] = {}
                    session["messageStatsKey"] = 0.0
                    session["taskElapsed"] = 0
                    session["phase"] = "thinking"
                    session["preview"] = ""
                    session["previewKind"] = ""
                    session["detail"] = ""
                    session["detailKind"] = ""
                session["status"] = "running"
                if not session.get("phase"):
                    session["phase"] = "thinking"
                if self.titles.get(sid):
                    session["title"] = self.titles[sid]
                meta = self.meta.get(sid) or {}
                if meta.get("agent"):
                    session["agent"] = meta["agent"]
                if meta.get("model"):
                    session["model"] = meta["model"]
            for sid, session in list(self.sessions.items()):
                if session.get("source") == "claude":
                    continue
                if sid not in active and session.get("status") == "running":
                    session["status"] = "idle"
                    if session.get("phase") in ("", "thinking", "responding", "executing", "tool"):
                        session["phase"] = "done" if session.get("outcome") in ("succeeded", "failed") else "waiting"
            for sid, session in self.sessions.items():
                item = self.meta_items.get(sid)
                if item:
                    self.apply_session_meta(session, item, current)

        data, err = self.run_cli(["api", "get", "/api/permission/request"])
        if err:
            self.last_cli_error = err
        elif data:
            items = data.get("data") if isinstance(data, dict) else data
            seen: set[str] = set()
            if isinstance(items, list):
                for item in items:
                    if not isinstance(item, dict):
                        continue
                    rid = first(item, "id", "requestID", "requestId")
                    if rid:
                        seen.add(rid)
                        with self.lock:
                            self.add_permission(item)
            with self.lock:
                self.prune_permissions(seen, current)
                self.opencode_online = True

        if current - self._forms_at >= self.cfg["forms_refresh_ms"] / 1000.0:
            self._forms_at = current
            with self.lock:
                session_ids = set(self.sessions.keys()) | {p["sessionID"] for p in self.permissions.values() if p.get("sessionID")}
                session_ids |= {f["sessionID"] for f in self.forms.values() if f.get("sessionID")}
            seen_forms: set[str] = set()
            for sid in session_ids:
                if not sid:
                    continue
                data, err = self.run_cli(["api", "get", f"/api/session/{sid}/form"])
                if err or not data:
                    continue
                items = data.get("data") if isinstance(data, dict) else data
                if not isinstance(items, list):
                    continue
                for item in items:
                    if not isinstance(item, dict):
                        continue
                    fid = first(item, "id", "formID", "formId")
                    if fid:
                        seen_forms.add(fid)
                        with self.lock:
                            self.add_form(item)
            with self.lock:
                for fid in list(self.forms.keys()):
                    if fid not in seen_forms and self.forms[fid].get("source") != "claude":
                        del self.forms[fid]

        with self.lock:
            self.prune_sessions(active)
            self.touch()
        self.refresh_messages(current)

    def prune_sessions(self, active: set[str]) -> None:
        keep = set(active)
        for pending in self.permissions.values():
            if pending.get("sessionID"):
                keep.add(pending["sessionID"])
        for pending in self.forms.values():
            if pending.get("sessionID"):
                keep.add(pending["sessionID"])
        cutoff = now() - 600
        for sid, session in list(self.sessions.items()):
            if sid in keep:
                continue
            if session.get("lastEventAt", 0) < cutoff:
                del self.sessions[sid]

    # ------------------------------------------------------------ snapshots

    def pending_entry(self) -> dict | None:
        with self.lock:
            candidates = list(self.permissions.values()) + list(self.forms.values())
            if not candidates:
                return None
            item = min(candidates, key=lambda value: value.get("created") or 0)
            sid = item.get("sessionID") or ""
            session = self.sessions.get(sid)
            title = session.get("title") if session else ""
            if item["kind"] == "permission":
                return {
                    "kind": "permission",
                    "id": item["id"],
                    "sessionID": sid,
                    "sessionTitle": short(title or f"Sesion {sid[-6:]}", 60),
                    "action": item.get("action") or "permiso",
                    "resources": [short(x, 160) for x in (item.get("resources") or [])[:4]],
                    "message": item.get("message") or "",
                    "created": item.get("created") or 0,
                    "risk": {
                        "level": risk_level(
                            item.get("action"),
                            item.get("resources") or [],
                            item.get("message") or "",
                        )
                    },
                    "canAlways": bool(item.get("canAlways", True)),
                }
            fields = []
            for field in (item.get("fields") or [])[:3]:
                fields.append({
                    "key": field.get("key"),
                    "title": field.get("title"),
                    "description": field.get("description"),
                    "type": field.get("type"),
                    "required": field.get("required", False),
                    "placeholder": field.get("placeholder"),
                    "default": field.get("default"),
                    "custom": field.get("custom", False),
                    "options": field.get("options") or [],
                })
            return {
                "kind": "form",
                "id": item["id"],
                "sessionID": sid,
                "sessionTitle": short(title or f"Sesion {sid[-6:]}", 60),
                "title": item.get("title") or "Pregunta",
                "fields": fields,
                "created": item.get("created") or 0,
                "canAlways": False,
            }

    def state_snapshot(self) -> dict:
        pending = self.pending_entry()
        with self.lock:
            sessions = list(self.sessions.values())
            sessions.sort(key=lambda item: (item.get("status") != "running", -(item.get("lastEventAt") or 0)))
            sessions = sessions[: self.cfg["max_sessions"]]
            out_sessions = []
            for session in sessions:
                task_since = session.get("taskSince") or 0
                last_event_at = session.get("lastEventAt") or 0
                out_sessions.append({
                    "id": session.get("id"),
                    "source": session.get("source") or "opencode",
                    "title": short(session.get("title") or session.get("id"), 60),
                    "status": session.get("status") or "idle",
                    "agent": short(session.get("agent") or "", 30),
                    "model": short(session.get("model") or "", 40),
                    "task": short(session.get("task") or "", 120),
                    "taskSince": task_since,
                    "taskAge": int(max(0, now() - task_since)) if task_since else 0,
                    "lastEvent": short(session.get("lastEvent") or "", 120),
                    "lastEventAt": last_event_at,
                    "lastEventAge": int(max(0, now() - last_event_at)) if last_event_at else 0,
                    "project": short(session.get("project") or "", 40),
                    "phase": session.get("phase") or "",
                    "preview": short(session.get("preview") or session.get("lastEvent") or session.get("task") or "", 180),
                    "previewKind": session.get("previewKind") or "tool",
                    "agents": short(session.get("agents") or session.get("agent") or "", 60),
                    "tokens": int(session.get("taskTokens") or 0),
                    "tokPerSec": round(float(session.get("tokensPerSec") or 0.0), 1),
                    "elapsed": int(session.get("taskElapsed") or 0),
                    "outcome": session.get("outcome") or "",
                })
            count = len(self.permissions) + len(self.forms)
            events = []
            for item in self.events[-3:]:
                events.append({
                    "text": short(item.get("text") or "", 120),
                    "age": int(max(0, now() - (item.get("at") or 0))),
                })
            result = {
                "ok": True,
                "bridge": {
                    "version": VERSION,
                    "uptime": int(now() - self.started),
                    "opencode": self.opencode_online,
                    "claude": sum(1 for item in self.sessions.values()
                                  if item.get("source") == "claude"),
                    "updated": self.updated,
                    "error": short(self.last_cli_error, 160),
                },
                "sessions": out_sessions,
                "pending": pending,
                "pendingCount": count,
                "events": events,
                "lastEvent": self.last_event,
                "lastEventAt": self.last_event_at,
                "updated": self.updated,
            }
        return result

    def detail_snapshot(self, sid: str) -> dict:
        # Fuerza un refresco del ultimo mensaje para que el detalle no vaya con
        # el retraso del sondeo de fondo.
        try:
            self.refresh_messages(now(), force=True)
        except Exception:
            pass
        with self.lock:
            session = self.sessions.get(sid)
        if session and session.get("source") == "claude":
            try:
                self.refresh_claude_transcript(session, force=True)
            except Exception:
                pass
        with self.lock:
            session = self.sessions.get(sid)
            if not session:
                return {"ok": False, "error": "sesion no encontrada"}
            detail = str(session.get("detail") or session.get("preview") or
                         session.get("lastEvent") or session.get("task") or "")
            kind = session.get("detailKind") or session.get("previewKind") or "text"
            if kind == "tool":
                text = lvgl_escape_text(detail)[:3600]
            else:
                text = markdown_to_lvgl(detail, 3600)
            return {
                "ok": True,
                "id": sid,
                "title": short(session.get("title") or "", 60),
                "kind": kind,
                "text": text,
                "phase": session.get("phase") or "",
                "project": short(session.get("project") or "", 40),
                "agents": short(session.get("agents") or session.get("agent") or "", 60),
                "tokens": int(session.get("taskTokens") or 0),
                "tokPerSec": round(float(session.get("tokensPerSec") or 0.0), 1),
                "elapsed": int(session.get("taskElapsed") or 0),
                "outcome": session.get("outcome") or "",
            }

    def pending_snapshot(self) -> dict:
        pending = self.pending_entry()
        with self.lock:
            count = len(self.permissions) + len(self.forms)
            return {
                "ok": True,
                "count": count,
                "kind": pending["kind"] if pending else "",
                "id": pending["id"] if pending else "",
                "sessionTitle": pending["sessionTitle"] if pending else "",
                "title": pending.get("action") or pending.get("title") if pending else "",
                "updated": self.updated,
            }

    def health(self) -> dict:
        with self.lock:
            return {
                "ok": True,
                "version": VERSION,
                "uptime": int(now() - self.started),
                "opencode": self.opencode_online,
                "claude": sum(1 for item in self.sessions.values()
                              if item.get("source") == "claude"),
                "cli": self.cli or "",
                "sessions": len(self.sessions),
                "pending": len(self.permissions) + len(self.forms),
                "sse_clients": self.sse_clients,
                "updated": self.updated,
                "error": short(self.last_cli_error, 160),
            }

    # ------------------------------------------------------------- replies

    def reply_permission(self, rid: str, decision: str):
        if decision not in ("once", "always", "reject"):
            return 400, {"ok": False, "error": "decision invalida"}
        with self.lock:
            pending = self.permissions.get(rid)
        if not pending:
            return 404, {"ok": False, "error": "permiso pendiente no encontrado"}
        if pending.get("source") == "claude":
            allow = decision in ("once", "always")
            with self.lock:
                self.permissions.pop(rid, None)
                pending["decision"] = "allow" if allow else "deny"
                waiter = pending.get("waiter")
                if isinstance(waiter, threading.Event):
                    waiter.set()
                self.touch()
            log(f"Permiso claude {rid} -> {decision}")
            return 200, {"ok": True}
        body = json.dumps({"decision": decision})
        _, err = self.run_cli([
            "api",
            "post",
            f"/api/session/{pending['sessionID']}/permission/{rid}/reply",
            "--data",
            body,
        ])
        # Algunas versiones nuevas de OpenCode cambiaron la clave del cuerpo
        # de "decision" a "reply". Reintenta solo ante ese error de esquema.
        if err and "Missing key" in err and "reply" in err:
            body = json.dumps({"reply": decision})
            _, err = self.run_cli([
                "api",
                "post",
                f"/api/session/{pending['sessionID']}/permission/{rid}/reply",
                "--data",
                body,
            ])
        if err:
            return 502, {"ok": False, "error": short(err, 200)}
        with self.lock:
            self.permissions.pop(rid, None)
            self.last_cli_error = ""
            self.touch()
        log(f"Permiso OpenCode {rid} -> {decision}")
        return 200, {"ok": True}

    def reply_form(self, fid: str, answer):
        if not isinstance(answer, dict):
            return 400, {"ok": False, "error": "answer debe ser un objeto"}
        with self.lock:
            pending = self.forms.get(fid)
        if not pending:
            return 404, {"ok": False, "error": "formulario pendiente no encontrado"}
        answer = dict(answer)
        # OpenCode espera un array para los campos multiselect. Acepta un
        # valor suelto para no romper paneles antiguos.
        for field in pending.get("fields") or []:
            if not isinstance(field, dict) or field.get("type") != "multiselect":
                continue
            key = field.get("key")
            if key in answer and not isinstance(answer[key], list):
                answer[key] = [answer[key]]
        if pending.get("source") == "claude":
            with self.lock:
                self.forms.pop(fid, None)
                pending["answers"] = answer
                waiter = pending.get("waiter")
                if isinstance(waiter, threading.Event):
                    waiter.set()
                self.touch()
            return 200, {"ok": True}
        body = json.dumps({"answer": answer}, ensure_ascii=False)
        _, err = self.run_cli([
            "api",
            "post",
            f"/api/session/{pending['sessionID']}/form/{fid}/reply",
            "--data",
            body,
        ])
        if err:
            return 502, {"ok": False, "error": short(err, 200)}
        with self.lock:
            self.forms.pop(fid, None)
            self.last_cli_error = ""
            self.touch()
        return 200, {"ok": True}

    # ------------------------------------------------------------- threads

    def start(self) -> None:
        self._sse_thread = threading.Thread(target=self._sse_loop, name="opencode-sse", daemon=True)
        self._sse_thread.start()
        self._reconcile_thread = threading.Thread(target=self._reconcile_loop, name="opencode-reconcile", daemon=True)
        self._reconcile_thread.start()

    def stop(self) -> None:
        self._stop.set()
        proc = self._sse_proc
        if proc and proc.poll() is None:
            try:
                proc.terminate()
            except OSError:
                pass

    def _sse_loop(self) -> None:
        while not self._stop.is_set():
            if not self.cli:
                time.sleep(2)
                continue
            cmd = list(self.cli_prefix) + [self.cli, "api", "get", "/api/event"]
            try:
                proc = subprocess.Popen(
                    cmd,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.PIPE,
                    text=True,
                    bufsize=1,
                )
            except OSError as exc:
                self.last_cli_error = f"SSE: {exc}"
                time.sleep(self.cfg["sse_retry_ms"] / 1000.0)
                continue

            self._sse_proc = proc
            log("SSE conectado")
            try:
                assert proc.stdout is not None
                for line in proc.stdout:
                    if self._stop.is_set():
                        break
                    line = line.rstrip("\r\n")
                    if line.startswith("data: "):
                        try:
                            event = json.loads(line[6:])
                        except json.JSONDecodeError:
                            continue
                        self.opencode_online = True
                        try:
                            self.handle_event(event)
                        except Exception as exc:  # keep the stream alive
                            log(f"evento ignorado: {exc}")
                    elif line.startswith(":"):
                        self.opencode_online = True
                stderr = ""
                if proc.stderr is not None:
                    try:
                        stderr = proc.stderr.read()
                    except OSError:
                        stderr = ""
                if stderr.strip():
                    self.last_cli_error = short(stderr.strip(), 200)
            except OSError as exc:
                self.last_cli_error = f"SSE lectura: {exc}"
            finally:
                if proc.poll() is None:
                    try:
                        proc.terminate()
                    except OSError:
                        pass
                self._sse_proc = None
                self.opencode_online = False

            if not self._stop.is_set():
                log("SSE desconectado; reintentando")
                time.sleep(self.cfg["sse_retry_ms"] / 1000.0)

    def _reconcile_loop(self) -> None:
        while not self._stop.is_set():
            try:
                self.reconcile()
            except Exception as exc:
                self.last_cli_error = short(f"reconcile: {exc}", 200)
            wait = self.cfg["reconcile_ms"] / 1000.0
            end = time.time() + wait
            while not self._stop.is_set() and time.time() < end:
                time.sleep(0.2)


class Handler(BaseHTTPRequestHandler):
    server_version = "MiPanelAIBridge/" + VERSION

    def log_message(self, fmt, *args):  # keep the console readable
        return

    def _send(self, status: int, payload: dict) -> None:
        data = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _bridge(self) -> Bridge:
        return self.server.bridge  # type: ignore[attr-defined]

    def _sse_send(self, event: str, event_id: int, payload: dict) -> None:
        data = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        header = f"event: {event}\nid: {event_id}\ndata: ".encode("utf-8")
        self.wfile.write(header + data + b"\n\n")
        self.wfile.flush()

    def _events(self) -> None:
        bridge = self._bridge()
        with bridge.lock:
            if bridge.sse_clients >= 2:
                too_many = True
            else:
                too_many = False
        if too_many:
            self._send(503, {"ok": False, "error": "demasiados clientes SSE"})
            return
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.flush()
        with bridge.lock:
            bridge.sse_clients += 1
        log(f"SSE panel conectado desde {self.client_address[0]}")
        last_version = -1
        last_send = 0.0
        try:
            with bridge.lock:
                version = bridge.state_version
            self.wfile.write(b"retry: 1000\n\n")
            self._sse_send("state", version, bridge.state_snapshot())
            last_version = version
            last_send = now()
            while True:
                with bridge.state_cond:
                    bridge.state_cond.wait(timeout=2.0)
                    version = bridge.state_version
                current = now()
                if version != last_version:
                    if current - last_send < 0.12:
                        time.sleep(0.12)
                    with bridge.lock:
                        version = bridge.state_version
                    self._sse_send("state", version, bridge.state_snapshot())
                    last_version = version
                    last_send = now()
                elif current - last_send >= 4.0:
                    # Refresco periodico: mantiene edades y contadores al dia y
                    # detecta conexiones muertas aunque no haya cambios.
                    self._sse_send("state", version, bridge.state_snapshot())
                    last_version = version
                    last_send = now()
        except (BrokenPipeError, ConnectionResetError, OSError) as exc:
            log(f"SSE panel cortado: {short(str(exc), 80)}")
        except Exception as exc:  # noqa: BLE001
            log(f"SSE error: {short(str(exc), 120)}")
        finally:
            with bridge.lock:
                bridge.sse_clients = max(0, bridge.sse_clients - 1)
            log(f"SSE panel desconectado ({self.client_address[0]})")
            self.close_connection = True

    def _authorized(self) -> bool:
        bridge = self._bridge()
        expected = str(bridge.cfg.get("token") or "")
        provided = self.headers.get("X-MiPanel-Token") or ""
        if not provided:
            query = parse_qs(urlparse(self.path).query)
            provided = (query.get("token") or [""])[0]
        if expected and hmac.compare_digest(provided.encode("utf-8"), expected.encode("utf-8")):
            return True
        self._send(401, {"ok": False, "error": "unauthorized"})
        return False

    def do_GET(self) -> None:  # noqa: N802
        if not self._authorized():
            return
        path = urlparse(self.path).path
        bridge = self._bridge()
        if path == "/health":
            self._send(200, bridge.health())
        elif path == "/events":
            self._events()
        elif path == "/state":
            self._send(200, bridge.state_snapshot())
        elif path == "/pending":
            self._send(200, bridge.pending_snapshot())
        elif path == "/detail":
            query = parse_qs(urlparse(self.path).query)
            sid = (query.get("session") or [""])[0]
            payload = bridge.detail_snapshot(sid)
            self._send(200 if payload.get("ok") else 404, payload)
        else:
            self._send(404, {"ok": False, "error": "not found"})

    def do_POST(self) -> None:  # noqa: N802
        if not self._authorized():
            return
        path = urlparse(self.path).path
        length = int(self.headers.get("Content-Length") or 0)
        raw = self.rfile.read(length) if length > 0 else b"{}"
        try:
            body = json.loads(raw.decode("utf-8") or "{}")
        except (UnicodeDecodeError, json.JSONDecodeError):
            self._send(400, {"ok": False, "error": "JSON invalido"})
            return
        if not isinstance(body, dict):
            self._send(400, {"ok": False, "error": "cuerpo invalido"})
            return

        bridge = self._bridge()
        if path == "/claude/hook":
            event = body.get("event") if isinstance(body.get("event"), dict) else body
            wait = bool(body.get("wait", True))
            status, payload = bridge.handle_claude_hook(event, wait)
            self._send(status, payload)
        elif path == "/permission":
            rid = str(body.get("id") or "")
            decision = str(body.get("decision") or "")
            if not rid:
                self._send(400, {"ok": False, "error": "falta id"})
                return
            status, payload = bridge.reply_permission(rid, decision)
            self._send(status, payload)
        elif path == "/form":
            fid = str(body.get("id") or "")
            answer = body.get("answer")
            if not fid:
                self._send(400, {"ok": False, "error": "falta id"})
                return
            status, payload = bridge.reply_form(fid, answer)
            self._send(status, payload)
        else:
            self._send(404, {"ok": False, "error": "not found"})


def load_config(path: Path, args: argparse.Namespace) -> dict:
    cfg = dict(DEFAULTS)
    if path.exists():
        with path.open("r", encoding="utf-8-sig") as handle:
            loaded = json.load(handle)
        if not isinstance(loaded, dict):
            raise ValueError("bridge.json debe contener un objeto JSON")
        cfg.update(loaded)
    for key, attr in (("bind", "bind"), ("port", "port"), ("token", "token"), ("opencode_cli", "opencode_cli")):
        value = getattr(args, attr, None)
        if value not in (None, ""):
            cfg[key] = value
    if "port" in cfg:
        cfg["port"] = int(cfg["port"])
    return cfg


def main() -> int:
    parser = argparse.ArgumentParser(description="MiPanel AI bridge")
    parser.add_argument("--config", default=str(Path(__file__).with_name("bridge.json")))
    parser.add_argument("--bind")
    parser.add_argument("--port", type=int)
    parser.add_argument("--token")
    parser.add_argument("--opencode-cli")
    args = parser.parse_args()

    config_path = Path(args.config).expanduser().resolve()
    try:
        cfg = load_config(config_path, args)
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        log(f"config invalida: {exc}")
        return 2

    token = str(cfg.get("token") or "").strip()
    if not token or token in ("change-me", "cambia-esto-por-un-token-largo"):
        log("Configura un token largo en bridge.json antes de arrancar.")
        log("Puedes generarlo con: python -c \"import secrets; print(secrets.token_urlsafe(24))\"")
        return 2

    bridge = Bridge(cfg, config_path.parent)
    if not bridge.cli:
        log("AVISO: no encontre opencode-cli. El puente arrancara sin OpenCode hasta que lo configures.")

    bridge.start()
    try:
        server = ThreadingHTTPServer((cfg["bind"], cfg["port"]), Handler)
    except OSError as exc:
        log(f"no se pudo escuchar en {cfg['bind']}:{cfg['port']}: {exc}")
        bridge.stop()
        return 3
    server.bridge = bridge  # type: ignore[attr-defined]

    log(f"MiPanel AI bridge {VERSION}")
    log(f"Escuchando en http://{cfg['bind']}:{cfg['port']}")
    log(f"URL para el panel: http://{lan_ip()}:{cfg['port']}")
    log("Token: **** (esta en bridge.json)")
    if bridge.cli:
        log(f"opencode-cli: {bridge.cli}")

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        log("Parando...")
    finally:
        bridge.stop()
        server.shutdown()
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
