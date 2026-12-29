@echo off
setlocal
cd /d "%~dp0"
if not exist "Content\Visor" (
  call Preparar.cmd
  if errorlevel 1 exit /b 1
)
start "" "%~dp0AnatomyAstra.uproject"
