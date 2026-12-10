@echo off
setlocal
cd /d "%~dp0"
if not exist "build\EU5AccessProbe-v063.exe" (
  powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1"
  if errorlevel 1 (
    echo Nie udalo sie zbudowac prototypu. Przekaz blad do diagnozy.
    pause
    exit /b 1
  )
)
start "" "%~dp0build\EU5AccessProbe-v063.exe"



