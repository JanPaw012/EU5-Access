# A bounded read-only probe for the already approved one-use DB67 session65.
# No game start, input, injection or native game call.
[CmdletBinding(PositionalBinding=$false)]param(
 [ValidateSet('menu','credits-open','credits-closed')][string]$Phase='menu'
)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$sessionPath=Join-Path $workspace 'build\reports\compat-read-start-20261111-65.json'
$receiptPath=Join-Path $workspace 'build\reports\compat-probe-build-20261111.json'
$session=Get-Content -LiteralPath $sessionPath -Raw | ConvertFrom-Json
$receipt=Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$probePath=Join-Path $workspace 'build\EU5AccessCompatDB67Probe.exe'
if($session.ExeHash -cne $expectedExe -or $receipt.ExpectedExeHash -cne $expectedExe -or
   $session.GameStartRequests -ne 1 -or $receipt.BuildWerror -ne $true -or $receipt.SelfTestExitCode -ne 0 -or
   [IO.Path]::GetFullPath($receipt.ProbePath) -ne $probePath -or
   (Get-FileHash -LiteralPath $receiptPath -Algorithm SHA256).Hash -cne $session.ProbeReceiptHash -or
   (Get-FileHash -LiteralPath $probePath -Algorithm SHA256).Hash -cne $session.ProbeHash -or
   $receipt.ProbeHash -cne $session.ProbeHash -or
   (Get-FileHash -LiteralPath $receipt.SelfTestLog -Algorithm SHA256).Hash -cne $receipt.SelfTestLogHash) { throw 'READ_PROBE_PROVENANCE_MISMATCH' }
$expectedSources=@('native\compat_db67_probe.c','native\compat_db67_profile.h','tools\Build-EU5CompatProbe.ps1') |
 ForEach-Object {[IO.Path]::GetFullPath((Join-Path $workspace $_))}
$actualSources=@($receipt.Sources | ForEach-Object {[IO.Path]::GetFullPath($_.Path)})
if($actualSources.Count -ne 3 -or @($actualSources | Sort-Object -Unique).Count -ne 3 -or
 @($actualSources | Where-Object {$_ -notin $expectedSources}).Count) { throw 'READ_PROBE_SOURCES' }
foreach($source in $receipt.Sources) { if((Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -cne $source.Hash) { throw 'READ_PROBE_SOURCE_CHANGED' } }
$report=Join-Path $workspace ('build\reports\compat-probe-runtime-20261111-'+$Phase+'-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'.json')
if(Test-Path -LiteralPath $report) { throw 'READ_PROBE_REPORT_EXISTS' }
$output=@(& $probePath ([string]$session.ProcessId) ([string]$session.Creation) $Phase)
$code=$LASTEXITCODE
$text=$output -join [Environment]::NewLine
$value=$text | ConvertFrom-Json
if($value.kind -cne 'EU5DB67MetadataProbe' -or $value.pid -ne $session.ProcessId -or $value.creation -ne $session.Creation) { throw 'READ_PROBE_OUTPUT_IDENTITY' }
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'READ_PROBE_EXIT='+$code
'READ_PROBE_REPORT='+$report