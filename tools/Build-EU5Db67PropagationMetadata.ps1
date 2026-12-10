param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$sourcePaths=@('native/db67_propagation_metadata.h','native/db67_propagation_metadata.inc',
 'native/db67_propagation_metadata_selftest.c','tools/Build-EU5Db67PropagationMetadata.ps1','native/db67_mode.h','native/db67_native_preflight.h')
$sources=@($sourcePaths | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath (Join-Path $projectDirectory $_) -Algorithm SHA256).Hash}})
$compiler=Join-Path $projectDirectory 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'COMPILER_MISSING'}
$attempt=Join-Path $projectDirectory ('build/db67-propagation-metadata-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
[IO.Directory]::CreateDirectory($attempt) | Out-Null
$envNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP');$prior=@{}
foreach($name in $envNames){$prior[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try {
 $cacheRoot=Join-Path $projectDirectory 'build/db67-propagation-metadata-cache'
 foreach($folder in @('global','local','temp')){[IO.Directory]::CreateDirectory((Join-Path $cacheRoot $folder)) | Out-Null}
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cacheRoot 'global';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cacheRoot 'local'
 $env:TEMP=Join-Path $cacheRoot 'temp';$env:TMP=$env:TEMP
 $candidate=Join-Path $attempt 'EU5AccessDB67PropagationMetadataSelfTest.exe'
 $compilerLog=Join-Path $attempt 'compiler.txt';$testLog=Join-Path $attempt 'selftest.txt'
 $started=Get-Date
 $compilerOutput=@(& $compiler 'cc' '-target' 'x86_64-windows-gnu' '-std=c11' '-O2' '-Wall' '-Wextra' '-Werror' '-o' $candidate (Join-Path $projectDirectory 'native/db67_propagation_metadata_selftest.c') 2>&1)
 $compilerExit=$LASTEXITCODE
 $compilerText=($compilerOutput | ForEach-Object {"$_"}) -join [Environment]::NewLine
 [IO.File]::WriteAllText($compilerLog,('ExitCode='+$compilerExit+[Environment]::NewLine+$compilerText+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
 if($compilerExit -ne 0){throw ('DB67_PROPAGATION_METADATA_BUILD_FAILED exit='+$compilerExit+' log='+$compilerLog+' '+$compilerText)}
 # The binary sees only synthetic address cells in its own process.
 $output=@(& $candidate 2>&1);$testExit=$LASTEXITCODE
 $testText=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
 [IO.File]::WriteAllText($testLog,$testText+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 if($testExit -ne 0 -or $testText -notmatch '^PASS db67_propagation_metadata checks=\d+ menu_reads=\d+ back_reads=\d+ game_calls=0 private_payload_reads=0 game_start=0 installed=0$'){
  throw ('DB67_PROPAGATION_METADATA_FIXTURE_FAILED exit='+$testExit+' log='+$testLog)}
 foreach($source in $sources){if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $source.Path) -Algorithm SHA256).Hash -cne $source.Hash){throw 'SOURCE_CHANGED_DURING_BUILD'}}
 $receipt=[ordered]@{
  Kind='EU5DB67IsolatedPropagationMetadataFixture';Schema=1;CreatedUtc=(Get-Date).ToUniversalTime().ToString('o')
  Sources=$sources;SelfTestPath=$candidate;SelfTestHash=(Get-FileHash -LiteralPath $candidate -Algorithm SHA256).Hash
  SelfTestLog=$testLog;SelfTestLogHash=(Get-FileHash -LiteralPath $testLog -Algorithm SHA256).Hash;SelfTestExitCode=$testExit
  CompilerPath=$compiler;CompilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash
  CompilerLog=$compilerLog;CompilerExitCode=$compilerExit;Werror=$true;ElapsedSeconds=((Get-Date)-$started).TotalSeconds
  ProductionIncluded=$false;RuntimeContractConfirmed=$false;GameStarted=$false;Installed=$false
  NativeGameCalls=0;PrivatePayloadReads=0
 }
 $receiptPath=Join-Path $attempt 'receipt.json'
 [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 Copy-Item -LiteralPath $receiptPath -Destination (Join-Path $projectDirectory 'build/reports/db67-propagation-metadata-build-20261111.json')
 [pscustomobject]@{Result='DB67_PROPAGATION_METADATA_OWN_FIXTURE_PASS';Receipt=$receiptPath;SelfTest=$testText} | ConvertTo-Json
} finally {foreach($name in $envNames){[Environment]::SetEnvironmentVariable($name,$prior[$name],'Process')}}