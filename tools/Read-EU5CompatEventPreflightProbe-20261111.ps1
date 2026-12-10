# One read-only metadata attempt in approved session65. Never starts the game.
[CmdletBinding(PositionalBinding=$false)]param(
 [ValidateSet('menu','credits-open','credits-closed')][string]$Phase='menu',
 [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$sessionPath=Join-Path $workspace 'build/reports/compat-read-start-20261111-65.json'
$sessionHash='2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'
if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'EVENT_PREFLIGHT_SESSION_CHANGED'}
$session=Get-Content -LiteralPath $sessionPath -Raw | ConvertFrom-Json
$receiptPath=Join-Path $workspace 'build/reports/compat-event-preflight-probe-build-20261111.json'
$receipt=Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$probe=Join-Path $workspace 'build/EU5AccessCompatDB67EventPreflightProbe.exe'
$test=Join-Path $workspace 'build/EU5AccessCompatDB67EventPreflightProbeSelfTest.exe'
$log=Join-Path $workspace 'build/reports/compat-event-preflight-probe-selftest-20261111.txt'
if($session.ProcessId -ne 47740 -or [string]$session.Creation -cne '134388383042308989' -or
 $session.ExeHash -cne $expectedExe -or $session.GameStartRequests -ne 1 -or
 $receipt.Kind -cne 'EU5DB67EventPreflightReadOnlyProbeBuild' -or $receipt.ExpectedExeHash -cne $expectedExe -or
 $receipt.SessionReceiptHash -cne $sessionHash -or $receipt.BuildWerror -ne $true -or $receipt.SelfTestExitCode -ne 0 -or
 [IO.Path]::GetFullPath($receipt.ProbePath) -ne $probe -or [IO.Path]::GetFullPath($receipt.SelfTestPath) -ne $test -or
 [IO.Path]::GetFullPath($receipt.SelfTestLog) -ne $log -or
 (Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash -cne $receipt.ProbeHash -or
 (Get-FileHash -LiteralPath $test -Algorithm SHA256).Hash -cne $receipt.SelfTestHash -or
 (Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash -cne $receipt.SelfTestLogHash){throw 'EVENT_PREFLIGHT_PROBE_PROVENANCE'}
$expected=@('native/compat_db67_event_preflight_probe.c','native/compat_db67_probe.c','native/compat_db67_profile.h','native/db67_native_preflight.h','native/db67_native_preflight.inc','native/db67_mode.h','native/db67_native_preflight_selftest.c',
 'tools/Build-EU5CompatEventPreflightProbe.ps1','tools/Read-EU5CompatEventPreflightProbe-20261111.ps1') |
 ForEach-Object {[IO.Path]::GetFullPath((Join-Path $workspace $_))}
$actual=@($receipt.Sources | ForEach-Object {[IO.Path]::GetFullPath($_.Path)})
if($actual.Count -ne 9 -or @($actual | Sort-Object -Unique).Count -ne 9 -or
 @($actual | Where-Object {$_ -notin $expected}).Count){throw 'EVENT_PREFLIGHT_PROBE_SOURCE_SET'}
foreach($source in $receipt.Sources){if((Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -cne $source.Hash){throw 'EVENT_PREFLIGHT_PROBE_SOURCE_CHANGED'}}
$testText=Get-Content -LiteralPath $log -Raw
if($testText -notmatch 'PASS compat_db67_event_preflight_probe checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0'){throw 'EVENT_PREFLIGHT_PROBE_FIXTURE_LOG'}
if($CheckOnly){'EVENT_PREFLIGHT_PROBE_CHECK_ONLY_PASS no_process_reads=1 no_game_start=1';return}
$report=Join-Path $workspace ('build/reports/compat-event-preflight-probe-runtime-20261111-'+$Phase+'-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'.json')
if(Test-Path -LiteralPath $report){throw 'EVENT_PREFLIGHT_PROBE_REPORT_EXISTS'}
$output=@(& $probe ([string]$session.ProcessId) ([string]$session.Creation) $Phase)
$code=$LASTEXITCODE
$text=$output -join [Environment]::NewLine
$value=$text | ConvertFrom-Json
if($value.kind -cne 'EU5DB67EventPreflightMetadataProbe' -or $value.pid -ne $session.ProcessId -or
 [string]$value.creation -cne [string]$session.Creation -or $value.requested_phase -cne $Phase -or
 $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.text_payload_dereferences -ne 0 -or
 $value.mode_evaluated -ne $false -or $value.action_ready -ne $false -or
 (($code -eq 0) -ne ($value.status -ceq 'metadata_observed'))){throw 'EVENT_PREFLIGHT_PROBE_OUTPUT_IDENTITY'}
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'EVENT_PREFLIGHT_PROBE_EXIT='+$code
'EVENT_PREFLIGHT_PROBE_REPORT='+$report
