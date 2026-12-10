@echo off
setlocal
set "result=%~dp0build\reports\dll-odczytaj-ostatni.txt"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%~dp0native\ShowResult.ps1" "%result%"
