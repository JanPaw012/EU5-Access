param()
$ErrorActionPreference='Stop'
$workspace=Split-Path -Parent $PSScriptRoot
$attempt=Join-Path $workspace ('build/tester-probe-v2/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
[IO.Directory]::CreateDirectory($attempt) | Out-Null
$compiler=Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $workspace 'build/compat-dialog-probe-cache/global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $workspace 'build/compat-dialog-probe-cache/local'
$env:TEMP=$attempt
$env:TMP=$attempt
$source=Join-Path $workspace 'native/compat_db67_tester_probe_v2.c'
$base=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
$probe=Join-Path $attempt 'probe.exe'
$test=Join-Path $attempt 'test.exe'
$adapter=Join-Path $attempt 'adapter.exe'
& $compiler @base '-o' $probe $source '-lkernel32' '-ladvapi32'
if($LASTEXITCODE){throw 'PROBE_BUILD_FAILED'}
& $compiler @base '-DEU5_DIALOG_SELFTEST' '-o' $test $source '-lkernel32' '-ladvapi32'
if($LASTEXITCODE){throw 'FIXTURE_BUILD_FAILED'}
& $compiler @base '-o' $adapter (Join-Path $workspace 'native/db67_tester_adapter_probe.c') '-lkernel32' '-ladvapi32' '-luser32'
if($LASTEXITCODE){throw 'ADAPTER_BUILD_FAILED'}
$output=@(& $test 2>&1)
if($LASTEXITCODE){throw ('FIXTURE_FAILED '+($output -join "`n"))}
$log=Join-Path $attempt 'selftest.txt'
$output | Set-Content -LiteralPath $log
$paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$queue=[Collections.Generic.Queue[string]]::new()
$queue.Enqueue($source)
$queue.Enqueue((Join-Path $workspace 'native/db67_tester_adapter_probe.c'))
while($queue.Count){
 $path=[IO.Path]::GetFullPath($queue.Dequeue())
 if(-not $path.StartsWith($workspace+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'SOURCE_OUTSIDE_PROJECT'}
 if(-not $paths.Add($path)){continue}
 foreach($m in [regex]::Matches([IO.File]::ReadAllText($path),'(?m)^\s*#\s*include\s*"([^"]+)"')){
  $queue.Enqueue((Join-Path (Split-Path -Parent $path) $m.Groups[1].Value))
 }
}
[void]$paths.Add($PSCommandPath)
[void]$paths.Add((Join-Path $workspace 'tools/Read-EU5TesterProbeV2.ps1'))
$sources=@($paths | Sort-Object) | ForEach-Object {
 $p=$_
 [pscustomobject]@{Path=$p;Hash=(Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash}
}
$receipt=[ordered]@{Probe=$probe;ProbeHash=(Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash;Adapter=$adapter;AdapterHash=(Get-FileHash -LiteralPath $adapter -Algorithm SHA256).Hash;SelfTest=$output;SelfTestLog=$log;Sources=@($sources);Werror=$true;GameStarted=$false;GameCalls=0;ProcessReads=0}
$receiptPath=Join-Path $attempt 'receipt.json'
$receipt | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $receiptPath
$receipt | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $workspace 'build/reports/tester-probe-v2-build-20261112.json')
'RECEIPT='+$receiptPath
$output
