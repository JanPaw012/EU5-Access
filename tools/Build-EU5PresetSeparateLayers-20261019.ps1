# Own Core and two necessary source/actor checks only. No game access or install.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$baselinePath=Join-Path $projectDirectory 'build\reports\preset-keyboard-surface-artifact-91C925237B4D-20261019.json'
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
if($baseline.CoreHash -ne '91C925237B4D63D908F0D44C0CD78B7693A6166D8084EC2A7C7503BA47D9FE25'){throw 'PRESET_LAYERS_BASELINE_MISMATCH'}
$changed=@('native\map_rules_preset_source.inc','native\map_rules_preset_source_selftest.c')
$compiledSources=@($baseline.SourceHashesAfter | Where-Object {[IO.Path]::GetExtension($_.File) -in @('.c','.h','.inc')})
foreach($entry in $compiledSources) {
    if($entry.File -in $changed){continue}
    if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $entry.File) -Algorithm SHA256).Hash -ne $entry.Hash){throw ('PRESET_LAYERS_UNEXPECTED_SOURCE_CHANGE: '+$entry.File)}
}
function SourceHashes {
    $files=@($compiledSources.File)+$changed
    $paths=@($files | Sort-Object -Unique | ForEach-Object {Join-Path $projectDirectory $_})+
        @($PSCommandPath,(Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1'))
    @($paths | Sort-Object | ForEach-Object {[ordered]@{File=$_.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$baselineHash=(Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash
$started=[DateTime]::UtcNow.ToString('o')
$checks=@('map_rules_preset_source_selftest','map_rules_preset_activation_selftest')
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'PRESET_LAYERS_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress) -or
   (Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash -ne $baselineHash){throw 'PRESET_LAYERS_SOURCES_CHANGED_DURING_BUILD'}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.preset-separate-layers-'+$short+'.dll')
[IO.File]::Copy($core,$archive,$false)
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $hash){throw 'PRESET_LAYERS_ARCHIVE_MISMATCH'}
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\'+$check+'.20261014.txt')
    $destination=Join-Path $projectDirectory ('build\reports\'+$check+'.'+$short+'.20261019.txt')
    [IO.File]::Copy($original,$destination,$false)
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false
    SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;BaselineArtifact=$baselinePath;BaselineHash=$baselineHash
    AllowedChangedSources=$changed;OtherCompiledBaselineSourcesUnchanged=$true;NativeActorUnchanged=$true
    Hover110IsAuthority=$false;LayersMustBeEqual=$false;GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false
}
$report=Join-Path $projectDirectory ('build\reports\preset-separate-layers-artifact-'+$short+'-20261019.json')
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($metadata | ConvertTo-Json -Depth 7))
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
'PRESET_LAYERS_ARTIFACT '+$hash
'PRESET_LAYERS_REPORT '+$report
