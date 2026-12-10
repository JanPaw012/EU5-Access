# Own Core and targeted fixtures only. No game read, call, start or install.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$baselinePath=Join-Path $projectDirectory 'build\reports\tooltip-nested-boundary-artifact-08F80255AD9C-20261018.json'
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$changed=@('native\eu5access_inprocess.c','native\map_rules_controller.inc','native\inprocess_navigation_selftest.c','native\map_rules_edit_controller_selftest.c')
foreach($entry in $baseline.SourceHashesAfter) {
    if($entry.File -in $changed){continue}
    $path=Join-Path $projectDirectory $entry.File
    if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $entry.Hash){throw ('RULES_INPUT_UNEXPECTED_BASELINE_CHANGE: '+$entry.File)}
}
function SourceHashes {
    @(Get-ChildItem -LiteralPath @((Join-Path $projectDirectory 'native'),(Join-Path $projectDirectory 'tools')) -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} | Sort-Object FullName |
        ForEach-Object {[ordered]@{File=$_.FullName.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
$checks=@('map_rules_controller_selftest','map_rules_edit_controller_selftest','inprocess_navigation_selftest')
& (Join-Path $PSScriptRoot 'Build-EU5RulesReadTimingProbeV39-20261018.ps1')
if($LASTEXITCODE -ne 0){throw 'RULES_INPUT_READ_ONLY_PROBE_BUILD_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'RULES_INPUT_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'RULES_INPUT_SOURCES_CHANGED_DURING_BUILD'
}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.tooltip-boundary-rules-input-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'RULES_INPUT_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\'+$check+'.20261014.txt')
    $destination=Join-Path $projectDirectory ('build\reports\'+$check+'.'+$short+'.20261018.txt')
    if(Test-Path -LiteralPath $destination){throw 'RULES_INPUT_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;
    Archive=$archive;Installed=$false;SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;
    BaselineArtifact=$baselinePath;BaselineHash=(Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash;
    AllowedChangedSources=$changed;OtherBaselineSourcesUnchanged=$true;
    ReadOnlyProbeMetadata=(Join-Path $projectDirectory 'build\EU5AccessRulesReadTimingProbeV39-20261018.exe.build.json');
    GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\tooltip-rules-input-artifact-'+$short+'-20261018.json')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'RULES_INPUT_ARTIFACT '+$hash
'RULES_INPUT_REPORT '+$report
