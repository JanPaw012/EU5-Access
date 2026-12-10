param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$receiptPath=Join-Path $projectDirectory 'build/reports/compat-probe-build-20261111.json'
if(Test-Path -LiteralPath $receiptPath){throw 'COMPAT_PROBE_RECEIPT_ALREADY_EXISTS'}
$sourcePaths=@(
    (Join-Path $projectDirectory 'native/compat_db67_probe.c'),
    (Join-Path $projectDirectory 'native/compat_db67_profile.h'),
    (Join-Path $projectDirectory 'tools/Build-EU5CompatProbe.ps1')
)
$sources=@($sourcePaths | ForEach-Object {[pscustomobject]@{Path=[IO.Path]::GetFullPath($_);Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
$compiler=Join-Path $projectDirectory 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'COMPILER_MISSING'}
$environmentNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP')
$previousEnvironment=@{}
foreach($name in $environmentNames){$previousEnvironment[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
$cacheRoot=Join-Path $projectDirectory 'build/compat-probe-cache'
try {
    foreach($folder in @('global','local','temp')){New-Item -ItemType Directory -Path (Join-Path $cacheRoot $folder) -Force | Out-Null}
    $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cacheRoot 'global'
    $env:ZIG_LOCAL_CACHE_DIR=Join-Path $cacheRoot 'local'
    $env:TEMP=Join-Path $cacheRoot 'temp'
    $env:TMP=$env:TEMP
$attempt=Join-Path $projectDirectory ('build/compat-probe-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $attempt -ErrorAction Stop | Out-Null
$probeCandidate=Join-Path $attempt 'EU5AccessCompatDB67Probe.exe'
$selfTestCandidate=Join-Path $attempt 'EU5AccessCompatDB67ProbeSelfTest.exe'
$selfTestLog=Join-Path $attempt 'selftest.txt'
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
$buildStarted=Get-Date
& $compiler @argsBase '-o' $probeCandidate $sourcePaths[0] '-lkernel32' '-ladvapi32'
if($LASTEXITCODE -ne 0){throw 'COMPAT_PROBE_BUILD_FAILED'}
& $compiler @argsBase '-DEU5_COMPAT_SELFTEST' '-o' $selfTestCandidate $sourcePaths[0] '-lkernel32' '-ladvapi32'
if($LASTEXITCODE -ne 0){throw 'COMPAT_PROBE_SELFTEST_BUILD_FAILED'}
# This is the only executed binary: own-process synthetic fixtures, no EU5.
$testOutput=@(& $selfTestCandidate 2>&1)
$testExit=$LASTEXITCODE
$testText=($testOutput | ForEach-Object {"$_"}) -join [Environment]::NewLine
[IO.File]::WriteAllText($selfTestLog,$testText+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
if($testExit -ne 0 -or $testText -notmatch 'PASS compat_db67_probe checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0'){
    throw ('COMPAT_PROBE_SELFTEST_FAILED exit='+$testExit+' log='+$selfTestLog)
}
foreach($source in $sources){if((Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -ne $source.Hash){throw 'SOURCE_CHANGED_DURING_BUILD'}}
$probePath=Join-Path $projectDirectory 'build/EU5AccessCompatDB67Probe.exe'
$selfTestPath=Join-Path $projectDirectory 'build/EU5AccessCompatDB67ProbeSelfTest.exe'
Copy-Item -LiteralPath $probeCandidate -Destination $probePath
Copy-Item -LiteralPath $selfTestCandidate -Destination $selfTestPath
$canonicalLog=Join-Path $projectDirectory 'build/reports/compat-probe-selftest-20261111.txt'
Copy-Item -LiteralPath $selfTestLog -Destination $canonicalLog
$receipt=[ordered]@{
    Kind='EU5DB67ReadOnlyProbeBuild';Schema=1;CreatedUtc=(Get-Date).ToUniversalTime().ToString('o')
    ProbePath=$probePath;ProbeHash=(Get-FileHash -LiteralPath $probePath -Algorithm SHA256).Hash
    SelfTestPath=$selfTestPath;SelfTestHash=(Get-FileHash -LiteralPath $selfTestPath -Algorithm SHA256).Hash
    SelfTestExitCode=$testExit;SelfTestLog=$canonicalLog;SelfTestLogHash=(Get-FileHash -LiteralPath $canonicalLog -Algorithm SHA256).Hash
    AttemptSelfTestLog=$selfTestLog
    Sources=$sources;ExpectedExeHash='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
    BuildWerror=$true;CompilerPath=$compiler;CompilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash
    ElapsedSeconds=((Get-Date)-$buildStarted).TotalSeconds;GameStarted=$false;ProbeExecuted=$false;Installed=$false
}
[IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
[pscustomobject]@{Result='COMPAT_PROBE_BUILD_AND_OWN_PROCESS_FIXTURE_PASS';Receipt=$receiptPath;ProbeHash=$receipt.ProbeHash;SelfTest=$testText} | ConvertTo-Json -Depth 3
} finally {
    foreach($name in $environmentNames){[Environment]::SetEnvironmentVariable($name,$previousEnvironment[$name],'Process')}
}