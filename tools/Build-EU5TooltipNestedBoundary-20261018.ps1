# Own code/fixtures only. No EU5 start, installation, RPM or game operation.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$checks=@('map_read_boundary','map_source_boundary','engine','transport','map_layer','navigation')
function SourceHashes {
    @(Get-ChildItem -LiteralPath @((Join-Path $projectDirectory 'native'),(Join-Path $projectDirectory 'tools')) -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} | Sort-Object FullName |
        ForEach-Object {[ordered]@{File=$_.FullName.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
# Schema only: historical numeric log plus the six optional numeric fields;
# no process or installed log is read and no new tooltip text is accepted.
$reader=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1') -Raw
$match=[regex]::Match($reader,'(?m)^\$schema=''([^\r\n]+)''\r?$')
if(-not $match.Success){throw 'TOOLTIP_BOUNDARY_SCHEMA_NOT_FOUND'}
$schema=[regex]::new($match.Groups[1].Value,[Text.RegularExpressions.RegexOptions]::CultureInvariant,[TimeSpan]::FromSeconds(2))
$oldLog=Join-Path $projectDirectory 'build\reports\tooltip-runtime-requests-41724-134368291466873127.txt'
$schemaChecks=0
foreach($line in Get-Content -LiteralPath $oldLog) {
    if(-not $schema.IsMatch($line)){throw 'TOOLTIP_BOUNDARY_OLD_SCHEMA_REJECTED'}
    ++$schemaChecks
    $newLine=$line+' boundary_calls=5 boundary_us=100 boundary_max_us=30 factory_calls=1 factory_us=20 factory_max_us=20'
    if(-not $schema.IsMatch($newLine)){throw 'TOOLTIP_BOUNDARY_NEW_SCHEMA_REJECTED'}
    ++$schemaChecks
    if($schema.IsMatch($newLine+' title=forbidden')){throw 'TOOLTIP_BOUNDARY_SCHEMA_ACCEPTS_PAYLOAD'}
    ++$schemaChecks
}
$schemaReport=Join-Path $projectDirectory 'build\reports\tooltip-boundary-schema-selftest-20261018.txt'
('TOOLTIP_BOUNDARY_SCHEMA '+$schemaChecks+' PASS; own numeric archived lines only') | Set-Content -LiteralPath $schemaReport -Encoding utf8
Get-Content -LiteralPath $schemaReport
& (Join-Path $PSScriptRoot 'Build-EU5Tooltips.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'TOOLTIP_NESTED_BOUNDARY_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'TOOLTIP_NESTED_BOUNDARY_SOURCES_CHANGED_DURING_BUILD'
}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.nested-boundary-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'TOOLTIP_NESTED_BOUNDARY_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\tooltip-'+$check+'-selftest-20261008.txt')
    $destination=Join-Path $projectDirectory ('build\reports\tooltip-'+$check+'-selftest-'+$short+'-20261018.txt')
    if(Test-Path -LiteralPath $destination){throw 'TOOLTIP_NESTED_BOUNDARY_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$reports+=@{Check='numeric_schema';Path=$schemaReport;Hash=(Get-FileHash -LiteralPath $schemaReport -Algorithm SHA256).Hash}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;
    Archive=$archive;Installed=$false;SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;
    GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\tooltip-nested-boundary-artifact-'+$short+'-20261018.json')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'TOOLTIP_NESTED_BOUNDARY_ARTIFACT '+$hash
'TOOLTIP_NESTED_BOUNDARY_REPORT '+$report
