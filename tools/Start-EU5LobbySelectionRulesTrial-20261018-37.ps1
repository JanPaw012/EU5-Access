# Requires a NEW one-use terminal approval, without prefix_rule/permanent allow.
# One game start only; no input sequence, campaign, helper or configuration writes.
[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$taskUsed=Join-Path $projectDirectory 'build\lobby-selection-rules-trial-20261018-37.used'
$taskReport=Join-Path $projectDirectory 'build\reports\lobby-selection-rules-start-20261018-37.json'
if((Test-Path -LiteralPath $taskUsed) -or (Test-Path -LiteralPath $taskReport)){throw 'ONE_USE_TRIAL_37_ALREADY_USED'}
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$pinned=@{
 Core='AEFF853F24E0225D15AABA4E89C20D7D063520C5B7FA94A73961CC9FBDC8DC5B'
 Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
 Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
 License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$filenames=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
function ConfirmFiles {
 $manifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
 if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or
    @($manifest.Files.PSObject.Properties).Count -ne 4 -or
    (Get-FileHash -LiteralPath (Join-Path $bin 'eu5.exe') -Algorithm SHA256).Hash -ne $expectedExe){throw 'TRIAL_37_EXE_MANIFEST_MISMATCH'}
 foreach($name in $pinned.Keys) {
  if($manifest.Files.$name -ne $pinned[$name] -or
     (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]){throw ('TRIAL_37_FILE_MISMATCH_'+$name)}
 }
}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'EU5_ALREADY_RUNNING'}
if(Get-Process SteelSeriesCaptureSvc -ErrorAction SilentlyContinue){throw 'CAPTURE_SERVICE_ACTIVE_BEFORE_TRIAL'}
ConfirmFiles
if($CheckOnly){'TRIAL_37_GUARDS_OK; no start, marker, report or helper';return}
$taskSteam=@(Get-Process steam -ErrorAction Stop)
if($taskSteam.Count -ne 1 -or -not $taskSteam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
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
  if($taskGame.MainModule.FileName -ne (Join-Path $bin 'eu5.exe')){throw 'TRIAL_37_PROCESS_PATH_MISMATCH'}
  $taskCore=@($taskGame.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
  if($taskCore.Count -gt 1){throw 'TRIAL_37_MULTIPLE_CORES'}
  if($taskCore.Count -eq 1) {
   if($taskCore[0].FileName -ne (Join-Path $bin 'EU5AccessCore.dll')){throw 'TRIAL_37_LOADED_CORE_PATH_MISMATCH'}
   ConfirmFiles
   if($taskGame.HasExited){throw 'TRIAL_37_PROCESS_EXITED_DURING_CONFIRMATION'}
   $taskSession=[pscustomobject]@{
    RequestedUtc=$taskRequested.ToString('o');ProcessId=$taskGame.Id
    StartUtc=$taskGame.StartTime.ToUniversalTime().ToString('o');Creation=$taskGame.StartTime.ToFileTimeUtc()
    ExeHash=$expectedExe;CoreHash=$pinned.Core;LoadedCorePath=$taskCore[0].FileName
    LoadedCoreBase=$taskCore[0].BaseAddress.ToInt64();LoadedCoreSize=$taskCore[0].ModuleMemorySize
    ManifestFiles=4;GameStartRequests=1;CampaignStarted=$false;InputSent=$false
   }
   break
  }
 }
 Start-Sleep -Milliseconds 250
}
if(-not $taskSession){throw 'TRIAL_37_CORE_NOT_CONFIRMED_WITHIN_30_SECONDS; no automatic retry'}
$taskSession | ConvertTo-Json | Set-Content -LiteralPath $taskReport -Encoding utf8
$taskSession | ConvertTo-Json
'TRIAL_37_LOADED_CORE_CONFIRMED; no campaign or input sequence'



