@echo off
setlocal
cd /d "%~dp0"

if not exist bridge.json (
  copy /Y bridge.json.example bridge.json >nul
  echo Se creo bridge.json.
  echo Edita el token antes de arrancar.
  notepad bridge.json
  pause
  exit /b 1
)

python bridge.py --config bridge.json
if errorlevel 1 pause
