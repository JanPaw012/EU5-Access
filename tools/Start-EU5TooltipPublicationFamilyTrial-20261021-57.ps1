# Requires a NEW one-use terminal approval, without prefix_rule/permanent allow.
# Exactly one Steam start request. No game input, campaign or helper process.
[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$taskUsed=Join-Path $projectDirectory 'build\tooltip-publication-family-trial-20261021-57.used'
$taskReport=Join-Path $projectDirectory 'build\reports\tooltip-publication-family-start-20261021-57.json'
if((Test-Path -LiteralPath $taskUsed) -or (Test-Path -LiteralPath $taskReport)){throw 'ONE_USE_TRIAL_57_ALREADY_USED'}
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedCoreSize=9863168
$pinned=@{
 Core='1E68A466235BC9A3CD8DB6C001E0BE2B953330D9F9E5C45F8FB02CEE40215A8C'
 Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
 Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
 License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$filenames=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
function ConfirmFiles {
 $metadata=Get-Item -LiteralPath $exe
 $manifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
 $keys=@($manifest.Files.PSObject.Properties.Name)
 if($metadata.VersionInfo.FileMajorPart -ne 1 -or $metadata.VersionInfo.FileMinorPart -ne 0 -or
    $manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $keys.Count -ne 4 -or
    @($keys | Where-Object {-not $filenames.ContainsKey($_)}).Count -or
    (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'TRIAL_57_EXE_MANIFEST_MISMATCH'}
 foreach($name in $pinned.Keys) {
  if($manifest.Files.$name -ne $pinned[$name] -or
     (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]){throw ('TRIAL_57_FILE_MISMATCH_'+$name)}
 }
}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'EU5_ALREADY_RUNNING'}
ConfirmFiles
if($CheckOnly){'TRIAL_57_GUARDS_OK; no start, marker, report or helper';return}
$taskSteam=@(Get-Process steam -ErrorAction Stop)
if($taskSteam.Count -ne 1 -or -not $taskSteam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'EU5_ALREADY_RUNNING'}
ConfirmFiles
$taskMarker=[IO.File]::Open($taskUsed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$taskMarker.Dispose()
$taskRequested=[DateTime]::UtcNow
Start-Process -FilePath $taskSteam[0].Path -ArgumentList @('-applaunch','3450310') -WindowStyle Hidden
Write-Output ('ONE_EU5_START_REQUESTED utc={0:o}' -f $taskRequested)
$taskTimer=[Diagnostics.Stopwatch]::StartNew()
$taskSession=$null
while($taskTimer.ElapsedMilliseconds -lt 30000) {
 $taskGames=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($taskGames.Count -gt 1){throw 'MULTIPLE_EU5_PROCESSES'}
 if($taskGames.Count -eq 1) {
  $taskGame=$taskGames[0]
  if($taskGame.MainModule.FileName -ne $exe){throw 'TRIAL_57_PROCESS_PATH_MISMATCH'}
  if($taskGame.StartTime.ToUniversalTime() -lt $taskRequested){throw 'TRIAL_57_PROCESS_PREDATES_REQUEST'}
  $taskCore=@($taskGame.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
  if($taskCore.Count -gt 1){throw 'TRIAL_57_MULTIPLE_CORES'}
  if($taskCore.Count -eq 1) {
   if($taskCore[0].FileName -ne (Join-Path $bin $filenames.Core) -or
      $taskCore[0].BaseAddress.ToInt64() -le 0 -or $taskCore[0].ModuleMemorySize -ne $expectedCoreSize -or
      $taskGame.MainModule.ModuleMemorySize -ne 144310272){throw 'TRIAL_57_LOADED_CORE_MISMATCH'}
   $taskCreation=$taskGame.StartTime.ToFileTimeUtc()
   ConfirmFiles
   $taskAfter=@(Get-Process eu5 -ErrorAction SilentlyContinue)
   if($taskAfter.Count -ne 1 -or $taskAfter[0].Id -ne $taskGame.Id -or
      $taskAfter[0].StartTime.ToFileTimeUtc() -ne $taskCreation -or
      $taskAfter[0].MainModule.FileName -ne $exe){throw 'TRIAL_57_SESSION_CHANGED'}
   $taskCoreAfter=@($taskAfter[0].Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
   if($taskCoreAfter.Count -ne 1 -or $taskCoreAfter[0].FileName -ne $taskCore[0].FileName -or
      $taskCoreAfter[0].BaseAddress -ne $taskCore[0].BaseAddress -or
      $taskCoreAfter[0].ModuleMemorySize -ne $taskCore[0].ModuleMemorySize -or
      $taskAfter[0].HasExited){throw 'TRIAL_57_LOADED_CORE_CHANGED'}
   $taskSession=[pscustomobject]@{
    RequestedUtc=$taskRequested.ToString('o');ProcessId=$taskGame.Id
    StartUtc=$taskGame.StartTime.ToUniversalTime().ToString('o');Creation=$taskCreation
    ExePath=$exe;ExeVersion=(Get-Item -LiteralPath $exe).VersionInfo.FileVersion;ExeHash=$expectedExe
    LoadedExeBase=$taskAfter[0].MainModule.BaseAddress.ToInt64();LoadedExeSize=$taskAfter[0].MainModule.ModuleMemorySize
    CoreHash=$pinned.Core;LoadedCorePath=$taskCoreAfter[0].FileName
    LoadedCoreBase=$taskCoreAfter[0].BaseAddress.ToInt64();LoadedCoreSize=$taskCoreAfter[0].ModuleMemorySize
    ManifestFiles=4;GameStartRequests=1;CampaignStarted=$false;InputSent=$false
   }
   break
  }
 }
 Start-Sleep -Milliseconds 250
}
if(-not $taskSession){throw 'TRIAL_57_CORE_NOT_CONFIRMED_WITHIN_30_SECONDS; no automatic retry'}
$taskJson=$taskSession | ConvertTo-Json -Depth 4
$taskReportStream=[IO.File]::Open($taskReport,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try {
 $taskReportBytes=[Text.UTF8Encoding]::new($false).GetBytes($taskJson)
 $taskReportStream.Write($taskReportBytes,0,$taskReportBytes.Length)
} finally {$taskReportStream.Dispose()}
$taskJson
'TRIAL_57_LOADED_CORE_CONFIRMED; no campaign or input sequence'

