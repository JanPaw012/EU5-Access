# One specific launch after a fresh terminal approval; never use a prefix rule.
# Starts one bounded, hidden read-only collector. No DLL/config changes or campaign.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$resourceTrialRoot=Split-Path -Parent $PSScriptRoot
$resourceTrialUsed=Join-Path $resourceTrialRoot 'build\resource-trial-20261004-02.used'
$resourceTrialStop=Join-Path $resourceTrialRoot 'build\resource-trial-stop.txt'
$resourceTrialOutput=Join-Path $resourceTrialRoot 'build\reports\resource-trial-20261004-02.out.txt'
$resourceTrialErrors=Join-Path $resourceTrialRoot 'build\reports\resource-trial-20261004-02.err.txt'
function Read-ResourceSharedText([string]$Path) {
 $stream=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
 $reader=[IO.StreamReader]::new($stream)
 try {return $reader.ReadToEnd()} finally {$reader.Dispose()}
}
if(Test-Path -LiteralPath $resourceTrialUsed) {throw 'RESOURCE_TRIAL_ONE_USE_ALREADY_USED'}
if(Test-Path -LiteralPath $resourceTrialStop) {throw 'STALE_RESOURCE_STOP_MARKER'}
& (Join-Path $PSScriptRoot 'Start-EU5MapTrial.ps1') -CheckOnly
if($CheckOnly) {'RESOURCE_TRIAL_CHECK_OK; no start, no helper';return}
$resourceTrialMarker=[IO.File]::Open($resourceTrialUsed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$resourceTrialMarker.Dispose()
$resourceTrialHelper=$null
try {
 [IO.File]::WriteAllText((Join-Path $resourceTrialRoot 'build\resource-trial-phase.txt'),'baseline')
 $resourceTrialShell=[Diagnostics.Process]::GetCurrentProcess().MainModule.FileName
 $resourceTrialScript=Join-Path $PSScriptRoot 'Measure-EU5Resources.ps1'
 $resourceTrialHelper=Start-Process -FilePath $resourceTrialShell -ArgumentList @('-NoProfile','-File',('"{0}"' -f $resourceTrialScript),'-DurationSeconds','1200','-IntervalMilliseconds','2000') -WindowStyle Hidden -PassThru -RedirectStandardOutput $resourceTrialOutput -RedirectStandardError $resourceTrialErrors
 [IO.File]::WriteAllText((Join-Path $resourceTrialRoot 'build\resource-trial-helper.json'),([ordered]@{pid=$resourceTrialHelper.Id;creation=$resourceTrialHelper.StartTime.ToFileTimeUtc();max_duration_sec=1200;stdout=$resourceTrialOutput;stderr=$resourceTrialErrors}|ConvertTo-Json -Compress))
 $resourceTrialReady=[Diagnostics.Stopwatch]::StartNew()
 while($resourceTrialReady.Elapsed.TotalSeconds -lt 30) {
  if($resourceTrialHelper.HasExited) {throw 'RESOURCE_COLLECTOR_EXITED_BEFORE_READY'}
  if((Test-Path -LiteralPath $resourceTrialOutput) -and (Read-ResourceSharedText $resourceTrialOutput).Contains('RESOURCE_CAPTURE_READY')) {break}
  Start-Sleep -Milliseconds 250
 }
 if($resourceTrialReady.Elapsed.TotalSeconds -ge 30) {throw 'RESOURCE_COLLECTOR_NOT_READY'}
 'RESOURCE_HELPER pid={0} lifetime_max_sec=1200 output={1}' -f $resourceTrialHelper.Id,$resourceTrialOutput
 Start-Sleep -Seconds 15
 [IO.File]::WriteAllText((Join-Path $resourceTrialRoot 'build\resource-trial-phase.txt'),'startup')
 & (Join-Path $PSScriptRoot 'Start-EU5MapTrial.ps1')
} catch {
 if($resourceTrialHelper -and -not $resourceTrialHelper.HasExited) {[IO.File]::WriteAllText($resourceTrialStop,'stop_after_launch_failure')}
 throw
}
