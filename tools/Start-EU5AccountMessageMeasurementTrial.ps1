# This exact diagnostic start requires a fresh one-use terminal approval.
# No permanent allow/prefix rule. The existing launcher validates its pinned DLL and
# the EXE/manifest, checks that EU5 is stopped and launches one game only.
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Start-EU5LoginTrial.ps1')
