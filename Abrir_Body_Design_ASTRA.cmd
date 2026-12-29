@echo off
setlocal
cd /d "%~dp0"
if not exist "Salida_Astra3\Windows\AnatomyAstra.exe" (
  call Preparar.cmd
  if errorlevel 1 exit /b 1
)
start "" "%~dp0Salida_Astra3\Windows\AnatomyAstra.exe" %*
