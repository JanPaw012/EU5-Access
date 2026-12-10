# One read-only public-label attempt in approved session65; never starts EU5.
[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
. (Join-Path $workspace 'tools/compat_20261111/Get-LegacyReadProbeSources.ps1')
$sessionPath=Join-Path $workspace 'build/reports/compat-read-start-20261111-65.json'
$sessionHash='2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'
if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'LEGACY_SESSION_CHANGED'}
$session=Get-Content -LiteralPath $sessionPath -Raw | ConvertFrom-Json
$receipt=Get-Content -LiteralPath (Join-Path $workspace 'build/reports/compat-legacy-read-build-20261111.json') -Raw | ConvertFrom-Json
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$probe=Join-Path $workspace 'build/EU5AccessCompatDB67LegacyRead.exe'
$test=Join-Path $workspace 'build/EU5AccessCompatDB67LegacyReadSelfTest.exe'
$log=Join-Path $workspace 'build/reports/compat-legacy-read-selftest-20261111.txt'
if($session.ProcessId -ne 47740 -or [string]$session.Creation -cne '134388383042308989' -or $session.ExeHash -cne $expectedExe -or
 $receipt.Kind -cne 'EU5DB67LegacyReadProbeBuild' -or $receipt.SessionReceiptHash -cne $sessionHash -or
 $receipt.ExpectedExeHash -cne $expectedExe -or $receipt.SourceReaderUnchanged -ne $true -or $receipt.BuildWerror -ne $true -or $receipt.SelfTestExitCode -ne 0 -or
 [IO.Path]::GetFullPath($receipt.ProbePath) -ne $probe -or [IO.Path]::GetFullPath($receipt.SelfTestPath) -ne $test -or [IO.Path]::GetFullPath($receipt.SelfTestLog) -ne $log -or
 (Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash -cne $receipt.ProbeHash -or
 (Get-FileHash -LiteralPath $test -Algorithm SHA256).Hash -cne $receipt.SelfTestHash -or
 (Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash -cne $receipt.SelfTestLogHash){throw 'LEGACY_PROBE_PROVENANCE'}
$current=@(Get-LegacyReadProbeSources -Workspace $workspace)
if(($current | ConvertTo-Json -Compress) -cne ($receipt.Sources | ConvertTo-Json -Compress)){throw 'LEGACY_PROBE_SOURCE_SET_OR_HASH'}
if((Get-Content -LiteralPath $log -Raw) -notmatch '^PASS compat_db67_legacy_read checks=\d+ private_payload_reads=0 id0_payload_reads=0 game_calls=0 game_start=0 hooks=0 input=0\s*$'){throw 'LEGACY_FIXTURE_LOG'}
if($CheckOnly){'LEGACY_READ_CHECK_ONLY_PASS no_process_reads=1 no_game_start=1';return}
$report=Join-Path $workspace ('build/reports/compat-legacy-read-runtime-20261111-menu-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'.json')
$output=@(& $probe ([string]$session.ProcessId) ([string]$session.Creation));$code=$LASTEXITCODE;$text=$output -join [Environment]::NewLine
$value=$text | ConvertFrom-Json
if($value.kind -cne 'EU5DB67LegacyMenuReadProbe' -or $value.pid -ne $session.ProcessId -or [string]$value.creation -cne [string]$session.Creation -or
 $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.id0_payload_reads -ne 0 -or $value.action_ready -ne $false -or
 $value.memory_scan -ne $false -or $value.hooks -ne 0 -or $value.input -ne 0 -or
 (($code -eq 0) -ne ($value.status -ceq 'read_confirmed'))){throw 'LEGACY_PROBE_OUTPUT_IDENTITY'}
if($code -ne 0 -and @($value.labels | Where-Object {$_.legacy_match -or $_.pdx_match -or $_.utf16_length -ne 0}).Count){throw 'LEGACY_REFUSAL_PARTIAL_LABEL_OUTPUT'}
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'LEGACY_READ_EXIT='+$code
'LEGACY_READ_REPORT='+$report