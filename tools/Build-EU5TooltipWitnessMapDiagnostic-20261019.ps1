# Own diagnostic code/fixtures only. No game read, call, start or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$baselinePath=Join-Path $projectDirectory 'build\reports\tooltip-rules-panel-confirm-artifact-7D02199CDCB0-20261019.json'
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$changed=@('native\tooltip_access.inc','native\tooltip_natural_frame.inc','native\tooltip_natural_provider.inc',
    'tools\tooltip_natural_frame_selftest.c','tools\tooltip_natural_provider_selftest.c',
    'native\map_activation.inc','native\map_controller.inc','native\map_read_surface_selftest.c','native\map_controller_selftest.c')
foreach($entry in $baseline.SourceHashesAfter) {
    if($entry.File -in $changed){continue}
    if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $entry.File) -Algorithm SHA256).Hash -ne $entry.Hash){throw ('WITNESS_MAP_UNEXPECTED_BASELINE_CHANGE: '+$entry.File)}
}
function SourceHashes {
    # Freeze the baseline production/fixture set plus this reader/builder.
    # Unrelated new diagnostic helper sources are not compiled by this batch.
    $paths=@($baseline.SourceHashesAfter.File)+$changed
    $files=@($paths | Sort-Object -Unique | ForEach-Object {Get-Item -LiteralPath (Join-Path $projectDirectory $_)})
    $files+=Get-Item -LiteralPath @($PSCommandPath,(Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1'))
    @($files | Sort-Object FullName | ForEach-Object {
        [ordered]@{File=$_.FullName.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
    })
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
# Validate the actual strict reader schema without executing its game/log reader.
$reader=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1') -Raw
$schemaMatch=[regex]::Match($reader,'(?m)^\$schema=''([^'']+)''\r?$')
if(-not $schemaMatch.Success){throw 'WITNESS_MAP_READER_SCHEMA_NOT_FOUND'}
$schema=$schemaMatch.Groups[1].Value
$oldLog=Join-Path $projectDirectory 'build\reports\tooltip-runtime-requests-33608-134368397705827362.txt'
$oldLines=@(Get-Content -LiteralPath $oldLog)
if($oldLines.Count -ne 3){throw 'WITNESS_MAP_BASELINE_LOG_COUNT_MISMATCH'}
$schemaChecks=0
foreach($line in $oldLines) {
    if($line -cnotmatch $schema){throw 'WITNESS_MAP_OLD_SCHEMA_REFUSED'}
    ++$schemaChecks
    $extended=$line+' witness_result=7 witness_stage=5 witness_reader_reason=0 witness_pre_thread=123 witness_post_thread=123 witness_prefab=51bf6964800'
    if($extended -cnotmatch $schema){throw 'WITNESS_MAP_NEW_SCHEMA_REFUSED'}
    ++$schemaChecks
    foreach($bad in @(($extended+' payload=private'),($extended.Replace('witness_pre_thread=123','witness_pre_thread=name')),($extended.Replace('witness_prefab=51bf6964800','witness_prefab=private')))) {
        if($bad -cmatch $schema){throw 'WITNESS_MAP_SCHEMA_ACCEPTED_NON_NUMERIC_METADATA'}
        ++$schemaChecks
    }
}
& (Join-Path $PSScriptRoot 'Build-EU5Tooltips.ps1') -Checks @('natural_frame','natural_provider')
if($LASTEXITCODE -ne 0){throw 'WITNESS_MAP_TOOLTIP_BUILD_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5Map.ps1') -ChecksOnly -Checks @('map_read_surface_selftest','map_controller_selftest','inprocess_navigation_selftest')
if($LASTEXITCODE -ne 0){throw 'WITNESS_MAP_MAP_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){throw 'WITNESS_MAP_SOURCES_CHANGED_DURING_BUILD'}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.tooltip-witness-map-diag-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'WITNESS_MAP_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($source in @('tooltip-natural_frame-selftest-20261008.txt','tooltip-natural_provider-selftest-20261008.txt',
    'map_read_surface_selftest.20261004.txt','map_controller_selftest.20261004.txt','inprocess_navigation_selftest.20261004.txt')) {
    $original=Join-Path $projectDirectory ('build\reports\'+$source)
    $destination=Join-Path $projectDirectory ('build\reports\'+[IO.Path]::GetFileNameWithoutExtension($source)+'.'+$short+'.20261019.txt')
    if(Test-Path -LiteralPath $destination){throw 'WITNESS_MAP_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$source;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false;
    SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;SchemaChecks=$schemaChecks;BaselineArtifact=$baselinePath;
    BaselineHash=(Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash;AllowedChangedSources=$changed;
    OtherBaselineSourcesUnchanged=$true;DiagnosticOnly=$true;GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\tooltip-witness-map-diag-artifact-'+$short+'-20261019.json')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'WITNESS_MAP_ARTIFACT '+$hash
'WITNESS_MAP_REPORT '+$report
