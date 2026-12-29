@echo off
setlocal
cd /d "%~dp0"
set "PYTHONUTF8=1"
python -X utf8 "herramientas\preparar_body_design_astra.py" --instalar-dependencias %*
if errorlevel 1 (
  pause
  exit /b 1
)
