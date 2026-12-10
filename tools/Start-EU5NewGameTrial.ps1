# Invoke only with a fresh one-use terminal approval, never a prefix rule.
# The reviewed launcher checks the exact EXE, manifest and installed Core.
# This starts EU5 only; it does not begin a campaign or run a helper.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$launcher=Join-Path $PSScriptRoot 'Start-EU5SettingsTrial.ps1'
if($CheckOnly) { & $launcher -CheckOnly; return }
& $launcher
