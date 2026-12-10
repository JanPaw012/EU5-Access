# Compare pinned production functions on the same public fixture.
# Only own source staging/build/execution. No EU5, NVDA, installation or input.
[CmdletBinding()]param(
 [ValidateRange(3,15)][int]$Rounds=7,
 [ValidateRange(10,1000)][int]$Iterations=50,
 [string]$CandidateReceipt
)
$ErrorActionPreference='Stop'
$taskProject=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$taskBaselinePath=Join-Path $taskProject 'build\diagnostics\menu-read-20261028-023904-5420025\result.json'
$taskBaseline=Get-Content -LiteralPath $taskBaselinePath -Raw | ConvertFrom-Json
$taskCompiler=Join-Path $taskProject 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$taskHarness=Join-Path $PSScriptRoot 'benchmarks\menu_read_benchmark.c'
function TaskHash([string]$taskPath){(Get-FileHash -LiteralPath $taskPath -Algorithm SHA256).Hash}
$taskCompilerHash=TaskHash $taskCompiler
if($taskCompilerHash -ne $taskBaseline.CompilerHash){throw 'BENCH_COMPILER_CHANGED'}
$taskHarnessHash=TaskHash $taskHarness
if($taskHarnessHash -ne $taskBaseline.HarnessHash){throw 'BENCH_FIXTURE_CHANGED'}
$taskBuilderHash=TaskHash $PSCommandPath
$taskNames=@('old542F','currentBE00')
$taskCandidate=$null
if($CandidateReceipt){
 $taskCandidate=Get-Content -LiteralPath $CandidateReceipt -Raw | ConvertFrom-Json
 if($taskCandidate.CompilerHash -ne $taskCompilerHash -or
    $taskCandidate.CoreHash -notmatch '^[0-9A-F]{64}$' -or
    (TaskHash $taskCandidate.Archive) -ne $taskCandidate.CoreHash){throw 'BENCH_CANDIDATE_MISMATCH'}
 $taskNames+=('candidate'+$taskCandidate.CoreHash.Substring(0,12))
}
$taskStarted=[DateTime]::UtcNow
$taskRun=Join-Path $taskProject ('build\diagnostics\menu-read-'+$taskStarted.ToString('yyyyMMdd-HHmmss-fffffff'))
[void][IO.Directory]::CreateDirectory($taskRun)
$taskSavedHarness=Join-Path $taskRun 'menu_read_benchmark.c'
$taskSavedBuilder=Join-Path $taskRun 'Measure-EU5MenuRead.ps1'
[IO.File]::Copy($taskHarness,$taskSavedHarness,$false)
[IO.File]::Copy($PSCommandPath,$taskSavedBuilder,$false)
$taskVariants=@{}
foreach($taskVariant in $taskNames){
 $taskStage=Join-Path $taskRun $taskVariant
 [void][IO.Directory]::CreateDirectory($taskStage)
 $taskExpected=@{}
 $taskBase=$null
 if($taskVariant -in @('old542F','currentBE00')){
  $taskBase=$taskBaseline.Variants.$taskVariant
  foreach($taskProperty in $taskBase.Sources.PSObject.Properties){$taskExpected[$taskProperty.Name]=$taskProperty.Value.Hash}
 }else{
  foreach($taskSource in $taskCandidate.SourcesAfter){$taskExpected[[IO.Path]::GetFileName($taskSource.File)]=$taskSource.Hash}
 }
 $taskPending=[Collections.Generic.Queue[string]]::new()
 $taskPending.Enqueue('eu5access_inprocess.c')
 $taskStaged=@{}
 while($taskPending.Count){
  $taskName=$taskPending.Dequeue()
  if($taskStaged.ContainsKey($taskName)){continue}
  if([IO.Path]::GetFileName($taskName) -ne $taskName -or -not $taskExpected.ContainsKey($taskName)){throw ('BENCH_UNPINNED_INCLUDE '+$taskName)}
  $taskSourcePath=if($taskBase){Join-Path (Split-Path -Parent $taskBase.Binary) $taskName}else{Join-Path (Join-Path $taskProject 'native') $taskName}
  if((TaskHash $taskSourcePath) -ne $taskExpected[$taskName]){throw ('BENCH_SOURCE_CHANGED '+$taskVariant+' '+$taskName)}
  $taskStagePath=Join-Path $taskStage $taskName
  [IO.File]::Copy($taskSourcePath,$taskStagePath,$false)
  $taskStaged[$taskName]=@{Source=$taskSourcePath;Staged=$taskStagePath;Hash=$taskExpected[$taskName]}
  foreach($taskInclude in [regex]::Matches([IO.File]::ReadAllText($taskStagePath),'(?m)^\s*#\s*include\s*"([^"\r\n]+)"')){
   $taskPending.Enqueue($taskInclude.Groups[1].Value)
  }
 }
 $taskBinary=Join-Path $taskStage 'menu-read.exe'
 & $taskCompiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -I $taskStage -o $taskBinary $taskSavedHarness -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw ('BENCH_BUILD_FAILED '+$taskVariant)}
 $taskVariants[$taskVariant]=@{Binary=$taskBinary;BinaryHash=(TaskHash $taskBinary);Sources=$taskStaged}
}
$taskSamples=@()
for($taskRound=0;$taskRound -lt $Rounds;$taskRound++){
 for($taskSlot=0;$taskSlot -lt $taskNames.Count;$taskSlot++){
  $taskVariant=$taskNames[($taskRound+$taskSlot)%$taskNames.Count]
  $taskBinary=$taskVariants[$taskVariant].Binary
  $taskOutput=@(& $taskBinary $Iterations)
  if($LASTEXITCODE -ne 0){throw ('BENCH_RUN_FAILED '+$taskVariant)}
  if($taskOutput.Count -ne 4){throw 'BENCH_SAMPLE_COUNT'}
  foreach($taskLine in $taskOutput){
   $taskSample=$taskLine | ConvertFrom-Json
   $taskSample | Add-Member -NotePropertyName variant -NotePropertyValue $taskVariant
   $taskSample | Add-Member -NotePropertyName round -NotePropertyValue $taskRound
   $taskSamples+=$taskSample
  }
 }
}
foreach($taskVariant in $taskVariants.Keys){
 if((TaskHash $taskVariants[$taskVariant].Binary) -ne $taskVariants[$taskVariant].BinaryHash){throw 'BENCH_BINARY_CHANGED'}
 foreach($taskName in $taskVariants[$taskVariant].Sources.Keys){
  $taskEntry=$taskVariants[$taskVariant].Sources[$taskName]
  if((TaskHash $taskEntry.Source) -ne $taskEntry.Hash -or (TaskHash $taskEntry.Staged) -ne $taskEntry.Hash){throw 'BENCH_INPUT_CHANGED_DURING_RUN'}
 }
}
if((TaskHash $taskHarness) -ne $taskHarnessHash -or (TaskHash $taskSavedHarness) -ne $taskHarnessHash -or
   (TaskHash $PSCommandPath) -ne $taskBuilderHash -or (TaskHash $taskSavedBuilder) -ne $taskBuilderHash -or
   (TaskHash $taskCompiler) -ne $taskCompilerHash){throw 'BENCH_TOOL_CHANGED'}
