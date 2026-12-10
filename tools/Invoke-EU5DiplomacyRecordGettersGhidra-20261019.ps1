# Static exact-EXE getter/type-contract research only. Bodies stay in the
# existing TEMP project/report directory; no runtime, game call or game copy.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$registry=Join-Path $projectDirectory 'build\reports\diplomacy-source-record-getters-metadata-20261019.json'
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
if($metadata.exe_sha256 -cne $expectedExe -or $metadata.source -cne 'PE_pdata_and_bounded_Capstone_metadata_not_Ghidra_or_runtime' -or
   $metadata.game_calls -ne 0 -or $metadata.process_reads -ne 0 -or $metadata.code_export -ne 0){
    throw 'DIPLOMACY_GHIDRA_REGISTRY_MISMATCH'
}
$identity=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$reportDirectory=Join-Path $scratch ('diplomacy-record-getters-20261019-'+$identity+'.run')
# Reserve a fresh own output directory atomically (no Force). The common
# decompiler writes only here; no historical body report can be truncated.
New-Item -ItemType Directory -Path $reportDirectory -ErrorAction Stop | Out-Null
$reportName='diplomacy-record-getters-20261019-'+$identity+'.txt'
$report=Join-Path $reportDirectory $reportName
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath ($report+'.log'))){
    throw 'DIPLOMACY_GHIDRA_REPORT_EXISTS'
}
$targets=@(
    '13BD5F0:6D:RelationTypeRecordExtractor',
    '13BD510:6D:RelationDescRecordExtractor',
    '3B6B0C0:6D:InternationalOrganizationRecordExtractor',
    '13D7BE0:5B:RelationTypeModelDataConverter',
    '13D7C40:5B:RelationDescModelDataConverter',
    '13E6FF0:5B:InternationalOrganizationModelDataConverter',
    '9A2310:B9:InternationalOrganizationReferenceResolver'
)
& $invoke -ReportName $reportName -ReportDirectory $reportDirectory -Targets $targets
if($LASTEXITCODE -ne 0){throw 'DIPLOMACY_GHIDRA_FAILED'}
foreach($file in $hashes.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
        throw 'DIPLOMACY_GHIDRA_RESEARCH_SOURCE_CHANGED'
    }
}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE_AFTER'}
'DIPLOMACY_GHIDRA_REPORT '+$report
'DIPLOMACY_GHIDRA_STATIC_ONLY targets=7 game_calls=0 process_reads=0 game_copy=0 bodies_workspace=0'
