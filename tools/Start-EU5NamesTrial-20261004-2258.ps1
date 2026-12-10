# This specific attempt requires fresh terminal approval; never request a prefix.
# The used marker also prevents a saved command rule from starting a second EU5.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$namesProject=Split-Path -Parent $PSScriptRoot
$namesManifest=Get-Content -LiteralPath (Join-Path $namesProject 'build\inprocess-install.json') -Raw | ConvertFrom-Json
if($namesManifest.Files.Core -ne '164F1841C5C7D17F95A22BCD6F3C31B724C1D941AE0E99009B9C8F3C664C1F49') { throw 'NAMES_TRIAL_CORE_MISMATCH' }
$namesUsed=Join-Path $namesProject 'build\names-trial-20261004-2258.used'
if(Test-Path -LiteralPath $namesUsed) { throw 'ONE_USE_NAMES_TRIAL_ALREADY_USED' }
& (Join-Path $PSScriptRoot 'Start-EU5MapTrial.ps1') -CheckOnly
if($CheckOnly) { return }
$namesUsedStream=[IO.File]::Open($namesUsed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$namesUsedStream.Dispose()
& (Join-Path $PSScriptRoot 'Start-EU5MapTrial.ps1')
