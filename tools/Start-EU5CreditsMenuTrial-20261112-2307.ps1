# NEW one-use terminal approval is mandatory; never use prefix_rule here.
# One Steam launch only, no focus/input, campaign, account or helper action.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$project=Split-Path -Parent $PSScriptRoot
$marker=Join-Path $project 'build/credits-menu-trial-20261112-2307.used'
$report=Join-Path $project 'build/reports/credits-menu-start-20261112-2307.json'
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$expectedCore='2307941AC9EDD68DFE9CA16DF6A475BC2DA9FBD7A7AFF03B1CABDAE4BD303790'
$names=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
$hashes=@{Core=$expectedCore;Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554';Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866';License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'}
function ConfirmFiles {
 $manifest=Get-Content -LiteralPath (Join-Path $project 'build/inprocess-install.json') -Raw | ConvertFrom-Json
 $keys=@($manifest.Files.PSObject.Properties.Name)
 if($manifest.Mode -cne 'Active' -or $manifest.ExeHash -cne $expectedExe -or $keys.Count -ne 4 -or
    @($keys|Where-Object{-not $names.ContainsKey($_)}).Count -or
    (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'TRIAL_EXE_MANIFEST_MISMATCH'}
 foreach($key in $names.Keys){
  if($manifest.Files.$key -cne $hashes[$key] -or
     (Get-FileHash -LiteralPath (Join-Path $bin $names[$key]) -Algorithm SHA256).Hash -cne $hashes[$key]){throw 'TRIAL_OWN_FILE_MISMATCH'}
 }
}
if((Test-Path -LiteralPath $marker) -or (Test-Path -LiteralPath $report)){throw 'ONE_USE_TRIAL_ALREADY_USED'}
if(@(Get-CimInstance Win32_Process -Filter "Name='eu5.exe'").Count -or (Get-Process eu5 -ErrorAction SilentlyContinue)){throw 'EU5_ALREADY_RUNNING'}
ConfirmFiles
$steam=@(Get-Process steam -ErrorAction Stop)
if($steam.Count -ne 1 -or -not $steam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
$stream=[IO.File]::Open($marker,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None);$stream.Dispose()
$requested=[DateTime]::UtcNow
Start-Process -FilePath $steam[0].Path -ArgumentList @('-applaunch','3450310') -WindowStyle Hidden
$timer=[Diagnostics.Stopwatch]::StartNew();$session=$null
while($timer.ElapsedMilliseconds -lt 30000){
 $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($games.Count -gt 1){throw 'MULTIPLE_EU5_PROCESSES'}
 if($games.Count -eq 1){
  $game=$games[0]
  if($game.MainModule.FileName -cne $exe -or $game.StartTime.ToUniversalTime() -lt $requested){throw 'TRIAL_PROCESS_IDENTITY'}
  ConfirmFiles
  $session=[ordered]@{Kind='EU5CreditsMenuTrialStart';RequestedUtc=$requested.ToString('o');ProcessId=$game.Id
   Creation=$game.StartTime.ToFileTimeUtc();ExeHash=$expectedExe;InstalledCoreHash=$expectedCore
   GameStartRequests=1;InputSent=$false;CampaignStarted=$false;AccountAction=$false}
  break
 }
 Start-Sleep -Milliseconds 250
}
if(-not $session){throw 'START_NOT_CONFIRMED_WITHIN_30_SECONDS_NO_AUTOMATIC_RETRY'}
[IO.File]::WriteAllText($report,($session|ConvertTo-Json)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$session|ConvertTo-Json
