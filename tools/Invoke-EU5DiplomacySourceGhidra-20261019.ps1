# Static exact-EXE getter/type-contract research only. Bodies stay in the
# existing TEMP project/report directory; no runtime, game call or game copy.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$registry=Join-Path $projectDirectory 'build\reports\diplomacy-source-targets-20261019.json'
$invoke=Join-Path $PSScriptRoot 'Invoke-EU5TargetGhidra.ps1'
$decompiler=Join-Path $PSScriptRoot 'Eu5TargetDecompiler.java'
$scratch=[IO.Path]::GetFullPath((Join-Path $env:TEMP 'eu5-ghidra-static'))
if(-not (Test-Path -LiteralPath (Join-Path $scratch 'EU5Static.gpr') -PathType Leaf)){
    throw 'DIPLOMACY_GHIDRA_EXISTING_TEMP_PROJECT_MISSING'
}
if($scratch.StartsWith([IO.Path]::GetFullPath($projectDirectory)+'\',[StringComparison]::OrdinalIgnoreCase)){
    throw 'DIPLOMACY_GHIDRA_BODY_REPORT_INSIDE_WORKSPACE'
}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE'}
$hashes=@{}
foreach($file in @($PSCommandPath,$registry,$invoke,$decompiler)){
    $hashes[$file]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
}
$metadata=Get-Content -LiteralPath $registry -Raw | ConvertFrom-Json
if($metadata.exe_sha256 -cne $expectedExe -or $metadata.profile -cne 'diplomacy-source' -or
   $metadata.game_calls -ne 0 -or $metadata.process_reads -ne 0 -or $metadata.code_export -ne 0){
    throw 'DIPLOMACY_GHIDRA_REGISTRY_MISMATCH'
}
$reportName='diplomacy-source-getters-types-20261019-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')+'.txt'
$report=Join-Path $scratch $reportName
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath ($report+'.log'))){
    throw 'DIPLOMACY_GHIDRA_REPORT_EXISTS'
}
$targets=@(
    'E305F0:D3:GameLobbyDiplomaticRelationsWrapper',
    'E30890:15:GameLobbyMemberOrganizationsWrapper',
    '13B9DF0:D0:RelationTypeGetRelationsWrapper',
    '39283C0:DB:CountryInternationalOrganizationsWrapper',
    '3891AD0:5C:CountryInternationalOrganizationsGetter',
    '13BF1B0:1DE:RegisterRelationTypeItem',
    '13BF5A0:1DE:RegisterRelationDescItem',
    '3B74F20:1DE:RegisterInternationalOrganization',
    'E4BC60:1DE:RegisterGameLobby',
    '31427D0:369:ResolveWidgetDataContexts'
)
& $invoke -ReportName $reportName -ReportDirectory $scratch -Targets $targets
if($LASTEXITCODE -ne 0){throw 'DIPLOMACY_GHIDRA_FAILED'}
foreach($file in $hashes.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
        throw 'DIPLOMACY_GHIDRA_RESEARCH_SOURCE_CHANGED'
    }
}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE_AFTER'}
'DIPLOMACY_GHIDRA_REPORT '+$report
'DIPLOMACY_GHIDRA_STATIC_ONLY targets=10 game_calls=0 process_reads=0 game_copy=0 bodies_workspace=0'
