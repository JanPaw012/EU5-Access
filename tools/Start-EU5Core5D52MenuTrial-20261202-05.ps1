# One Steam request only. Requires a separate terminal approval for this start.
[CmdletBinding()]param()
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$marker=Join-Path $root 'build/core-5d52-menu-values-trial-20261202-05.used'
$report=Join-Path $root 'build/reports/core-5d52-menu-values-start-20261202-05.json'
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$files=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
$receipt=Get-Content -LiteralPath (Join-Path $root 'build/reports/core-5d52-menu-values-install-20261202.json') -Raw|ConvertFrom-Json
$manifestPath=Join-Path $root 'build/inprocess-install.json'
if($receipt.Kind -cne 'EU55D52MenuValuesCoreInstall' -or $receipt.CoreTag -cne '5D52-menu-values-20261202' -or
   $receipt.ActionsEnabled -ne $true -or (Get-FileHash -LiteralPath $manifestPath).Hash -cne $receipt.ManifestAfter){throw 'INSTALL_PROVENANCE'}
function ConfirmInstallation {
 $manifest=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
 if($manifest.CoreBuild -cne $receipt.CoreTag -or $manifest.ExeHash -cne $receipt.ExpectedExeHash -or
    $manifest.Files.Core -cne $receipt.CoreHash -or (Get-FileHash -LiteralPath $exe).Hash -cne $receipt.ExpectedExeHash){
  throw 'TRIAL_INSTALLATION_MISMATCH'
 }
 foreach($key in $files.Keys){
  if((Get-FileHash -LiteralPath (Join-Path $bin $files[$key])).Hash -cne $manifest.Files.$key){throw 'TRIAL_OWN_FILE_MISMATCH'}
 }
}
if((Test-Path -LiteralPath $marker) -or (Test-Path -LiteralPath $report)){throw 'ONE_USE_TRIAL_ALREADY_USED'}
if(@(Get-CimInstance Win32_Process -Filter "Name='eu5.exe'").Count -or (Get-Process eu5 -ErrorAction SilentlyContinue)){throw 'EU5_ALREADY_RUNNING'}
ConfirmInstallation
$steam=@(Get-Process steam -ErrorAction Stop)
if($steam.Count -ne 1 -or -not $steam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
$stream=[IO.File]::Open($marker,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$stream.Dispose()
$requested=[DateTime]::UtcNow
Start-Process -FilePath $steam[0].Path -ArgumentList @('-applaunch','3450310') -WindowStyle Hidden
$timer=[Diagnostics.Stopwatch]::StartNew()
$session=$null
while($timer.ElapsedMilliseconds -lt 30000){
 $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($games.Count -gt 1){throw 'MULTIPLE_EU5_PROCESSES'}
 if($games.Count -eq 1){
  $game=$games[0]
  if($game.MainModule.FileName -cne $exe -or $game.StartTime.ToUniversalTime() -lt $requested){throw 'PROCESS_IDENTITY'}
  if($session -and ($session.ProcessId -ne $game.Id -or $session.Creation -ne $game.StartTime.ToFileTimeUtc())){
   throw 'PROCESS_CHANGED_DURING_START'
  }
  $modules=@($game.Modules|Where-Object {$_.FileName -iin @((Join-Path $bin $files.Core),(Join-Path $bin $files.Controller))})
  $coreMapped=@($modules|Where-Object FileName -IEQ (Join-Path $bin $files.Core)).Count -eq 1
  $controllerMapped=@($modules|Where-Object FileName -IEQ (Join-Path $bin $files.Controller)).Count -eq 1
  $session=[ordered]@{Kind='EU55D52MenuValuesTrial';RequestedUtc=$requested.ToString('o');ProcessId=$game.Id
   Creation=$game.StartTime.ToFileTimeUtc();ExeHash=$receipt.ExpectedExeHash;CoreHash=$receipt.CoreHash
   GameStartRequests=1;CoreMapped=$coreMapped;ControllerMapped=$controllerMapped
   InputSent=$false;CampaignStarted=$false;AccountAction=$false;SpeechConfirmed=$false}
  if($coreMapped -and $controllerMapped){break}
 }
 Start-Sleep -Milliseconds 250
}
if(-not $session){throw 'START_NOT_CONFIRMED_NO_AUTOMATIC_RETRY'}
ConfirmInstallation
$result=$session|ConvertTo-Json
$result|Set-Content -LiteralPath $report -Encoding utf8
$result
