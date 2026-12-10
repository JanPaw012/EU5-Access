# Bounded own activation metadata only; no game memory/input/call/start/install.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'PRESET_RETURN_LOG_REQUIRES_ONE_PROCESS'}
$targetPid=$games[0].Id
$creation=$games[0].StartTime.ToFileTimeUtc()
$source=Join-Path $env:LOCALAPPDATA ('EU5Access\activation-'+$targetPid+'.txt')
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$destination=Join-Path $projectDirectory ('build\reports\preset-return-activation-'+$targetPid+'-'+$stamp+'.txt')
Write-Output "PRESET_RETURN_OWN_LOG pid=$targetPid creation=$creation game_memory=0 input=0 native_calls=0"
if(-not(Test-Path -LiteralPath $source -PathType Leaf)){'PRESET_RETURN_ACTIVATION_NOT_PRESENT';return}
if((Get-Item -LiteralPath $source).Length -gt 16777216){throw 'PRESET_RETURN_ACTIVATION_TOO_LARGE'}
[IO.File]::Copy($source,$destination,$false)
'PRESET_RETURN_ACTIVATION_REPORT '+$destination
Get-Content -LiteralPath $destination -Tail 192
