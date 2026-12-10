# Each actual start requires fresh one-use terminal approval, no prefix rule.
# Checks only the reviewed installation, then starts EU5 without a campaign.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$launcher=Join-Path $PSScriptRoot 'Start-EU5SettingsTrial.ps1'
if($CheckOnly) { & $launcher -CheckOnly; return }
& $launcher
