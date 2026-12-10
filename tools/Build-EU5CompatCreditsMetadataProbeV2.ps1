param()
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$receiptPath=Join-Path $workspace 'build/reports/compat-credits-metadata-probe-v2-build-20261111.json'
if(Test-Path -LiteralPath $receiptPath){throw 'PICKER_RECEIPT_EXISTS'}
$queue=[Collections.Generic.Queue[string]]::new()
$seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach($file in @('native/compat_db67_credits_metadata_probe_v2.c','native/compat_db67_probe.c')){$queue.Enqueue((Join-Path $workspace $file))}
while($queue.Count){
 $file=[IO.Path]::GetFullPath($queue.Dequeue())
 if(-not $file.StartsWith($workspace+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'PICKER_INCLUDE_OUTSIDE_PROJECT'}
 if(-not $seen.Add($file)){continue}
 foreach($match in [regex]::Matches([IO.File]::ReadAllText($file),'(?m)^\s*#\s*include\s*"([^"]+)"')){$queue.Enqueue((Join-Path (Split-Path -Parent $file) $match.Groups[1].Value))}
}
foreach($file in @('tools/Build-EU5CompatCreditsMetadataProbeV2.ps1','tools/Read-EU5CompatCreditsMetadataProbeV2-20261111.ps1')){[void]$seen.Add((Join-Path $workspace $file))}
$sources=@($seen | Sort-Object | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
if((Get-FileHash -LiteralPath (Join-Path $workspace 'native/compat_db67_probe.c')).Hash -cne 'BB37BB013089ABA5CE420F92B4C465F3D78BB49B64E670560D9D2E855A50903A' -or
 (Get-FileHash -LiteralPath (Join-Path $workspace 'native/compat_db67_profile.h')).Hash -cne '2D133FE52DA254F11DFDC351A938B5E52B27D0115B2D72A56F77DF9E8D6D715B'){throw 'PICKER_FROZEN_SOURCE_CHANGED'}
$compiler=Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$attempt=Join-Path $workspace ('build/compat-picker-probe-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
[void][IO.Directory]::CreateDirectory($attempt)
$prior=@{};$envNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP')
foreach($name in $envNames){$prior[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try {
 $cache=Join-Path $workspace 'build/compat-picker-probe-cache'
 foreach($folder in @('global','local','temp')){[void][IO.Directory]::CreateDirectory((Join-Path $cache $folder))}
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local';$env:TEMP=Join-Path $cache 'temp';$env:TMP=$env:TEMP
 $common=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
 $tests=@()
 $binary=Join-Path $attempt 'CreditsMetadataSelfTest.exe'
 $output=@(& $compiler @common '-DEU5_CREDITS_METADATA_SELFTEST' '-o' $binary (Join-Path $workspace 'native/compat_db67_credits_metadata_probe_v2.c') '-lkernel32' '-ladvapi32' 2>&1)
 [IO.File]::WriteAllText((Join-Path $attempt 'fixture-compiler.txt'),($output -join [Environment]::NewLine))
 if($LASTEXITCODE -ne 0){throw ('CREDITS_FIXTURE_BUILD_FAILED '+($output -join ' '))}
 $output=@(& $binary 2>&1);$code=$LASTEXITCODE;$result=$output -join [Environment]::NewLine;$log=Join-Path $attempt 'credits-metadata-selftest.txt'
 [IO.File]::WriteAllText($log,$result+[Environment]::NewLine)
 if($code -ne 0 -or $result -notmatch '^PASS compat_db67_credits_metadata checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0'){throw ('CREDITS_FIXTURE_FAILED '+$result)}
 $tests=@([pscustomobject]@{Name='credits_metadata';Output=$result;ExitCode=$code;Log=$log;LogHash=(Get-FileHash -LiteralPath $log).Hash})
 $probe=Join-Path $attempt 'EU5AccessCompatDB67CreditsMetadataProbe.exe'
 $output=@(& $compiler @common '-o' $probe (Join-Path $workspace 'native/compat_db67_credits_metadata_probe_v2.c') '-lkernel32' '-ladvapi32' 2>&1)
 [IO.File]::WriteAllText((Join-Path $attempt 'probe-compiler.txt'),($output -join [Environment]::NewLine))
 if($LASTEXITCODE -ne 0){throw ('PICKER_PROBE_COMPILE_FAILED '+($output -join ' '))}
 foreach($source in $sources){if((Get-FileHash -LiteralPath $source.Path).Hash -cne $source.Hash){throw 'PICKER_SOURCE_CHANGED'}}
 $receipt=[ordered]@{Kind='EU5DB67CreditsMetadataProbeBuild';Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o');ProbePath=$probe;ProbeHash=(Get-FileHash -LiteralPath $probe).Hash
  Sources=$sources;Tests=$tests;Werror=$true;CompilerHash=(Get-FileHash -LiteralPath $compiler).Hash;GameStarted=$false;Installed=$false;GameCalls=0}
 [IO.File]::WriteAllText($receiptPath,($receipt|ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 [pscustomobject]@{Result='PICKER_PROBE_BUILD_PASS';Receipt=$receiptPath;ProbeHash=$receipt.ProbeHash;Tests=$tests.Output}|ConvertTo-Json
} finally {foreach($name in $envNames){[Environment]::SetEnvironmentVariable($name,$prior[$name],'Process')}}
