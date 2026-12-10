[CmdletBinding()]param([Parameter(Mandatory)][ValidateSet('credits-open','returned-menu')][string]$Phase)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$session=Get-Content -LiteralPath (Join-Path $root 'build/reports/compat-5d52-start-20261202-01.json') -Raw|ConvertFrom-Json
$baseline=Join-Path $root 'build/compat-5d52-reader/20261202-192453-2167003.json'
$receipt=Get-Content -LiteralPath $baseline -Raw|ConvertFrom-Json
$binary=Join-Path ([IO.Path]::ChangeExtension($baseline,$null)) 'reader.exe'
if((Get-FileHash -LiteralPath $binary).Hash -cne $receipt.ProbeHash -or $session.ExeHash -cne $receipt.ExpectedExe){throw 'READ_PROVENANCE'}
foreach($source in $receipt.Sources){if((Get-FileHash -LiteralPath $source.Path).Hash -cne $source.Hash){throw 'SOURCE_CHANGED'}}
$report=Join-Path $root ('build/reports/compat-5d52-reader-'+$Phase+'-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'.json')
$json=(& $binary ([string]$session.ProcessId) ([string]$session.Creation)) -join [Environment]::NewLine
$code=$LASTEXITCODE
$result=$json|ConvertFrom-Json
if($result.kind -cne 'EU55D52FrontendReaderProbe' -or $result.pid -ne $session.ProcessId -or
   [string]$result.creation -cne [string]$session.Creation -or $result.game_calls -ne 0 -or
   $result.private_payload_reads -ne 0 -or $result.text_logged -ne $false -or $result.action_ready -ne $false){throw 'READ_SCOPE'}
[IO.File]::WriteAllText($report,$json+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
'REPORT='+$report
$json
if($code){exit $code}
