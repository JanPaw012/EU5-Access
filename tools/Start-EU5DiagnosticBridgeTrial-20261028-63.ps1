# Requires a NEW one-use terminal approval, without prefix_rule/permanent allow.
# Exactly one Steam start request. No game input, campaign or helper process.
[CmdletBinding(PositionalBinding=$false)]param([Parameter(Mandatory=$true)][string]$Artifact,[switch]$CheckOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$taskUsed=Join-Path $projectDirectory 'build\diagnostic-bridge-trial-20261028-63.used'
$taskReport=Join-Path $projectDirectory 'build\reports\diagnostic-bridge-start-20261028-63.json'
if((Test-Path -LiteralPath $taskUsed) -or (Test-Path -LiteralPath $taskReport)){throw 'ONE_USE_TRIAL_63_ALREADY_USED'}
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$artifactPath=(Resolve-Path -LiteralPath $Artifact).Path
$artifactRoot=[IO.Path]::GetFullPath((Join-Path $projectDirectory 'build\reports'))+[IO.Path]::DirectorySeparatorChar
if(-not $artifactPath.StartsWith($artifactRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'TRIAL_63_ARTIFACT_OUTSIDE_REPORTS'}
$receipt=Get-Content -LiteralPath $artifactPath -Raw | ConvertFrom-Json
if($receipt.CoreBuildTag -cne '542F-diagnostic-v1-20261028' -or -not $receipt.CoreBuildWerror -or
   $receipt.GameStart -ne $false -or $receipt.Installation -ne $false -or
   $receipt.CoreHash -notmatch '^[A-F0-9]{64}$' -or
   (Get-FileHash -LiteralPath $receipt.Archive -Algorithm SHA256).Hash -cne $receipt.CoreHash){throw 'TRIAL_63_ARTIFACT_MISMATCH'}
$requiredChecks=@('bridge','navigation','activation','roots','account','tooltip_settings')
if(@($receipt.Checks).Count -ne 6 -or @($receipt.Reports).Count -ne 6 -or
   @($receipt.Checks | Sort-Object -Unique).Count -ne 6 -or
   @($requiredChecks | Where-Object {$_ -notin $receipt.Checks}).Count){throw 'TRIAL_63_CHECK_SET_MISMATCH'}
foreach($check in $requiredChecks){
 $checkReport=@($receipt.Reports | Where-Object {$_.Check -ceq $check})
 if($checkReport.Count -ne 1 -or $checkReport[0].ExitCode -ne 0 -or
    (Get-FileHash -LiteralPath $checkReport[0].Log -Algorithm SHA256).Hash -cne $checkReport[0].LogHash){throw 'TRIAL_63_CHECK_RECEIPT_MISMATCH'}
}
$requiredProofs=@('inspect_object','read_menu','build_menu_from_found','credits_back.inc','credits_content.inc','menu_activation.inc')
if(@($receipt.Reader542FProof).Count -ne 6){throw 'TRIAL_63_READER_PROOF_COUNT'}
foreach($part in $requiredProofs){
 $proof=@($receipt.Reader542FProof | Where-Object {$_.Part -ceq $part})
 if($proof.Count -ne 1 -or ($part -ceq 'menu_activation.inc' -and $proof[0].EqualAfterOnlyThreePublicScopeRefusals -ne $true) -or
    ($part -cne 'menu_activation.inc' -and $proof[0].Equal -ne $true)){throw 'TRIAL_63_READER_PROOF_MISMATCH'}
}
$coreBytes=[IO.File]::ReadAllBytes($receipt.Archive)
$peOffset=[BitConverter]::ToInt32($coreBytes,0x3c)
if($peOffset -lt 64 -or $peOffset+84 -ge $coreBytes.Length -or
   [BitConverter]::ToUInt32($coreBytes,$peOffset) -ne 0x4550 -or
   [BitConverter]::ToUInt16($coreBytes,$peOffset+24) -ne 0x20b){throw 'TRIAL_63_INVALID_CORE_PE'}
$expectedCoreSize=[BitConverter]::ToUInt32($coreBytes,$peOffset+24+56)
$pinned=@{
 Core=$receipt.CoreHash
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
    (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'TRIAL_63_EXE_MANIFEST_MISMATCH'}
 foreach($name in $pinned.Keys) {
  if($manifest.Files.$name -ne $pinned[$name] -or
     (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]){throw ('TRIAL_63_FILE_MISMATCH_'+$name)}
 }
}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'EU5_ALREADY_RUNNING'}
ConfirmFiles
if($CheckOnly){'TRIAL_63_GUARDS_OK; no start, marker, report or helper';return}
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
  if($taskGame.MainModule.FileName -ne $exe){throw 'TRIAL_63_PROCESS_PATH_MISMATCH'}
  if($taskGame.StartTime.ToUniversalTime() -lt $taskRequested){throw 'TRIAL_63_PROCESS_PREDATES_REQUEST'}
  $taskCore=@($taskGame.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
  if($taskCore.Count -gt 1){throw 'TRIAL_63_MULTIPLE_CORES'}
  if($taskCore.Count -eq 1) {
   if($taskCore[0].FileName -ne (Join-Path $bin $filenames.Core) -or
      $taskCore[0].BaseAddress.ToInt64() -le 0 -or $taskCore[0].ModuleMemorySize -ne $expectedCoreSize -or
      $taskGame.MainModule.ModuleMemorySize -ne 144310272){throw 'TRIAL_63_LOADED_CORE_MISMATCH'}
   $taskCreation=$taskGame.StartTime.ToFileTimeUtc()
   ConfirmFiles
   $taskAfter=@(Get-Process eu5 -ErrorAction SilentlyContinue)
   if($taskAfter.Count -ne 1 -or $taskAfter[0].Id -ne $taskGame.Id -or
      $taskAfter[0].StartTime.ToFileTimeUtc() -ne $taskCreation -or
      $taskAfter[0].MainModule.FileName -ne $exe){throw 'TRIAL_63_SESSION_CHANGED'}
   $taskCoreAfter=@($taskAfter[0].Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
   if($taskCoreAfter.Count -ne 1 -or $taskCoreAfter[0].FileName -ne $taskCore[0].FileName -or
      $taskCoreAfter[0].BaseAddress -ne $taskCore[0].BaseAddress -or
      $taskCoreAfter[0].ModuleMemorySize -ne $taskCore[0].ModuleMemorySize -or
      $taskAfter[0].HasExited){throw 'TRIAL_63_LOADED_CORE_CHANGED'}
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
if(-not $taskSession){throw 'TRIAL_63_CORE_NOT_CONFIRMED_WITHIN_30_SECONDS; no automatic retry'}
$taskJson=$taskSession | ConvertTo-Json -Depth 4
$taskReportStream=[IO.File]::Open($taskReport,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try {
 $taskReportBytes=[Text.UTF8Encoding]::new($false).GetBytes($taskJson)
 $taskReportStream.Write($taskReportBytes,0,$taskReportBytes.Length)
} finally {$taskReportStream.Dispose()}
$taskJson
'TRIAL_63_LOADED_CORE_CONFIRMED; no campaign or input sequence'



