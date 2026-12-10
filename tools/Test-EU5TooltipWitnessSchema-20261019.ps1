# Schema-only correction of the 9550 build check. No compile or game access.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$artifactPath=Join-Path $projectDirectory 'build\reports\tooltip-witness-map-diag-artifact-9550ED4980CE-20261019.json'
$artifact=Get-Content -LiteralPath $artifactPath -Raw | ConvertFrom-Json
foreach($entry in $artifact.SourceHashesAfter) {
    if($entry.File -eq 'tools\Build-EU5TooltipWitnessMapDiagnostic-20261019.ps1'){continue}
    if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $entry.File) -Algorithm SHA256).Hash -ne $entry.Hash){throw ('WITNESS_SCHEMA_BUILT_SOURCE_CHANGED: '+$entry.File)}
}
if((Get-FileHash -LiteralPath $artifact.Archive -Algorithm SHA256).Hash -ne $artifact.CoreHash){throw 'WITNESS_SCHEMA_ARCHIVE_CHANGED'}
$readerPath=Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1'
$reader=Get-Content -LiteralPath $readerPath -Raw
$schemaMatch=[regex]::Match($reader,'(?m)^\$schema=''([^'']+)''\r?$')
if(-not $schemaMatch.Success){throw 'WITNESS_SCHEMA_NOT_FOUND'}
$schema=$schemaMatch.Groups[1].Value
$logPath=Join-Path $projectDirectory 'build\reports\tooltip-runtime-requests-33608-134368397705827362.txt'
$oldLines=@(Get-Content -LiteralPath $logPath)
if($oldLines.Count -ne 3){throw 'WITNESS_SCHEMA_LOG_COUNT_MISMATCH'}
$checks=0
foreach($line in $oldLines) {
    if($line -cnotmatch $schema){throw 'WITNESS_SCHEMA_OLD_REFUSED'}
    ++$checks
    $extended=$line+' witness_result=7 witness_stage=5 witness_reader_reason=0 witness_pre_thread=123 witness_post_thread=123 witness_prefab=51bf6964800'
    if($extended -cnotmatch $schema){throw 'WITNESS_SCHEMA_NEW_REFUSED'}
    ++$checks
    $badCases=@(($extended+' payload=private'),($extended.Replace('witness_pre_thread=123','witness_pre_thread=name')),($extended.Replace('witness_prefab=51bf6964800','witness_prefab=private')))
    if($badCases.Count -ne 3){throw 'WITNESS_SCHEMA_INVALID_CASE_COUNT'}
    foreach($bad in $badCases) {
        if($bad -cmatch $schema){throw 'WITNESS_SCHEMA_ACCEPTED_NON_NUMERIC_METADATA'}
        ++$checks
    }
}
if($checks -ne 15){throw 'WITNESS_SCHEMA_CHECK_COUNT_MISMATCH'}
$report=Join-Path $projectDirectory 'build\reports\tooltip-witness-map-diag-schema-9550-20261019.json'
$result=[ordered]@{CompletedUtc=[DateTime]::UtcNow.ToString('o');Checks=$checks;Failures=0;
    Artifact=$artifactPath;ArtifactHash=(Get-FileHash -LiteralPath $artifactPath -Algorithm SHA256).Hash;OriginalBuildSchemaChecks=$artifact.SchemaChecks;
    CoreHash=$artifact.CoreHash;CompiledSourcesUnchanged=$true;ReaderHash=(Get-FileHash -LiteralPath $readerPath -Algorithm SHA256).Hash;
    FixtureLogHash=(Get-FileHash -LiteralPath $logPath -Algorithm SHA256).Hash;TestHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash;
    Compile=$false;GameRead=$false;Installation=$false;GameStart=$false}
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$result | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $report -Encoding utf8
'WITNESS_SCHEMA_PASS checks='+$checks
'WITNESS_SCHEMA_REPORT '+$report
