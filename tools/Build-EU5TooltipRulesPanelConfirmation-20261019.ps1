# Own code/fixtures only. No game read, call, start or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$baselinePath=Join-Path $projectDirectory 'build\reports\tooltip-source-memo-artifact-AE342EF85652-20261018.json'
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$changed=@('native\map_rules_edit_controller.inc','native\map_rules_panel_controller.inc','native\map_rules_edit_controller_selftest.c','native\map_rules_panel_controller_selftest.c','native\map_rules_preset_content.inc','native\map_rules_preset_source_selftest.c')
foreach($entry in $baseline.SourceHashesAfter) {
    if($entry.File -in $changed){continue}
    if((Get-FileHash -LiteralPath (Join-Path $projectDirectory $entry.File) -Algorithm SHA256).Hash -ne $entry.Hash){throw ('PANEL_CONFIRM_UNEXPECTED_BASELINE_CHANGE: '+$entry.File)}
}
function SourceHashes {
    @(Get-ChildItem -LiteralPath @((Join-Path $projectDirectory 'native'),(Join-Path $projectDirectory 'tools')) -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} | Sort-Object FullName |
        ForEach-Object {[ordered]@{File=$_.FullName.Substring($projectDirectory.Length+1);Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
$checks=@('map_rules_panel_controller_selftest','map_rules_edit_controller_selftest','map_rules_preset_controller_selftest','map_rules_preset_source_selftest','inprocess_navigation_selftest')
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'PANEL_CONFIRM_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){throw 'PANEL_CONFIRM_SOURCES_CHANGED_DURING_BUILD'}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.tooltip-memo-panel-confirm-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'PANEL_CONFIRM_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\'+$check+'.20261014.txt')
    $destination=Join-Path $projectDirectory ('build\reports\'+$check+'.'+$short+'.20261019.txt')
    if(Test-Path -LiteralPath $destination){throw 'PANEL_CONFIRM_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false;
    SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;BaselineArtifact=$baselinePath;
    BaselineHash=(Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash;AllowedChangedSources=$changed;
    OtherBaselineSourcesUnchanged=$true;GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\tooltip-rules-panel-confirm-artifact-'+$short+'-20261019.json')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'PANEL_CONFIRM_ARTIFACT '+$hash
'PANEL_CONFIRM_REPORT '+$report
