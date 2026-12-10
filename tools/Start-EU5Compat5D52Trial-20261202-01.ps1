# One Steam launch, dedicated terminal approval with no reusable prefix.
[CmdletBinding()]param()
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$marker=Join-Path $root 'build/compat-5d52-trial-20261202-01.used'
$report=Join-Path $root 'build/reports/compat-5d52-start-20261202-01.json'
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$oldExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$oldCore='2307941AC9EDD68DFE9CA16DF6A475BC2DA9FBD7A7AFF03B1CABDAE4BD303790'
$files=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
function ConfirmInstallation {
 $manifest=Get-Content -LiteralPath (Join-Path $root 'build/inprocess-install.json') -Raw|ConvertFrom-Json
 if($manifest.Mode -cne 'Active' -or $manifest.ExeHash -cne $oldExe -or $manifest.Files.Core -cne $oldCore -or
    @($manifest.Files.PSObject.Properties.Name).Count -ne 4 -or (Get-FileHash -LiteralPath $exe).Hash -cne $expected){throw 'INSTALLATION_IDENTITY'}
 foreach($key in $files.Keys){
  if((Get-FileHash -LiteralPath (Join-Path $bin $files[$key])).Hash -cne $manifest.Files.$key){throw 'OWN_FILE_MISMATCH'}
 }
}
if((Test-Path -LiteralPath $marker) -or (Test-Path -LiteralPath $report)){throw 'ONE_USE_TRIAL_ALREADY_USED'}
if(@(Get-CimInstance Win32_Process -Filter "Name='eu5.exe'").Count -or (Get-Process eu5 -ErrorAction SilentlyContinue)){throw 'EU5_ALREADY_RUNNING'}
ConfirmInstallation
$probe=Get-Content -LiteralPath (Join-Path $root 'build/reports/compat-5d52-probe-build-20261202.json') -Raw|ConvertFrom-Json
if($probe.Kind -cne 'EU55D52MetadataProbeBuild' -or $probe.ExpectedExeHash -cne $expected -or $probe.Werror -ne $true -or
   (Get-FileHash -LiteralPath $probe.Probe).Hash -cne $probe.ProbeHash){throw 'PROBE_IDENTITY'}
foreach($entry in $probe.Sources){if((Get-FileHash -LiteralPath $entry.Path).Hash -cne $entry.Hash){throw 'PROBE_SOURCE_CHANGED'}}
$steam=@(Get-Process steam -ErrorAction Stop)
if($steam.Count -ne 1 -or -not $steam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
$stream=[IO.File]::Open($marker,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$stream.Dispose()
$requested=[DateTime]::UtcNow
Start-Process -FilePath $steam[0].Path -ArgumentList @('-applaunch','3450310') -WindowStyle Hidden
$timer=[Diagnostics.Stopwatch]::StartNew()
while($timer.ElapsedMilliseconds -lt 30000){
 $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($games.Count -gt 1){throw 'MULTIPLE_EU5_PROCESSES'}
 if($games.Count -eq 1){
  $game=$games[0]
  if($game.MainModule.FileName -cne $exe -or $game.StartTime.ToUniversalTime() -lt $requested){throw 'PROCESS_IDENTITY'}
  ConfirmInstallation
  $session=[ordered]@{Kind='EU55D52ReadOnlyTrialStart';RequestedUtc=$requested.ToString('o');ProcessId=$game.Id
   Creation=$game.StartTime.ToFileTimeUtc();ExeHash=$expected;InstalledCoreHash=$oldCore
   GameStartRequests=1;InputSent=$false;CampaignStarted=$false;AccountAction=$false}
  $json=$session|ConvertTo-Json
  $json|Set-Content -LiteralPath $report -Encoding utf8
  $json
  return
 }
 Start-Sleep -Milliseconds 250
}
throw 'START_NOT_CONFIRMED_NO_AUTOMATIC_RETRY'
