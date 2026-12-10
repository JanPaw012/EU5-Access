param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$trialProject=Split-Path -Parent $PSScriptRoot
$trialMarker=Join-Path $trialProject 'build\dlc-mods-read-trial-20261006-01.used'
if(Test-Path -LiteralPath $trialMarker) { throw 'ONE_USE_DLC_TRIAL_ALREADY_USED' }
& (Join-Path $PSScriptRoot 'Start-EU5SettingsTrial.ps1') -CheckOnly
if($CheckOnly) { return }
$trialStream=[IO.File]::Open($trialMarker,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$trialStream.Dispose()
& (Join-Path $PSScriptRoot 'Start-EU5SettingsTrial.ps1')
