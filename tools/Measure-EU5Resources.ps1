# Bounded read-only resource sample. Does not launch EU5 or alter its settings.
param(
 [ValidateRange(4,1200)][int]$DurationSeconds=1200,
 [ValidateRange(1000,10000)][int]$IntervalMilliseconds=2000,
 [ValidateRange(0,2147483647)][int]$ExistingProcessId=0,
 [ValidateRange(0,9223372036854775807)][long]$ExistingCreation=0,
 [switch]$Preflight
)
$ErrorActionPreference='Stop'
$resourceProject=Split-Path -Parent $PSScriptRoot
$resourceBin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
if(-not ('EU5ResourceCounters' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot 'EU5ResourceCounters.cs') }
$resourceSampler=[EU5ResourceCounters]::new($resourceBin)
$resourceWatch=[Diagnostics.Stopwatch]::StartNew()
$resourceTargetId=0
$resourceCreation=0L
$resourceReportRoot=Join-Path $resourceProject 'build\reports'
$resourceStamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')
$resourceOutput=Join-Path $resourceReportRoot ('resources-{0}.jsonl' -f $resourceStamp)
$resourcePhaseFile=Join-Path $resourceProject 'build\resource-trial-phase.txt'
$resourceStopFile=Join-Path $resourceProject 'build\resource-trial-stop.txt'
$resourceWriter=$null
$resourceSamples=0
$resourceReason='duration_limit'
try {
 if($Preflight) {
  Start-Sleep -Milliseconds $IntervalMilliseconds
  $null=$resourceSampler.Sample($PID)
  Start-Sleep -Milliseconds $IntervalMilliseconds
  $resourceRow=$resourceSampler.Sample($PID)
  [pscustomobject]@{ Mode='COUNTERS_PREFLIGHT_SELF_ONLY_NO_GAME'; Availability=$resourceSampler.Availability; Sample=$resourceRow } | ConvertTo-Json -Depth 4
  return
 }
 if(Test-Path -LiteralPath $resourceStopFile) { throw 'STALE_STOP_MARKER' }
 if($ExistingProcessId -or $ExistingCreation) {
  if(-not $ExistingProcessId -or -not $ExistingCreation) {throw 'ATTACH_REQUIRES_ID_AND_CREATION'}
  $resourceExisting=@(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
  if($resourceExisting.Count -ne 1 -or $resourceExisting[0].Id -ne $ExistingProcessId -or
   $resourceExisting[0].StartTime.ToFileTimeUtc() -ne $ExistingCreation -or
   $resourceExisting[0].Path -ne (Join-Path $resourceBin 'eu5.exe')) {throw 'ATTACH_TARGET_MISMATCH'}
  if((Get-FileHash -LiteralPath $resourceExisting[0].Path -Algorithm SHA256).Hash -ne 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF') {throw 'ATTACH_EXE_MISMATCH'}
  $resourceTargetId=$ExistingProcessId;$resourceCreation=$ExistingCreation
 } else {
  if(@(Get-Process -Name eu5 -ErrorAction SilentlyContinue).Count) { throw 'RESOURCE_TRIAL_REQUIRES_BASELINE_BEFORE_EU5' }
  & (Join-Path $PSScriptRoot 'Start-EU5MapTrial.ps1') -CheckOnly
 }
 $resourceWriter=[IO.StreamWriter]::new($resourceOutput,$false,[Text.UTF8Encoding]::new($false))
 $resourceWriter.AutoFlush=$true
 $resourceWriter.WriteLine(([ordered]@{ record='metadata'; utc=[DateTime]::UtcNow.ToString('o'); duration_sec=$DurationSeconds; interval_ms=$IntervalMilliseconds; attached_pid=$ExistingProcessId; attached_creation=$ExistingCreation; logical_processors=[Environment]::ProcessorCount; counters=$resourceSampler.Availability; private_payloads=0; game_calls=0; game_payload_reads=0 } | ConvertTo-Json -Compress -Depth 4))
 'RESOURCE_CAPTURE_READY output={0} max_seconds={1} interval_ms={2}; no game start' -f $resourceOutput,$DurationSeconds,$IntervalMilliseconds
 while($resourceWatch.Elapsed.TotalSeconds -lt $DurationSeconds) {
  Start-Sleep -Milliseconds $IntervalMilliseconds
  if(Test-Path -LiteralPath $resourceStopFile) {$resourceReason='explicit_stop';break}
  $resourceGames=@(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
  if($resourceGames.Count -gt 1) {throw 'AMBIGUOUS_EU5_PROCESS'}
  if($resourceGames.Count -eq 0 -and $resourceTargetId) {$resourceReason='target_exited';break}
  if($resourceGames.Count -eq 1) {
   $resourceGame=$resourceGames[0]
   if($resourceGame.Path -ne (Join-Path $resourceBin 'eu5.exe')) {throw 'TARGET_PATH_MISMATCH'}
   if(-not $resourceTargetId) {
    if((Get-FileHash -LiteralPath $resourceGame.Path -Algorithm SHA256).Hash -ne 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF') {throw 'TARGET_EXE_MISMATCH'}
    $resourceTargetId=$resourceGame.Id;$resourceCreation=$resourceGame.StartTime.ToFileTimeUtc()
    'RESOURCE_TARGET pid={0} creation={1}' -f $resourceTargetId,$resourceCreation
   }
   if($resourceGame.Id -ne $resourceTargetId -or $resourceGame.StartTime.ToFileTimeUtc() -ne $resourceCreation) {throw 'TARGET_REPLACED'}
  }
  $resourceRow=$resourceSampler.Sample($resourceTargetId)
  if($resourceTargetId -and $resourceRow['target_creation'] -ne $resourceCreation) {throw 'TARGET_CHANGED_DURING_SAMPLE'}
  $resourcePhase='unmarked'
  if(Test-Path -LiteralPath $resourcePhaseFile) {
   $resourcePhaseStream=[IO.File]::Open($resourcePhaseFile,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
   $resourcePhaseReader=[IO.StreamReader]::new($resourcePhaseStream)
   try {$resourceCandidate=$resourcePhaseReader.ReadToEnd().Trim()} finally {$resourcePhaseReader.Dispose()}
   if($resourceCandidate -match '^[a-z0-9_]{1,48}$') {$resourcePhase=$resourceCandidate}
  }
  $resourceRow['record']='sample';$resourceRow['utc']=[DateTime]::UtcNow.ToString('o');$resourceRow['phase']=$resourcePhase
  $resourceWriter.WriteLine(($resourceRow | ConvertTo-Json -Compress -Depth 4))
  ++$resourceSamples
  if($resourceSamples -le 2 -or $resourceSamples%15 -eq 0) {
   'RESOURCE_SAMPLE n={0} phase={1} pid={2} cpu_system={3:F1} cpu_eu5={4} free_ram_GiB={5:F2} gpu3D={6} worker_cpu_one_core={7} collector_ms={8:F1}' -f $resourceSamples,$resourcePhase,$resourceTargetId,$resourceRow['system_cpu_pct'],$resourceRow['eu5_cpu_system_pct'],($resourceRow['ram_available_bytes']/1GB),$resourceRow['gpu_system_3D_busiest_engine_pct'],$resourceRow['proxy_worker_cpu_one_core_pct'],$resourceRow['collector_sample_ms']
  }
  if((Get-Item -LiteralPath $resourceOutput).Length -gt 8388608) {$resourceReason='output_size_limit';break}
 }
} catch {
 $resourceReason='measurement_error'
 throw
} finally {
 if($resourceWriter) {
  $resourceWriter.WriteLine(([ordered]@{record='done';utc=[DateTime]::UtcNow.ToString('o');reason=$resourceReason;samples=$resourceSamples} | ConvertTo-Json -Compress))
  $resourceWriter.Dispose()
 }
 $resourceSampler.Dispose()
 if(-not $Preflight) {'RESOURCE_CAPTURE_DONE reason={0} samples={1} output={2}' -f $resourceReason,$resourceSamples,$resourceOutput}
}
