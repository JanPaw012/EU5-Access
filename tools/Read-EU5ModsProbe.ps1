param([Parameter(Mandatory)][uint32]$ProcessId,[Parameter(Mandatory)][uint64]$Creation)
$ErrorActionPreference='Stop'
$workspace=Split-Path -Parent $PSScriptRoot
$r=Get-Content -LiteralPath (Join-Path $workspace 'build/reports/mods-probe-build-20261113.json') -Raw|ConvertFrom-Json
if($r.Werror -ne $true -or (Get-FileHash -LiteralPath $r.Probe).Hash -cne $r.ProbeHash){throw 'PROBE_PROVENANCE'}
foreach($s in $r.Sources){if((Get-FileHash -LiteralPath $s.Path).Hash -cne $s.Hash){throw 'PROBE_SOURCE_CHANGED'}}
$output=@(& $r.Probe ([string]$ProcessId) ([string]$Creation));$code=$LASTEXITCODE;$text=$output -join [Environment]::NewLine
$value=$text|ConvertFrom-Json
if($value.kind -cne 'EU5DB67ModsMetadataRead' -or $value.pid -ne $ProcessId -or [string]$value.creation -cne [string]$Creation -or
 $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0 -or $value.text_logged -ne $false -or $value.action_ready -ne $false){throw 'PROBE_OUTPUT_IDENTITY'}
$report=Join-Path $workspace ('build/reports/mods-probe-runtime-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'.json')
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'REPORT='+$report
'EXIT='+$code
