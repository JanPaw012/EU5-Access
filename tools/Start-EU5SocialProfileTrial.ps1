# One EU5 start only after a fresh terminal approval, without a prefix rule.
# No capture/background helper; the form may contain a private profile name.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Start-EU5LoginTrial.ps1') -CheckOnly:$CheckOnly
