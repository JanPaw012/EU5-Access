# New one-use terminal approval required; never approve this launcher permanently.
# Tooltip trial followed by the separate Game Rules entrance trial. No campaign, automatic input sequence or helper.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$tooltipUsed=Join-Path $projectDirectory 'build\tooltips-rules-trial-20261018-32.used'
if(Test-Path -LiteralPath $tooltipUsed) { throw 'ONE_USE_TOOLTIP_LOBBY_TRIAL_ALREADY_USED' }
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
if(Get-Process eu5 -ErrorAction SilentlyContinue) { throw 'EU5_ALREADY_RUNNING' }
if(Get-Process SteelSeriesCaptureSvc -ErrorAction SilentlyContinue) { throw 'CAPTURE_SERVICE_ACTIVE_BEFORE_TRIAL' }
$manifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$pinned=@{
 Core='D0C4599087F3CD7708C314A04BE1F89A931DA81BD74CAD74ADFCE848E3682C7B'
 Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
 Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
 License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$filenames=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or
 @($manifest.Files.PSObject.Properties).Count -ne 4 -or
 (Get-FileHash -LiteralPath (Join-Path $bin 'eu5.exe') -Algorithm SHA256).Hash -ne $expectedExe) { throw 'TRIAL_EXE_OR_MANIFEST_MISMATCH' }
foreach($name in $pinned.Keys) {
 if($manifest.Files.$name -ne $pinned[$name] -or
 (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]) { throw "TRIAL_BUILD_MISMATCH_$name" }
}
if($CheckOnly) { 'TOOLTIP_LOBBY_TRIAL_GUARDS_OK; no start, no helper'; return }
$steam=@(Get-Process steam -ErrorAction Stop)
if($steam.Count -ne 1 -or -not $steam[0].Path) { throw 'STEAM_PROCESS_AMBIGUOUS' }
$tooltipStream=[IO.File]::Open($tooltipUsed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$tooltipStream.Dispose()
Start-Process -FilePath $steam[0].Path -ArgumentList @('-applaunch','3450310') -WindowStyle Hidden
Write-Output ('ONE_EU5_START_REQUESTED utc={0:o}' -f [DateTime]::UtcNow)
$timer=[Diagnostics.Stopwatch]::StartNew()
while($timer.ElapsedMilliseconds -lt 60000) {
 $game=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($game.Count -gt 1) { throw 'MORE_THAN_ONE_EU5_PROCESS' }
 if($game.Count -eq 1) {
  Write-Output ('EU5_TRIAL pid={0} start_utc={1:o} creation={2}' -f $game[0].Id,$game[0].StartTime.ToUniversalTime(),$game[0].StartTime.ToFileTimeUtc())
  return
 }
 Start-Sleep -Milliseconds 250
}
throw 'EU5_DID_NOT_APPEAR_WITHIN_ONE_MINUTE'