$taskSummary=@()
foreach($taskGroup in ($taskSamples | Group-Object variant,phase,strings)){
 $taskSorted=@($taskGroup.Group.us_per_operation | Sort-Object)
 $taskFirst=$taskGroup.Group[0]
 if(@($taskGroup.Group.reads_per_operation | Sort-Object -Unique).Count -ne 1 -or
    @($taskGroup.Group.bytes_per_operation | Sort-Object -Unique).Count -ne 1 -or
    @($taskGroup.Group.failed_reads | Sort-Object -Unique).Count -ne 1){throw 'BENCH_UNSTABLE_COUNTS'}
 $taskMiddle=[int][Math]::Floor($taskSorted.Count/2)
 $taskMedian=if($taskSorted.Count%2){$taskSorted[$taskMiddle]}else{($taskSorted[$taskMiddle-1]+$taskSorted[$taskMiddle])/2.0}
 $taskSummary+=[ordered]@{Variant=$taskFirst.variant;Phase=$taskFirst.phase;Strings=$taskFirst.strings;MedianUs=$taskMedian;MinUs=$taskSorted[0];MaxUs=$taskSorted[-1];Reads=$taskFirst.reads_per_operation;Bytes=$taskFirst.bytes_per_operation;FailedReadsPerOperation=($taskFirst.failed_reads/$taskFirst.iterations);Rounds=$taskSorted.Count;Iterations=$Iterations}
}
$taskReport=Join-Path $taskRun 'result.json'
[ordered]@{
 StartedUtc=$taskStarted.ToString('o');CompletedUtc=[DateTime]::UtcNow.ToString('o')
 Scope='synthetic graph, production functions, self-process RPM; not EU5 timing'
 BaselineReport=$taskBaselinePath;BaselineReportHash=(TaskHash $taskBaselinePath)
 CandidateReceipt=$CandidateReceipt;CandidateReceiptHash=if($CandidateReceipt){TaskHash $CandidateReceipt}else{$null}
 Compiler=$taskCompiler;CompilerHash=$taskCompilerHash
 Harness=$taskSavedHarness;HarnessHash=$taskHarnessHash;Builder=$taskSavedBuilder;BuilderHash=$taskBuilderHash
 Variants=$taskVariants;Samples=$taskSamples;Summary=$taskSummary
 GameStart=$false;GameMemoryRead=$false;Installation=$false;Speech=$false;RootSnapshot=$false;TreeDiscovery=$false
} | ConvertTo-Json -Depth 9 | Set-Content -LiteralPath $taskReport -Encoding utf8
$taskSummary | ForEach-Object {[pscustomobject]$_} | Format-Table -AutoSize
'MENU_READ_BENCH_REPORT '+$taskReport
