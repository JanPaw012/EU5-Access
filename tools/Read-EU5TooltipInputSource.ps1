# One bounded read of two input slots. No GUI input, game calls or text output.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'INPUT_TOOLTIP_REQUIRES_ONE_EU5'}
$targetPid=$games[0].Id
$creation=$games[0].StartTime.ToFileTimeUtc()
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
if($games[0].MainModule.FileName -ne $expectedExe){throw 'INPUT_TOOLTIP_EXE_PATH_MISMATCH'}
$expectedHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
if((Get-FileHash -LiteralPath $expectedExe -Algorithm SHA256).Hash -ne $expectedHash){throw 'INPUT_TOOLTIP_EXE_HASH_MISMATCH'}
Write-Output ('INPUT_TOOLTIP_EXE_VERIFIED file_version={0}' -f (Get-Item -LiteralPath $expectedExe).VersionInfo.FileVersion)
$destination=Join-Path $projectDirectory "build\reports\tooltip-input-source-$targetPid-$creation.txt"
& (Join-Path $projectDirectory 'build\EU5AccessTooltipInputSourceProbe.exe') $targetPid $creation | Tee-Object -FilePath $destination
if($LASTEXITCODE -ne 0){throw 'INPUT_TOOLTIP_PROBE_REFUSED; inspect bounded metadata'}
if((Get-Process -Id $targetPid -ErrorAction Stop).StartTime.ToFileTimeUtc() -ne $creation){throw 'INPUT_TOOLTIP_SESSION_CHANGED'}
