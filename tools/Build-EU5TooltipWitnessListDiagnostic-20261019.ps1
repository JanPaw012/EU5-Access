# Own diagnostic Core/fixtures only. No game read, native game call, start or install.
# One Core Werror build with the two changed fixtures, then the real schema64 fixture.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$reportsDirectory=Join-Path $projectDirectory 'build\reports'
$baselinePath=Join-Path $reportsDirectory 'preset-separate-layers-artifact-917BECEFD01E-20261019.json'
$expectedBaselineHash='943BFAA9D7626996D1DCDFC5DC438573BDB03D1A0BD5A5C22175582932B905BB'
$expectedBaselineCore='917BECEFD01EBED9E7CFAE7FDB0A8F649835F8FCD9B0ADBC8B2C2D30E8A74B06'
$baselineArchive=Join-Path $projectDirectory 'build\EU5AccessCore.preset-separate-layers-917BECEFD01E.dll'
$buildPath=Join-Path $PSScriptRoot 'Build-EU5Tooltips.ps1'
$schemaPath=Join-Path $PSScriptRoot 'Test-EU5TooltipWitnessListSchema-20261019.ps1'
$readerPath=Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1'
$changed=@(
    'native\tooltip_natural_frame.inc','native\tooltip_natural_provider.inc','native\tooltip_access.inc',
    'tools\tooltip_natural_frame_selftest.c','tools\tooltip_natural_provider_selftest.c',
    'tools\Read-EU5TooltipEvidence.ps1'
)
function Hash([string]$path) {
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ProjectPath([string]$relative) {
    if([string]::IsNullOrWhiteSpace($relative) -or [IO.Path]::IsPathRooted($relative)){
        throw 'WITNESS_LIST_SOURCE_PATH_INVALID'
    }
    $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $relative))
    if(-not $full.StartsWith($projectDirectory+'\',[StringComparison]::OrdinalIgnoreCase)){
        throw 'WITNESS_LIST_SOURCE_PATH_OUTSIDE_PROJECT'
    }
    $full
}
function AssertBaseline {
    if((Hash $baselinePath) -cne $expectedBaselineHash){throw 'WITNESS_LIST_BASELINE_METADATA_CHANGED'}
    if((Hash $baselineArchive) -cne $expectedBaselineCore){throw 'WITNESS_LIST_BASELINE_ARCHIVE_CHANGED'}
}
AssertBaseline
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
if($baseline.CoreHash -cne $expectedBaselineCore -or
   [IO.Path]::GetFullPath([string]$baseline.Archive) -cne $baselineArchive){
    throw 'WITNESS_LIST_BASELINE_IDENTITY_MISMATCH'
}
if(-not $baseline.SourceHashesAfter -or $baseline.SourceHashesAfter.Count -lt 1){
    throw 'WITNESS_LIST_BASELINE_SOURCES_MISSING'
}
$compiledSources=@($baseline.SourceHashesAfter | Where-Object {
    [IO.Path]::GetExtension($_.File) -in @('.c','.h','.inc')
})
if($compiledSources.Count -lt 1){throw 'WITNESS_LIST_BASELINE_COMPILED_SOURCES_MISSING'}
function AssertUnchangedBaselineSources {
    foreach($entry in $compiledSources) {
        if($entry.File -in $changed){continue}
        if((Hash (ProjectPath $entry.File)) -cne $entry.Hash){
            throw ('WITNESS_LIST_UNEXPECTED_COMPILED_SOURCE_CHANGE: '+$entry.File)
        }
    }
}
function SourceHashes {
    # Freeze the entire baseline set, allowed inputs, and the exact invoked tools.
    # New unrelated diagnostic sources are not compiled by this batch.
    $relative=@($baseline.SourceHashesAfter.File)+$changed+@(
        $PSCommandPath.Substring($projectDirectory.Length+1),
        'tools\Build-EU5Tooltips.ps1','tools\Test-EU5TooltipWitnessListSchema-20261019.ps1'
    )
    @($relative | Sort-Object -Unique | ForEach-Object {
        [ordered]@{File=$_;Hash=(Hash (ProjectPath $_))}
    })
}
function CopyImmutable([string]$source,[string]$destination) {
    $sourceHash=Hash $source
    [IO.File]::Copy($source,$destination,$false)
    if((Hash $destination) -cne $sourceHash -or (Hash $source) -cne $sourceHash){
        throw 'WITNESS_LIST_IMMUTABLE_COPY_HASH_MISMATCH'
    }
    [ordered]@{Source=$source;Path=$destination;Hash=$sourceHash}
}
AssertUnchangedBaselineSources
$before=SourceHashes
AssertBaseline
$started=[DateTime]::UtcNow.ToString('o')
$checks=@('natural_frame','natural_provider')
# No ChecksOnly: exactly one current Core compilation with -Wall/-Wextra/-Werror.
& $buildPath -Checks $checks
if($LASTEXITCODE -ne 0){throw 'WITNESS_LIST_TARGETED_BUILD_FAILED'}
# Executes the fixture once. It reads the actual regex as data, never the reader.
$schemaOutput=@(& $schemaPath)
$passLines=@($schemaOutput | Where-Object {$_ -cmatch '^LIST_WITNESS_SCHEMA_PASS checks=64 accepted=[0-9]+ rejected=[0-9]+$'})
$pathLines=@($schemaOutput | Where-Object {$_ -clike 'LIST_WITNESS_SCHEMA_REPORT *'})
if($passLines.Count -ne 1 -or $pathLines.Count -ne 1){throw 'WITNESS_LIST_SCHEMA_RESULT_MISSING'}
$schemaReport=[string]$pathLines[0].Substring('LIST_WITNESS_SCHEMA_REPORT '.Length)
$schemaReport=[IO.Path]::GetFullPath($schemaReport)
if([IO.Path]::GetDirectoryName($schemaReport) -cne $reportsDirectory -or
   [IO.Path]::GetFileName($schemaReport) -cnotmatch '^tooltip-witness-list-schema-20261019-[0-9]{6}-[0-9]{7}-[a-f0-9]{32}\.json$'){
    throw 'WITNESS_LIST_SCHEMA_REPORT_PATH_INVALID'
}
$schemaReportHash=Hash $schemaReport
$schemaResult=Get-Content -LiteralPath $schemaReport -Raw | ConvertFrom-Json
if($schemaResult.Checks -ne 64 -or $schemaResult.Failures -ne 0 -or
   ($schemaResult.Accepted+$schemaResult.Rejected) -ne 64 -or
   $schemaResult.ReaderHash -cne (Hash $readerPath) -or $schemaResult.TestHash -cne (Hash $schemaPath) -or
   -not $schemaResult.SchemaFromActualReader -or $schemaResult.ReaderTopLevelExecuted -or
   $schemaResult.GameRead -or $schemaResult.GameStart -or $schemaResult.Installation -or
   $schemaResult.NativeGameCalls -or $schemaResult.Input){throw 'WITNESS_LIST_SCHEMA_METADATA_MISMATCH'}
