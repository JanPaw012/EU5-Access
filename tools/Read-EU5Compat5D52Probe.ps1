[CmdletBinding()]param([ValidateSet('menu','credits-open','credits-closed')][string]$Phase='menu')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$session=Get-Content -LiteralPath (Join-Path $root 'build/reports/compat-5d52-start-20261202-01.json') -Raw|ConvertFrom-Json
$build=Get-Content -LiteralPath (Join-Path $root 'build/reports/compat-5d52-probe-build-20261202.json') -Raw|ConvertFrom-Json
if($session.Kind -cne 'EU55D52ReadOnlyTrialStart' -or $session.ExeHash -cne $expected -or $session.GameStartRequests -ne 1 -or
   $build.Kind -cne 'EU55D52MetadataProbeBuild' -or $build.ExpectedExeHash -cne $expected -or $build.Werror -ne $true -or
   (Get-FileHash -LiteralPath $build.Probe).Hash -cne $build.ProbeHash){throw 'READ_PROVENANCE'}
foreach($source in $build.Sources){if((Get-FileHash -LiteralPath $source.Path).Hash -cne $source.Hash){throw 'SOURCE_CHANGED'}}
$output=@(& $build.Probe ([string]$session.ProcessId) ([string]$session.Creation) $Phase)
$exitCode=$LASTEXITCODE
$json=$output -join [Environment]::NewLine
$value=$json|ConvertFrom-Json
if($value.kind -cne 'EU55D52MetadataProbe' -or $value.pid -ne $session.ProcessId -or
   [string]$value.creation -cne [string]$session.Creation -or $value.requested_phase -cne $Phase -or
   $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.text_payload_dereferences -ne 0){throw 'READ_OUTPUT_IDENTITY'}
$report=Join-Path $root ('build/reports/compat-5d52-runtime-'+$Phase+'-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'.json')
[IO.File]::WriteAllText($report,$json+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$result=[ordered]@{Report=$report;Result=$value.status;Reason=$value.reason;ExitCode=$exitCode;Roots=$value.root_count
 Roles=@($value.menu|Where-Object present|ForEach-Object{$_.id});CreditsView=$value.credits_view
 CreditsDocument=$value.credits_document;BackPresent=$value.back.present;ToolDialogs=$value.tool_dialogs}
$result|ConvertTo-Json -Depth 4
if($exitCode){exit $exitCode}
