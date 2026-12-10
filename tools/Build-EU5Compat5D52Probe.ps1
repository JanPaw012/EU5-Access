[CmdletBinding()]param()
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$source=Join-Path $root 'native/compat_5d52_probe.c'
$static=Join-Path $root 'build/reports/compat-5d52-registry-witnesses-20261202.json'
$receipt=Join-Path $root 'build/reports/compat-5d52-probe-build-20261202.json'
if(Test-Path -LiteralPath $receipt){throw 'PROBE_RECEIPT_EXISTS'}
$witness=Get-Content -LiteralPath $static -Raw|ConvertFrom-Json
if($witness.exe_sha256 -cne $expected -or $witness.candidate_table_rva -cne 'FBD87E8' -or
   $witness.dll_admission -ne $false){throw 'PROFILE_STATIC_EVIDENCE'}
$paths=@($source,$static,$PSCommandPath,(Join-Path $root 'native/compat_5d52_probe_profile.h'),(Join-Path $root 'native/compat_db67_probe.c'))
$sources=@($paths|ForEach-Object{[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$compiler=Join-Path $root 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$attempt=Join-Path $root ('build/compat-5d52-probe/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
$cache=Join-Path $root 'build/compat-probe-cache'
foreach($folder in @($attempt,(Join-Path $cache 'global'),(Join-Path $cache 'local'))){
 [void][IO.Directory]::CreateDirectory($folder)
}
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
$env:TEMP=$attempt
$env:TMP=$attempt
$flags=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
$probe=Join-Path $attempt 'probe.exe'
$test=Join-Path $attempt 'fixture.exe'
& $compiler @flags '-o' $probe $source '-lkernel32' '-ladvapi32'
if($LASTEXITCODE){throw 'PROBE_BUILD_FAILED'}
& $compiler @flags '-DEU5_COMPAT_SELFTEST' '-o' $test $source '-lkernel32' '-ladvapi32'
if($LASTEXITCODE){throw 'FIXTURE_BUILD_FAILED'}
$result=@(& $test)
if($LASTEXITCODE -or ($result -join ' ') -notmatch '^PASS compat_db67_probe checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0'){throw 'FIXTURE_FAILED'}
foreach($entry in $sources){if((Get-FileHash -LiteralPath $entry.Path).Hash -cne $entry.Hash){throw 'SOURCE_CHANGED'}}
$record=[ordered]@{Kind='EU55D52MetadataProbeBuild';Schema=1;Probe=$probe;ProbeHash=(Get-FileHash -LiteralPath $probe).Hash
 FixtureHash=(Get-FileHash -LiteralPath $test).Hash;ExpectedExeHash=$expected;Sources=$sources;Werror=$true
 SelfTest=$result;GameStarted=$false;DllBuilt=$false;Installed=$false}
$record|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $receipt -Encoding utf8
$result
'RECEIPT='+$receipt
