[CmdletBinding(PositionalBinding=$false)]param([ValidateSet('menu','credits-open','credits-closed')][string]$Phase='menu')
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$sessionPath=Join-Path $workspace 'build/reports/compat-read-start-20261111-65.json'
if((Get-FileHash -LiteralPath $sessionPath).Hash -cne '2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'){throw 'PICKER_SESSION_CHANGED'}
$session=Get-Content -LiteralPath $sessionPath -Raw|ConvertFrom-Json
$receipt=Get-Content -LiteralPath (Join-Path $workspace 'build/reports/compat-picker-probe-v2-build-20261111.json') -Raw|ConvertFrom-Json
if($receipt.Kind -cne 'EU5DB67PickerProbeBuild' -or $receipt.Werror -ne $true -or $receipt.Tests.Count -ne 2 -or
 $session.ExeHash -cne 'DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33' -or $session.GameStartRequests -ne 1 -or
 (Get-FileHash -LiteralPath $receipt.ProbePath).Hash -cne $receipt.ProbeHash){throw 'PICKER_PROVENANCE'}
foreach($source in $receipt.Sources){if((Get-FileHash -LiteralPath $source.Path).Hash -cne $source.Hash){throw 'PICKER_SOURCE_CHANGED'}}
foreach($test in $receipt.Tests){if($test.ExitCode -ne 0 -or (Get-FileHash -LiteralPath $test.Log).Hash -cne $test.LogHash){throw 'PICKER_FIXTURE_CHANGED'}}
$report=Join-Path $workspace ('build/reports/compat-picker-probe-v2-runtime-20261111-'+$Phase+'-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'.json')
$output=@(& $receipt.ProbePath ([string]$session.ProcessId) ([string]$session.Creation) $Phase);$code=$LASTEXITCODE;$text=$output -join [Environment]::NewLine
$value=$text|ConvertFrom-Json
if($value.kind -cne 'EU5DB67PickerGraphProbe' -or $value.pid -ne $session.ProcessId -or [string]$value.creation -cne [string]$session.Creation -or
 $value.requested_phase -cne $Phase -or $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.text_payload_dereferences -ne 0 -or
 $value.action_ready -ne $false -or $value.native_hit_proven -ne $false -or (($code -eq 0) -ne ($value.status -ceq 'graph_observed'))){throw 'PICKER_OUTPUT_IDENTITY'}
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'PICKER_PROBE_REPORT='+$report
'PICKER_PROBE_EXIT='+$code
