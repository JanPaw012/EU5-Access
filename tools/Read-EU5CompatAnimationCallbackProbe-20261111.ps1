# One read-only metadata attempt in approved session65. Never starts the game.
[CmdletBinding(PositionalBinding=$false)]param(
 [ValidateSet('menu','credits-open','credits-closed')][string]$Phase='menu',
 [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$sessionPath=Join-Path $workspace 'build/reports/compat-read-start-20261111-65.json'
$sessionHash='2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'
if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'ANIMATION_CALLBACK_SESSION_CHANGED'}
$session=Get-Content -LiteralPath $sessionPath -Raw | ConvertFrom-Json
$receiptPath=Join-Path $workspace 'build/reports/compat-animation-callback-probe-build-20261111.json'
$receipt=Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$probe=Join-Path $workspace 'build/EU5AccessCompatDB67AnimationCallbackProbe.exe'
$test=Join-Path $workspace 'build/EU5AccessCompatDB67AnimationCallbackProbeSelfTest.exe'
$log=Join-Path $workspace 'build/reports/compat-animation-callback-probe-selftest-20261111.txt'
if($session.ProcessId -ne 47740 -or [string]$session.Creation -cne '134388383042308989' -or
 $session.ExeHash -cne $expectedExe -or $session.GameStartRequests -ne 1 -or
 $receipt.Kind -cne 'EU5DB67AnimationCallbackReadOnlyProbeBuild' -or $receipt.ExpectedExeHash -cne $expectedExe -or
 $receipt.SessionReceiptHash -cne $sessionHash -or $receipt.BuildWerror -ne $true -or $receipt.SelfTestExitCode -ne 0 -or
 [IO.Path]::GetFullPath($receipt.ProbePath) -ne $probe -or [IO.Path]::GetFullPath($receipt.SelfTestPath) -ne $test -or
 [IO.Path]::GetFullPath($receipt.SelfTestLog) -ne $log -or
 (Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash -cne $receipt.ProbeHash -or
 (Get-FileHash -LiteralPath $test -Algorithm SHA256).Hash -cne $receipt.SelfTestHash -or
 (Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash -cne $receipt.SelfTestLogHash){throw 'ANIMATION_CALLBACK_PROBE_PROVENANCE'}
$expected=@('native/compat_db67_animation_callback_probe.c','native/compat_db67_probe.c','native/compat_db67_profile.h','native/db67_native_preflight.h','native/db67_native_preflight.inc','native/db67_mode.h','native/db67_native_preflight_selftest.c','native/db67_propagation_metadata.h','native/db67_propagation_metadata.inc','native/db67_propagation_metadata_selftest.c',
 'tools/Build-EU5CompatAnimationCallbackProbe.ps1','tools/Read-EU5CompatAnimationCallbackProbe-20261111.ps1') |
 ForEach-Object {[IO.Path]::GetFullPath((Join-Path $workspace $_))}
$actual=@($receipt.Sources | ForEach-Object {[IO.Path]::GetFullPath($_.Path)})
if($actual.Count -ne 12 -or @($actual | Sort-Object -Unique).Count -ne 12 -or
 @($actual | Where-Object {$_ -notin $expected}).Count){throw 'ANIMATION_CALLBACK_PROBE_SOURCE_SET'}
foreach($source in $receipt.Sources){if((Get-FileHash -LiteralPath $source.Path -Algorithm SHA256).Hash -cne $source.Hash){throw 'ANIMATION_CALLBACK_PROBE_SOURCE_CHANGED'}}
$testText=Get-Content -LiteralPath $log -Raw
if($testText -notmatch 'PASS compat_db67_animation_callback_probe checks=\d+ private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0'){throw 'ANIMATION_CALLBACK_PROBE_FIXTURE_LOG'}
$propPath=Join-Path $workspace 'build/EU5AccessCompatDB67AnimationPropagationSelfTest.exe'
$propLog=Join-Path $workspace 'build/reports/compat-animation-propagation-selftest-20261111.txt'
if($receipt.PropagationSelfTestExitCode -ne 0 -or
 [IO.Path]::GetFullPath($receipt.PropagationSelfTestPath) -ne $propPath -or
 [IO.Path]::GetFullPath($receipt.PropagationSelfTestLog) -ne $propLog -or
 (Get-FileHash -LiteralPath $propPath -Algorithm SHA256).Hash -cne $receipt.PropagationSelfTestHash -or
 (Get-FileHash -LiteralPath $propLog -Algorithm SHA256).Hash -cne $receipt.PropagationSelfTestLogHash){throw 'ANIMATION_CALLBACK_PROPAGATION_FIXTURE_PROVENANCE'}
$priorReceiptPath=Join-Path $workspace 'build/reports/compat-animation-probe-build-20261111.json'
if($receipt.PropagationFixtureReusedFrom -cne $priorReceiptPath -or
   (Get-FileHash -LiteralPath $priorReceiptPath).Hash -cne $receipt.PropagationFixtureReceiptHash){throw 'CALLBACK_PRIOR_PROPAGATION_RECEIPT_CHANGED'}
$propText=Get-Content -LiteralPath $propLog -Raw
if($propText -notmatch 'PASS db67_propagation_metadata checks=\d+ menu_reads=\d+ back_reads=\d+ game_calls=0 private_payload_reads=0 game_start=0 installed=0'){throw 'ANIMATION_CALLBACK_PROPAGATION_FIXTURE_LOG'}
if($CheckOnly){'ANIMATION_CALLBACK_PROBE_CHECK_ONLY_PASS no_process_reads=1 no_game_start=1';return}
$report=Join-Path $workspace ('build/reports/compat-animation-callback-probe-runtime-20261111-'+$Phase+'-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'.json')
if(Test-Path -LiteralPath $report){throw 'ANIMATION_CALLBACK_PROBE_REPORT_EXISTS'}
$output=@(& $probe ([string]$session.ProcessId) ([string]$session.Creation) $Phase)
$code=$LASTEXITCODE
$text=$output -join [Environment]::NewLine
$value=$text | ConvertFrom-Json
if($value.kind -cne 'EU5DB67AnimationCallbackMetadataProbe' -or $value.pid -ne $session.ProcessId -or
 [string]$value.creation -cne [string]$session.Creation -or $value.requested_phase -cne $Phase -or
 $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.text_payload_dereferences -ne 0 -or
 $value.mode_evaluated -ne $false -or $value.action_ready -ne $false -or
 (($code -eq 0) -ne ($value.status -ceq 'metadata_observed'))){throw 'ANIMATION_CALLBACK_PROBE_OUTPUT_IDENTITY'}
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'ANIMATION_CALLBACK_PROBE_EXIT='+$code
'ANIMATION_CALLBACK_PROBE_REPORT='+$report
