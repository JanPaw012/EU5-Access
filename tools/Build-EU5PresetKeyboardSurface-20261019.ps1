# Own code and two source/actor fixtures. No game access, start or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$baselinePath=Join-Path $projectDirectory 'build\reports\preset-nonmodal-source-artifact-1737CB3815C2-20261019.json'
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$changed=@('native\map_rules_preset_source.inc','native\map_rules_preset_source_selftest.c')
$compiledSources=@($baseline.SourceHashesAfter | Where-Object {[IO.Path]::GetExtension($_.File) -in @('.c','.h','.inc')})
foreach($entry in $compiledSources) {
    if($entry.File -in $changed){continue}
    if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $entry.File) -Algorithm SHA256).Hash -ne $entry.Hash){throw ('PRESET_SURFACE_UNEXPECTED_SOURCE_CHANGE: '+$entry.File)}
}
function SourceHashes {
    $files=@($compiledSources.File)+$changed
    $paths=@($files | Sort-Object -Unique | ForEach-Object {Join-Path $projectDirectory $_})+
        @($PSCommandPath,(Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1'))
    @($paths | Sort-Object | ForEach-Object {[ordered]@{File=$_.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
$checks=@('map_rules_preset_source_selftest','map_rules_preset_activation_selftest')
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'PRESET_SURFACE_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){throw 'PRESET_SURFACE_SOURCES_CHANGED_DURING_BUILD'}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.tooltip-preset-keyboard-surface-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'PRESET_SURFACE_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\'+$check+'.20261014.txt')
    $destination=Join-Path $projectDirectory ('build\reports\'+$check+'.'+$short+'.20261019.txt')
    if(Test-Path -LiteralPath $destination){throw 'PRESET_SURFACE_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false;
    SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;BaselineArtifact=$baselinePath;
    BaselineHash=(Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash;AllowedChangedSources=$changed;
    OtherCompiledBaselineSourcesUnchanged=$true;NativeActorUnchanged=$true;Hover110IsAuthority=$false;GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\preset-keyboard-surface-artifact-'+$short+'-20261019.json')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'PRESET_SURFACE_ARTIFACT '+$hash
'PRESET_SURFACE_REPORT '+$report
