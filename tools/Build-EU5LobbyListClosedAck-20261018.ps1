# Own Core and targeted fixtures only. No EU5, installation or memory probe.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$checks=@('map_list_close_selftest','map_list_close_source_selftest',
    'map_country_flat_ui_selftest','map_country_ui_selftest',
    'map_controller_selftest','map_workspace_selftest','inprocess_navigation_selftest')
function SourceHashes {
    @(Get-ChildItem -LiteralPath (Join-Path $projectDirectory 'native') -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} | Sort-Object Name |
        ForEach-Object {[ordered]@{File=$_.Name;Hash=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
}
$before=SourceHashes
$started=[DateTime]::UtcNow.ToString('o')
& (Join-Path $PSScriptRoot 'Build-EU5Map.ps1') -Checks $checks
if($LASTEXITCODE -ne 0){throw 'LIST_CLOSED_ACK_TARGETED_BUILD_FAILED'}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -ne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'LIST_CLOSED_ACK_SOURCES_CHANGED_DURING_BUILD'
}
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$hash=(Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.list-closed-ack-'+$short+'.dll')
if(Test-Path -LiteralPath $archive){throw 'LIST_CLOSED_ACK_ARTIFACT_EXISTS'}
Copy-Item -LiteralPath $core -Destination $archive
$reports=@()
foreach($check in $checks) {
    $original=Join-Path $projectDirectory ('build\reports\'+$check+'.20261004.txt')
    $destination=Join-Path $projectDirectory ('build\reports\'+$check+'.'+$short+'.20261018.txt')
    if(Test-Path -LiteralPath $destination){throw 'LIST_CLOSED_ACK_REPORT_EXISTS'}
    Copy-Item -LiteralPath $original -Destination $destination
    $reports+=@{Check=$check;Path=$destination;Hash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash}
}
$metadata=[ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;
    Archive=$archive;Installed=$false;SourceHashesBefore=$before;SourceHashesAfter=$after;Reports=$reports;
    GameStart=$false;Installation=$false;NativeGameCalls=$false;PdbClaim=$false}
$report=Join-Path $projectDirectory ('build\reports\list-closed-ack-artifact-'+$short+'-20261018.json')
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
$metadata | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $report -Encoding utf8
'LIST_CLOSED_ACK_ARTIFACT '+$hash
'LIST_CLOSED_ACK_REPORT '+$report
