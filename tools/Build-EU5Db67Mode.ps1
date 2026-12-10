param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$sourcePaths=@('native/db67_mode.h','native/db67_mode.inc','native/db67_mode_selftest.c','tools/Build-EU5Db67Mode.ps1')
$sources=@($sourcePaths | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath (Join-Path $projectDirectory $_) -Algorithm SHA256).Hash}})
$compiler=Join-Path $projectDirectory 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'COMPILER_MISSING'}
$attempt=Join-Path $projectDirectory ('build/db67-mode-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $attempt -ErrorAction Stop | Out-Null
$environmentNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP')
$previousEnvironment=@{}
foreach($name in $environmentNames){$previousEnvironment[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
$cacheRoot=Join-Path $projectDirectory 'build/db67-mode-cache'
try {
    foreach($folder in @('global','local','temp')){New-Item -ItemType Directory -Path (Join-Path $cacheRoot $folder) -Force | Out-Null}
    $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cacheRoot 'global'
    $env:ZIG_LOCAL_CACHE_DIR=Join-Path $cacheRoot 'local'
    $env:TEMP=Join-Path $cacheRoot 'temp'
    $env:TMP=$env:TEMP
    $candidate=Join-Path $attempt 'EU5AccessDB67ModeSelfTest.exe'
    $log=Join-Path $attempt 'selftest.txt'
    $started=Get-Date
    $compilerOutput=@(& $compiler 'cc' '-target' 'x86_64-windows-gnu' '-std=c11' '-O2' '-Wall' '-Wextra' '-Werror' '-o' $candidate (Join-Path $projectDirectory 'native/db67_mode_selftest.c') 2>&1)
    $compilerExit=$LASTEXITCODE
    $compilerLog=Join-Path $attempt 'compiler.txt'
    $compilerText=($compilerOutput | ForEach-Object {"$_"}) -join [Environment]::NewLine
    [IO.File]::WriteAllText($compilerLog,('ExitCode='+$compilerExit+[Environment]::NewLine+$compilerText+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
    if($compilerExit -ne 0){throw ('DB67_MODE_SELFTEST_BUILD_FAILED exit='+$compilerExit+' log='+$compilerLog+' '+$compilerText)}
    # Only synthetic memory and callback fixtures. No attachment to EU5.
    $output=@(& $candidate 2>&1)
    $testExit=$LASTEXITCODE
    $testText=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
    [IO.File]::WriteAllText($log,$testText+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
    if($testExit -ne 0 -or $testText -notmatch '^PASS db67_mode checks=\d+ game_calls=0 private_payload_reads=0 game_start=0 installed=0$'){
        throw ('DB67_MODE_SELFTEST_FAILED exit='+$testExit+' log='+$log)
    }
    foreach($source in $sources){if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $source.Path) -Algorithm SHA256).Hash -ne $source.Hash){throw 'SOURCE_CHANGED_DURING_BUILD'}}
    $receipt=[ordered]@{
        Kind='EU5DB67IsolatedModeFixture';Schema=1;CreatedUtc=(Get-Date).ToUniversalTime().ToString('o')
        Sources=$sources;SelfTestPath=$candidate;SelfTestHash=(Get-FileHash -LiteralPath $candidate -Algorithm SHA256).Hash
        SelfTestLog=$log;SelfTestLogHash=(Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash;SelfTestExitCode=$testExit;CompilerExitCode=$compilerExit;CompilerLog=$compilerLog
        CompilerPath=$compiler;CompilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash;Werror=$true
        ElapsedSeconds=((Get-Date)-$started).TotalSeconds;ProductionIncluded=$false;NativeGameCalls=$false
        RuntimeContractConfirmed=$false;GameStarted=$false;Installed=$false
    }
    $receiptPath=Join-Path $attempt 'receipt.json'
    [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
    Copy-Item -LiteralPath $receiptPath -Destination (Join-Path $projectDirectory 'build/reports/db67-mode-build-20261111.json')
    [pscustomobject]@{Result='DB67_MODE_OWN_FIXTURE_PASS';Receipt=$receiptPath;SelfTest=$testText} | ConvertTo-Json
} finally {
    foreach($name in $environmentNames){[Environment]::SetEnvironmentVariable($name,$previousEnvironment[$name],'Process')}
}