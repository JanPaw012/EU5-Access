@echo off
setlocal
chcp 65001 >nul
if not exist "%~dp0build\reports" mkdir "%~dp0build\reports"
set "result=%~dp0build\reports\dll-v04-naprawa-ostatni.txt"
"%~dp0build\EU5AccessLoader-v04.exe" --upgrade-v02 > "%result%" 2>&1
if errorlevel 1 "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%~dp0native\ShowResult.ps1" "%result%"
