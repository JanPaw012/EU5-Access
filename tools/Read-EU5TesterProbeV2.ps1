param([Parameter(Mandatory=$true)][uint32]$ProcessId,[Parameter(Mandatory=$true)][uint64]$Creation,[switch]$Adapter)
$ErrorActionPreference='Stop'
$workspace=Split-Path -Parent $PSScriptRoot
$receipt=Get-Content -LiteralPath (Join-Path $workspace 'build/reports/tester-probe-v2-build-20261112.json') -Raw | ConvertFrom-Json
if(-not $receipt.Werror -or (Get-FileHash -LiteralPath $receipt.Probe -Algorithm SHA256).Hash -cne $receipt.ProbeHash){throw 'PROBE_PROVENANCE'}
foreach($s in $receipt.Sources){if((Get-FileHash -LiteralPath $s.Path -Algorithm SHA256).Hash -cne $s.Hash){throw 'SOURCE_CHANGED'}}
$binary=$receipt.Probe
if($Adapter){
 if((Get-FileHash -LiteralPath $receipt.Adapter -Algorithm SHA256).Hash -cne $receipt.AdapterHash){throw 'ADAPTER_PROVENANCE'}
 $binary=$receipt.Adapter
}
$output=@(& $binary ([string]$ProcessId) ([string]$Creation))
$code=$LASTEXITCODE
$text=$output -join [Environment]::NewLine
$value=$text | ConvertFrom-Json
if($value.pid -ne $ProcessId -or [string]$value.creation -cne [string]$Creation -or $value.game_calls -ne 0 -or $value.private_payload_reads -ne 0){throw 'OUTPUT_IDENTITY'}
$report=Join-Path $workspace ('build/reports/tester-probe-v2-'+$(if($Adapter){'adapter-'}else{'runtime-'})+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'.json')
[IO.File]::WriteAllText($report,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$text
'PROBE_EXIT='+$code
'REPORT='+$report
