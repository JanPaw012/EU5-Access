# Finish only the changed pure text parser, the corrected panel fixture and
# the read-only helper. Previously passed action/UI/transport checks are not
# replayed. No game start, game calls, install or external-process read.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
function NativeSourceHashes {
    @(Get-ChildItem -LiteralPath (Join-Path $projectDirectory 'native') -File | Sort-Object Name | ForEach-Object {
        [pscustomobject]@{Path=('native/'+$_.Name);Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
    })
}
$sourceBefore=NativeSourceHashes
$started=[DateTime]::UtcNow
& (Join-Path $PSScriptRoot 'Build-EU5Tooltips.ps1') -Checks @('document')
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_FINAL_DOCUMENT_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -ChecksOnly -Checks @('map_rules_panel_controller_selftest')
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_FINAL_PANEL_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5CountryHeaderMetadataProbe-20261018.ps1')
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_FINAL_HEADER_FAILED'}
$sourceAfter=NativeSourceHashes
if(($sourceBefore | ConvertTo-Json -Compress) -ne ($sourceAfter | ConvertTo-Json -Compress)){
    throw 'LOBBY_LIST_EXIT_FINAL_SOURCE_CHANGED'
}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$coreHash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$coreHash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.lobby-list-exit-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'LOBBY_LIST_EXIT_FINAL_ARCHIVE_ALREADY_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive -ErrorAction Stop
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $coreHash){throw 'LOBBY_LIST_EXIT_FINAL_ARCHIVE_MISMATCH'}
$reports=@(
    'map_list_close_selftest.20261004.txt','map_action_routing_selftest.20261004.txt',
    'map_read_surface_selftest.20261004.txt','map_country_ui_selftest.20261004.txt',
    'map_country_flat_ui_selftest.20261004.txt','map_workspace_selftest.20261004.txt',
    'map_controller_selftest.20261004.txt','inprocess_navigation_selftest.20261004.txt',
    'tester_activation_selftest.20261004.txt','map_country_public_text_selftest.20261004.txt',
    'map_country_panel_selftest.20261004.txt','map_rules_edit_controller_selftest.20261014.txt',
    'map_rules_panel_controller_selftest.20261014.txt','tooltip-document-selftest-20261008.txt'
)
$savedReports=@(foreach($name in $reports){
    $from=Join-Path $projectDirectory ('build\reports\'+$name)
    $to=Join-Path $projectDirectory ('build\reports\'+$name+'.'+$short)
    if(Test-Path -LiteralPath $to){throw 'LOBBY_LIST_EXIT_FINAL_REPORT_ALREADY_EXISTS'}
    Copy-Item -LiteralPath $from -Destination $to -ErrorAction Stop
    [pscustomobject]@{Path=('build/reports/'+$name+'.'+$short);Hash=(Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash}
})
$artifact=[ordered]@{
    Stage='lobby-list-exit-and-header-20261018'
    StartedUtc=$started.ToString('o');CompletedUtc=[DateTime]::UtcNow.ToString('o')
    CoreHash=$coreHash;CorePath=$archive;PairedPdb=$null
    ExeContract='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
    SourceHashes=$sourceAfter;Reports=$savedReports
    Scope='Previously passed targeted action/UI/transport scopes plus final document parser and corrected panel fixture; no game/native/NVDA validation.'
    Installed=$false
}
$artifactPath=Join-Path $projectDirectory ('build\reports\lobby-list-exit-artifact-'+$short+'-20261018.json')
if(Test-Path -LiteralPath $artifactPath){throw 'LOBBY_LIST_EXIT_FINAL_ARTIFACT_ALREADY_EXISTS'}
$artifact | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $artifactPath -Encoding utf8
'LOBBY_LIST_EXIT_FINAL_OK hash='+$coreHash+' artifact='+$artifactPath+'; no game start or installation; paired_pdb=0'
