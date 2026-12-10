param()
$ErrorActionPreference='Stop'
$workspace=Split-Path -Parent $PSScriptRoot
$attempt=Join-Path $workspace ('build/mods-probe/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
[void][IO.Directory]::CreateDirectory($attempt)
$compiler=Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $workspace 'build/compat-dialog-probe-cache/global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $workspace 'build/compat-dialog-probe-cache/local'
$env:TEMP=$attempt;$env:TMP=$attempt
$sources=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$queue=[Collections.Generic.Queue[string]]::new()
foreach($entry in @('native/db67_mods_probe.c','native/db67_mods_metadata_selftest.c','native/db67_mods_binding_selftest.c','native/db67_mods_catalog_metadata_selftest.c')){$queue.Enqueue((Join-Path $workspace $entry))}
while($queue.Count){
 $p=[IO.Path]::GetFullPath($queue.Dequeue())
 if(-not $p.StartsWith($workspace+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'SOURCE_OUTSIDE_PROJECT'}
 if(-not $sources.Add($p)){continue}
 foreach($m in [regex]::Matches([IO.File]::ReadAllText($p),'(?m)^\s*#\s*include\s*"([^"]+)"')){$queue.Enqueue((Join-Path (Split-Path -Parent $p) $m.Groups[1].Value))}
}
[void]$sources.Add($PSCommandPath);[void]$sources.Add((Join-Path $workspace 'tools/Read-EU5ModsProbe.ps1'))
$hashes=@($sources|Sort-Object|ForEach-Object{[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$flags=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
$probe=Join-Path $attempt 'probe.exe'
& $compiler @flags '-o' $probe (Join-Path $workspace 'native/db67_mods_probe.c') '-lkernel32' '-ladvapi32' '-luser32'
if($LASTEXITCODE){throw 'PROBE_BUILD_FAILED'}
$output=@()
foreach($fixture in @('db67_mods_metadata','db67_mods_binding','db67_mods_catalog_metadata')){
 $test=Join-Path $attempt ($fixture+'.exe')
 & $compiler @flags '-o' $test (Join-Path $workspace ('native/'+$fixture+'_selftest.c')) '-lkernel32' '-ladvapi32' '-luser32'
 if($LASTEXITCODE){throw 'FIXTURE_BUILD_FAILED'}
 $output+=@(& $test 2>&1);if($LASTEXITCODE){throw 'FIXTURE_FAILED'}
}
foreach($s in $hashes){if((Get-FileHash -LiteralPath $s.Path).Hash -cne $s.Hash){throw 'SOURCE_CHANGED'}}
$receipt=[ordered]@{Probe=$probe;ProbeHash=(Get-FileHash -LiteralPath $probe).Hash;Sources=$hashes;Werror=$true;SelfTest=$output;GameCalls=0;GameStarted=$false;Installed=$false}
$receipt|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $attempt 'receipt.json')
$receipt|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $workspace 'build/reports/mods-probe-build-20261113.json')
'RECEIPT='+(Join-Path $attempt 'receipt.json')
$output
