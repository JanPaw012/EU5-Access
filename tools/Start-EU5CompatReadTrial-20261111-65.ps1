# Requires a NEW one-use terminal approval, without prefix_rule/permanent allow.
# Exactly one Steam start request. No game input, campaign or helper process.
[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$Artifact='build\reports\diagnostic-bridge-artifact-0217A895BEA7-20261028.json'
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$taskUsed=Join-Path $projectDirectory 'build\compat-read-trial-20261111-65.used'
$taskReport=Join-Path $projectDirectory 'build\reports\compat-read-start-20261111-65.json'
if((Test-Path -LiteralPath $taskUsed) -or (Test-Path -LiteralPath $taskReport)){throw 'ONE_USE_TRIAL_65_ALREADY_USED'}
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$historicalManifestExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$artifactPath=(Resolve-Path -LiteralPath $Artifact).Path
$artifactRoot=[IO.Path]::GetFullPath((Join-Path $projectDirectory 'build\reports'))+[IO.Path]::DirectorySeparatorChar
if(-not $artifactPath.StartsWith($artifactRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'TRIAL_65_ARTIFACT_OUTSIDE_REPORTS'}
$receipt=Get-Content -LiteralPath $artifactPath -Raw | ConvertFrom-Json
if($receipt.CoreHash -cne '0217A895BEA7BD984649855BAA1688249A059CBA93BEE069FF500E75C2410F02' -or $receipt.CoreBuildTag -cne '542F-diagnostic-v1-20261028' -or -not $receipt.CoreBuildWerror -or
   $receipt.GameStart -ne $false -or $receipt.Installation -ne $false -or
   $receipt.CoreHash -notmatch '^[A-F0-9]{64}$' -or
   (Get-FileHash -LiteralPath $receipt.Archive -Algorithm SHA256).Hash -cne $receipt.CoreHash){throw 'TRIAL_65_ARTIFACT_MISMATCH'}
$requiredChecks=@('bridge','navigation','activation','roots','account','tooltip_settings')
if(@($receipt.Checks).Count -ne 6 -or @($receipt.Reports).Count -ne 6 -or
   @($receipt.Checks | Sort-Object -Unique).Count -ne 6 -or
   @($requiredChecks | Where-Object {$_ -notin $receipt.Checks}).Count){throw 'TRIAL_65_CHECK_SET_MISMATCH'}
foreach($check in $requiredChecks){
 $checkReport=@($receipt.Reports | Where-Object {$_.Check -ceq $check})
 if($checkReport.Count -ne 1 -or $checkReport[0].ExitCode -ne 0 -or
    (Get-FileHash -LiteralPath $checkReport[0].Log -Algorithm SHA256).Hash -cne $checkReport[0].LogHash){throw 'TRIAL_65_CHECK_RECEIPT_MISMATCH'}
}
$requiredProofs=@('inspect_object','read_menu','build_menu_from_found','credits_back.inc','credits_content.inc','menu_activation.inc')
if(@($receipt.Reader542FProof).Count -ne 6){throw 'TRIAL_65_READER_PROOF_COUNT'}
foreach($part in $requiredProofs){
 $proof=@($receipt.Reader542FProof | Where-Object {$_.Part -ceq $part})
 if($proof.Count -ne 1 -or ($part -ceq 'menu_activation.inc' -and $proof[0].EqualAfterOnlyThreePublicScopeRefusals -ne $true) -or
    ($part -cne 'menu_activation.inc' -and $proof[0].Equal -ne $true)){throw 'TRIAL_65_READER_PROOF_MISMATCH'}
}
$coreBytes=[IO.File]::ReadAllBytes($receipt.Archive)
$peOffset=[BitConverter]::ToInt32($coreBytes,0x3c)
if($peOffset -lt 64 -or $peOffset+84 -ge $coreBytes.Length -or
   [BitConverter]::ToUInt32($coreBytes,$peOffset) -ne 0x4550 -or
   [BitConverter]::ToUInt16($coreBytes,$peOffset+24) -ne 0x20b){throw 'TRIAL_65_INVALID_CORE_PE'}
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
    $manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $historicalManifestExe -or $keys.Count -ne 4 -or
    @($keys | Where-Object {-not $filenames.ContainsKey($_)}).Count -or
    (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'TRIAL_65_EXE_MANIFEST_MISMATCH'}
 foreach($name in $pinned.Keys) {
  if($manifest.Files.$name -ne $pinned[$name] -or
     (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]){throw ('TRIAL_65_FILE_MISMATCH_'+$name)}
 }
}
# This starts the updated game only for read-only metadata research. Core0217
# remains hash-gated OFF on DB67; neither its native actions nor MCP are admitted.
$probeReceiptPath=Join-Path $projectDirectory 'build\reports\compat-probe-build-20261111.json'
function ConfirmProbe {
 $probe=Get-Content -LiteralPath $probeReceiptPath -Raw | ConvertFrom-Json
 if($probe.ExpectedExeHash -cne $expectedExe -or $probe.BuildWerror -ne $true -or
    $probe.SelfTestExitCode -ne 0 -or
    (Get-FileHash -LiteralPath $probe.ProbePath -Algorithm SHA256).Hash -cne $probe.ProbeHash -or
    (Get-FileHash -LiteralPath $probe.SelfTestLog -Algorithm SHA256).Hash -cne $probe.SelfTestLogHash) { throw 'TRIAL_65_PROBE_RECEIPT_MISMATCH' }
 $expectedSources=@('native\compat_db67_probe.c','native\compat_db67_profile.h','tools\Build-EU5CompatProbe.ps1') |
     ForEach-Object {[IO.Path]::GetFullPath((Join-Path $projectDirectory $_))}
 $actualSources=@($probe.Sources | ForEach-Object {[IO.Path]::GetFullPath($_.Path)})
 if($actualSources.Count -ne 3 -or @($actualSources | Sort-Object -Unique).Count -ne 3 -or
    @($actualSources | Where-Object {$_ -notin $expectedSources}).Count -or
    [IO.Path]::GetFullPath($probe.ProbePath) -ne (Join-Path $projectDirectory 'build\EU5AccessCompatDB67Probe.exe') -or
    [IO.Path]::GetFullPath($probe.SelfTestLog) -ne (Join-Path $projectDirectory 'build\reports\compat-probe-selftest-20261111.txt')) { throw 'TRIAL_65_PROBE_SOURCE_SET' }
 foreach($source in $probe.Sources) {
  if($source.Hash -cnotmatch '^[A-F0-9]{64}$' -or
     (Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -cne $source.Hash) { throw 'TRIAL_65_PROBE_SOURCE_CHANGED' }
 }
}
ConfirmProbe
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'EU5_ALREADY_RUNNING'}
ConfirmFiles
if($CheckOnly){'TRIAL_65_GUARDS_OK; no start, marker, report or helper';return}
$taskSteam=@(Get-Process steam -ErrorAction Stop)
if($taskSteam.Count -ne 1 -or -not $taskSteam[0].Path){throw 'STEAM_PROCESS_AMBIGUOUS'}
ConfirmProbe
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
  if($taskGame.MainModule.FileName -ne $exe){throw 'TRIAL_65_PROCESS_PATH_MISMATCH'}
  if($taskGame.StartTime.ToUniversalTime() -lt $taskRequested){throw 'TRIAL_65_PROCESS_PREDATES_REQUEST'}
  $taskCreation=$taskGame.StartTime.ToFileTimeUtc()
  if($taskGame.MainModule.ModuleMemorySize -ne 0x10562000) { throw 'TRIAL_65_LOADED_EXE_SIZE_MISMATCH' }
  ConfirmFiles
  ConfirmProbe
  $taskAfter=@(Get-Process eu5 -ErrorAction SilentlyContinue)
  if($taskAfter.Count -ne 1 -or $taskAfter[0].Id -ne $taskGame.Id -or
     $taskAfter[0].StartTime.ToFileTimeUtc() -ne $taskCreation -or
     $taskAfter[0].MainModule.FileName -ne $exe -or $taskAfter[0].HasExited) { throw 'TRIAL_65_SESSION_CHANGED' }
  # Core's exact-C0DB admission gate returns failure on DB67. The proxy then
  # releases Core normally, so residency is NOT a success criterion here.
  $taskCore=@($taskAfter[0].Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
  if($taskCore.Count -gt 1) { throw 'TRIAL_65_MULTIPLE_CORES' }
  if($taskCore.Count -eq 1 -and ($taskCore[0].FileName -ne (Join-Path $bin $filenames.Core) -or
     $taskCore[0].ModuleMemorySize -ne $expectedCoreSize)) { throw 'TRIAL_65_UNEXPECTED_LOADED_CORE' }
  $taskSession=[pscustomobject]@{
   RequestedUtc=$taskRequested.ToString('o');ProcessId=$taskGame.Id
   StartUtc=$taskGame.StartTime.ToUniversalTime().ToString('o');Creation=$taskCreation
   ExePath=$exe;ExeVersion=(Get-Item -LiteralPath $exe).VersionInfo.FileVersion;ExeHash=$expectedExe
   LoadedExeBase=$taskAfter[0].MainModule.BaseAddress.ToInt64();LoadedExeSize=$taskAfter[0].MainModule.ModuleMemorySize
   InstalledCoreHash=$pinned.Core;CoreObservedLoaded=($taskCore.Count -eq 1)
   ProbeReceiptHash=(Get-FileHash -LiteralPath $probeReceiptPath -Algorithm SHA256).Hash
   ProbeHash=(Get-FileHash -LiteralPath (Join-Path $projectDirectory 'build\EU5AccessCompatDB67Probe.exe') -Algorithm SHA256).Hash
   ManifestFiles=4;HistoricalManifestExe=$historicalManifestExe
   InstalledCoreCompatible=$false;Purpose='readonly_DB67_contract_measurement'
   GameStartRequests=1;CampaignStarted=$false;InputSent=$false
  }
  break
 }
 Start-Sleep -Milliseconds 250
}
if(-not $taskSession){throw 'TRIAL_65_SESSION_NOT_CONFIRMED_WITHIN_30_SECONDS; no automatic retry'}
$taskJson=$taskSession | ConvertTo-Json -Depth 4
$taskReportStream=[IO.File]::Open($taskReport,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try {
 $taskReportBytes=[Text.UTF8Encoding]::new($false).GetBytes($taskJson)
 $taskReportStream.Write($taskReportBytes,0,$taskReportBytes.Length)
} finally {$taskReportStream.Dispose()}
$taskJson
'TRIAL_65_EXE_SESSION_CONFIRMED; old Core not admitted; no campaign or input sequence'