$schemaOutput | ForEach-Object {Write-Output $_}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'WITNESS_LIST_SOURCES_CHANGED_DURING_BUILD'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $schemaReport) -cne $schemaReportHash){throw 'WITNESS_LIST_SCHEMA_REPORT_CHANGED'}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=Hash $core
if($hash -ceq $expectedBaselineCore){throw 'WITNESS_LIST_CORE_UNCHANGED_FROM_BASELINE'}
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.tooltip-witness-list-diag-'+$short+'.dll')
$archiveRecord=CopyImmutable $core $archive
if($archiveRecord.Hash -cne $hash){throw 'WITNESS_LIST_ARCHIVE_HASH_MISMATCH'}
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $reportsDirectory ('tooltip-'+$check+'-selftest-20261008.txt')
    $destination=Join-Path $reportsDirectory ('tooltip-witness-list-diag-'+$check+'-'+$short+'-20261019.txt')
    $record=CopyImmutable $original $destination
    $reports+=@{Check=$check;Source=$record.Source;Path=$record.Path;Hash=$record.Hash}
}
$schemaDestination=Join-Path $reportsDirectory ('tooltip-witness-list-diag-schema-'+$short+'-20261019.json')
$schemaRecord=CopyImmutable $schemaReport $schemaDestination
if($schemaRecord.Hash -cne $schemaReportHash){throw 'WITNESS_LIST_SCHEMA_ARCHIVE_HASH_MISMATCH'}
$reports+=@{Check='schema64';Source=$schemaRecord.Source;Path=$schemaRecord.Path;Hash=$schemaRecord.Hash}
# Check the complete freeze again after publishing immutable copies, before metadata.
$publishedSources=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($publishedSources | ConvertTo-Json -Depth 4 -Compress)){
    throw 'WITNESS_LIST_SOURCES_CHANGED_DURING_ARCHIVE'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $core) -cne $hash -or (Hash $archive) -cne $hash){throw 'WITNESS_LIST_CORE_CHANGED_DURING_ARCHIVE'}
$metadata=[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false
    SourceHashesBefore=$before;SourceHashesAfter=$publishedSources;Reports=$reports
    BaselineArtifact=$baselinePath;BaselineHash=$expectedBaselineHash;BaselineCoreHash=$expectedBaselineCore;BaselineArchive=$baselineArchive
    AllowedChangedSources=$changed;OtherCompiledBaselineSourcesUnchanged=$true;CompiledBaselineSources=$compiledSources.Count
    CoreBuildWerror=$true;CoreBuildCount=1;Checks=$checks;SchemaChecks=64;SchemaReport=$schemaReport;SchemaReportHash=$schemaReportHash
    OldBaselineSuitesRerun=$false;DiagnosticOnly=$true;GameRead=$false;GameStart=$false;Installation=$false
    NativeGameCalls=$false;Input=$false;PdbClaim=$false
}
$report=Join-Path $reportsDirectory ('tooltip-witness-list-diag-artifact-'+$short+'-20261019.json')
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($metadata | ConvertTo-Json -Depth 8))
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
'WITNESS_LIST_ARTIFACT '+$hash
'WITNESS_LIST_REPORT '+$report
