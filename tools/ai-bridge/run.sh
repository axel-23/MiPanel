#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"

if ! command -v python3 >/dev/null 2>&1; then
  echo "python3 no encontrado. Instala Python 3.10 o superior."
  exit 1
fi

if [ ! -f bridge.json ]; then
  cp bridge.json.example bridge.json
  echo "Se creo bridge.json."
  echo "Edita el token antes de arrancar."
  "${EDITOR:-nano}" bridge.json
  exit 1
fi

exec python3 bridge.py --config bridge.json
