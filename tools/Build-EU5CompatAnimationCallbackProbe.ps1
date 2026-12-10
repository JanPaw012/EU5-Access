# Compiles separate read-only probe and runs only its own-process fixture.
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$receiptPath=Join-Path $projectDirectory 'build/reports/compat-animation-callback-probe-build-20261111.json'
if(Test-Path -LiteralPath $receiptPath){throw 'ANIMATION_CALLBACK_PROBE_RECEIPT_EXISTS'}
$sourcePaths=@('native/compat_db67_animation_callback_probe.c','native/compat_db67_probe.c','native/compat_db67_profile.h','native/db67_native_preflight.h','native/db67_native_preflight.inc','native/db67_mode.h','native/db67_native_preflight_selftest.c','native/db67_propagation_metadata.h','native/db67_propagation_metadata.inc','native/db67_propagation_metadata_selftest.c',
 'tools/Build-EU5CompatAnimationCallbackProbe.ps1','tools/Read-EU5CompatAnimationCallbackProbe-20261111.ps1') |
 ForEach-Object {[IO.Path]::GetFullPath((Join-Path $projectDirectory $_))}
$sources=@($sourcePaths | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
if($sources[1].Hash -cne 'BB37BB013089ABA5CE420F92B4C465F3D78BB49B64E670560D9D2E855A50903A' -or
 $sources[2].Hash -cne '2D133FE52DA254F11DFDC351A938B5E52B27D0115B2D72A56F77DF9E8D6D715B'){throw 'FROZEN_STRUCTURAL_SOURCE_CHANGED'}
$sessionPath=Join-Path $projectDirectory 'build/reports/compat-read-start-20261111-65.json'
$sessionHash='2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'
if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'ANIMATION_CALLBACK_SESSION_CHANGED'}
$compiler=Join-Path $projectDirectory 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'COMPILER_MISSING'}
$envNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP');$prior=@{}
foreach($name in $envNames){$prior[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try {
 $cache=Join-Path $projectDirectory 'build/compat-animation-callback-probe-cache'
 foreach($folder in @('global','local','temp')){[IO.Directory]::CreateDirectory((Join-Path $cache $folder)) | Out-Null}
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
 $env:TEMP=Join-Path $cache 'temp';$env:TMP=$env:TEMP
 $attempt=Join-Path $projectDirectory ('build/compat-animation-callback-probe-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
 if(Test-Path -LiteralPath $attempt){throw 'ANIMATION_CALLBACK_ATTEMPT_EXISTS'}
 [IO.Directory]::CreateDirectory($attempt) | Out-Null
 $probeCandidate=Join-Path $attempt 'EU5AccessCompatDB67AnimationCallbackProbe.exe'
 $testCandidate=Join-Path $attempt 'EU5AccessCompatDB67AnimationCallbackProbeSelfTest.exe'
 $testLog=Join-Path $attempt 'selftest.txt'
 $argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 $started=Get-Date
 & $compiler @argsBase '-o' $probeCandidate $sourcePaths[0] '-lkernel32' '-ladvapi32'
 if($LASTEXITCODE -ne 0){throw 'ANIMATION_CALLBACK_PROBE_BUILD_FAILED'}
 & $compiler @argsBase '-DEU5_ANIMATION_CALLBACK_SELFTEST' '-o' $testCandidate $sourcePaths[0] '-lkernel32' '-ladvapi32'
 if($LASTEXITCODE -ne 0){throw 'ANIMATION_CALLBACK_PROBE_FIXTURE_BUILD_FAILED'}
 $output=@(& $testCandidate 2>&1);$testExit=$LASTEXITCODE
 $text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
 [IO.File]::WriteAllText($testLog,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 if($testExit -ne 0 -or $text -notmatch 'PASS compat_db67_animation_callback_probe checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0'){
    throw ('ANIMATION_CALLBACK_PROBE_FIXTURE_FAILED exit='+$testExit+' log='+$testLog)}
 # Reuse the unchanged propagation fixture and its exact source closure.
 $priorReceiptPath=Join-Path $projectDirectory 'build/reports/compat-animation-probe-build-20261111.json'
 $priorReceiptHash=(Get-FileHash -LiteralPath $priorReceiptPath -Algorithm SHA256).Hash
 $priorReceipt=Get-Content -LiteralPath $priorReceiptPath -Raw | ConvertFrom-Json
 $propPath=Join-Path $projectDirectory 'build/EU5AccessCompatDB67AnimationPropagationSelfTest.exe'
 $propLog=Join-Path $projectDirectory 'build/reports/compat-animation-propagation-selftest-20261111.txt'
 if($priorReceipt.Kind -cne 'EU5DB67AnimationReadOnlyProbeBuild' -or $priorReceipt.BuildWerror -ne $true -or
    $priorReceipt.PropagationSelfTestExitCode -ne 0 -or $priorReceipt.PropagationSelfTestPath -cne $propPath -or
    $priorReceipt.PropagationSelfTestLog -cne $propLog -or
    (Get-FileHash -LiteralPath $propPath).Hash -cne $priorReceipt.PropagationSelfTestHash -or
    (Get-FileHash -LiteralPath $propLog).Hash -cne $priorReceipt.PropagationSelfTestLogHash){throw 'CALLBACK_PRIOR_PROPAGATION_FIXTURE_CHANGED'}
 foreach($relative in @('native/db67_native_preflight.h','native/db67_mode.h','native/db67_propagation_metadata.h','native/db67_propagation_metadata.inc','native/db67_propagation_metadata_selftest.c')){
    $dependency=[IO.Path]::GetFullPath((Join-Path $projectDirectory $relative))
    $priorSource=@($priorReceipt.Sources | Where-Object {$_.Path -ceq $dependency})
    if($priorSource.Count -ne 1 -or (Get-FileHash -LiteralPath $dependency).Hash -cne $priorSource[0].Hash){throw 'CALLBACK_PROPAGATION_SOURCE_CHANGED'}
 }
 $propExit=0;$propText=Get-Content -LiteralPath $propLog -Raw
 if($propText -notmatch 'PASS db67_propagation_metadata checks=\d+ menu_reads=\d+ back_reads=\d+ game_calls=0 private_payload_reads=0 game_start=0 installed=0'){throw 'CALLBACK_PRIOR_PROPAGATION_FIXTURE_LOG'}
 if((Get-FileHash -LiteralPath $priorReceiptPath).Hash -cne $priorReceiptHash){throw 'CALLBACK_PRIOR_RECEIPT_CHANGED_DURING_BUILD'}
 foreach($source in $sources){if((Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -cne $source.Hash){throw 'ANIMATION_CALLBACK_SOURCE_CHANGED_DURING_BUILD'}}
 if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'ANIMATION_CALLBACK_SESSION_CHANGED_DURING_BUILD'}
 $probePath=Join-Path $projectDirectory 'build/EU5AccessCompatDB67AnimationCallbackProbe.exe'
 $testPath=Join-Path $projectDirectory 'build/EU5AccessCompatDB67AnimationCallbackProbeSelfTest.exe'
 $canonicalLog=Join-Path $projectDirectory 'build/reports/compat-animation-callback-probe-selftest-20261111.txt'
 Copy-Item -LiteralPath $probeCandidate -Destination $probePath
 Copy-Item -LiteralPath $testCandidate -Destination $testPath
 Copy-Item -LiteralPath $testLog -Destination $canonicalLog
 $receipt=[ordered]@{
  Kind='EU5DB67AnimationCallbackReadOnlyProbeBuild';Schema=1;CreatedUtc=(Get-Date).ToUniversalTime().ToString('o')
  ProbePath=$probePath;ProbeHash=(Get-FileHash -LiteralPath $probePath -Algorithm SHA256).Hash
  SelfTestPath=$testPath;SelfTestHash=(Get-FileHash -LiteralPath $testPath -Algorithm SHA256).Hash
  SelfTestExitCode=$testExit;SelfTestLog=$canonicalLog;SelfTestLogHash=(Get-FileHash -LiteralPath $canonicalLog -Algorithm SHA256).Hash
  PropagationSelfTestPath=$propPath;PropagationSelfTestHash=(Get-FileHash -LiteralPath $propPath -Algorithm SHA256).Hash
  PropagationSelfTestExitCode=$propExit;PropagationSelfTestLog=$propLog;PropagationSelfTestLogHash=(Get-FileHash -LiteralPath $propLog -Algorithm SHA256).Hash
  PropagationFixtureReusedFrom=$priorReceiptPath;PropagationFixtureReceiptHash=$priorReceiptHash
  AttemptSelfTestLog=$testLog;Sources=$sources;SessionReceiptHash=$sessionHash
  ExpectedExeHash='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
  BuildWerror=$true;CompilerPath=$compiler;CompilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash
  ElapsedSeconds=((Get-Date)-$started).TotalSeconds;GameStarted=$false;ProbeExecuted=$false;Installed=$false
 }
 [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 [pscustomobject]@{Result='ANIMATION_CALLBACK_PROBE_BUILD_AND_FIXTURE_PASS';Receipt=$receiptPath;ProbeHash=$receipt.ProbeHash;SelfTest=$text;PropagationSelfTest=$propText} | ConvertTo-Json
} finally {foreach($name in $envNames){[Environment]::SetEnvironmentVariable($name,$prior[$name],'Process')}}
