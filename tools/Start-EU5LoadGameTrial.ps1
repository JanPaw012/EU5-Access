# Invoke only with a fresh one-use terminal approval, never a prefix rule.
# The reviewed launcher verifies the exact EXE, manifest and installed Core.
# No observer, screenshot helper or load/save action is started.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$launcher=Join-Path $PSScriptRoot 'Start-EU5SettingsTrial.ps1'
if($CheckOnly) { & $launcher -CheckOnly; return }
& $launcher
