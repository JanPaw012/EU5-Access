# Resume ONLY the two exact-pdata targets from immutable metadata. The unknown
# DBAB20 method is observed as a <=64-byte diagnostic prefix, NEVER decompiled.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$python=(Get-Command python -CommandType Application -ErrorAction Stop).Source
$metadataPath=Join-Path $projectDirectory 'build\reports\preset-pick-geometry-metadata-20261020.json'
$expectedMetadata='BCD3F66C78B80D52487BBFD1F995623E90C9109C3080567BA35AE676EBBA84BB'
$prefixReader=Join-Path $PSScriptRoot 'Read-EU5PresetPointTestPrefix-20261020.py'
$prefixReport=Join-Path $projectDirectory 'build\reports\preset-point-test-prefix-20261020.json'
$originalReader=Join-Path $PSScriptRoot 'Read-EU5PresetPickGeometryMetadata-20261020.py'
$originalRunner=Join-Path $PSScriptRoot 'Invoke-EU5PresetPickGeometryGhidra-20261020.ps1'
$decompiler=Join-Path $PSScriptRoot 'Eu5PresetPickGeometryDecompiler.java'
$ghidraDirectory=Join-Path $projectDirectory 'build\tools\ghidra_12.1.4_PUBLIC'
$jdkDirectory=Join-Path $projectDirectory 'build\tools\jdk-21.0.12.1+1'
$javac=Join-Path $jdkDirectory 'bin\javac.exe'
$java=Join-Path $jdkDirectory 'bin\java.exe'
$scratch=[IO.Path]::GetFullPath((Join-Path $env:TEMP 'eu5-ghidra-static'))
if(-not (Test-Path -LiteralPath (Join-Path $scratch 'EU5Static.gpr') -PathType Leaf)){
    throw 'PICK_ANCHORS_EXISTING_TEMP_PROJECT_MISSING'
}
if($scratch.StartsWith([IO.Path]::GetFullPath($projectDirectory)+'\',[StringComparison]::OrdinalIgnoreCase)){
    throw 'PICK_ANCHORS_BODY_REPORT_INSIDE_WORKSPACE'
}
if(Test-Path -LiteralPath $prefixReport){throw 'PICK_ANCHORS_PREFIX_REPORT_EXISTS'}
$required=@{}
$required[$exe]=$expectedExe
$required[$metadataPath]=$expectedMetadata
$required[$originalReader]='16EE79E955E3CC012F6BCC27B30E2E2034BBB6CDD65329E26987281DB44CB056'
$required[$originalRunner]='ACF2E596F2DC34C43DDFB62102F97FD8A61EABB658EB7C02A2F1BA75BBF263A0'
$required[$decompiler]='38279981AAF4300A34C58A00EFFC38459E07D706A41FFCD39A333C9AADE9EDB4'
foreach($file in $required.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $required[$file]){throw 'PICK_ANCHORS_FROZEN_INPUT_MISMATCH'}
}
$hashes=@{}
foreach($file in @($PSCommandPath,$prefixReader,$python,$javac,$java)+@($required.Keys)){
    $hashes[$file]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
}
$metadata=Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json
if($metadata.kind -cne 'PresetPickGeometryStatic20261020' -or $metadata.exe_sha256 -cne $expectedExe){
    throw 'PICK_ANCHORS_METADATA_PROFILE'
}
foreach($expected in @(@('30DBAF0','158'),@('30DBC50','160'))){
    $entry=@($metadata.targets | Where-Object rva -CEQ $expected[0])
    if($entry.Count -ne 1 -or $entry[0].length -cne $expected[1] -or
       $entry[0].span_source -cne 'PE_pdata_exact_start' -or $entry[0].refusal){
        throw 'PICK_ANCHORS_EXACT_PDATA_MISMATCH'
    }
}
$targets=@('30DBAF0:158:PositionOriginAdjustment','30DBC50:160:PositionAnchorAdjustment')
$identity=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$reportDirectory=Join-Path $scratch ('preset-pick-geometry-20261020-anchors-'+$identity+'.run')
New-Item -ItemType Directory -Path $reportDirectory -ErrorAction Stop | Out-Null
& $python $prefixReader --temporary-output $reportDirectory
if($LASTEXITCODE -ne 0){throw 'PICK_ANCHORS_PREFIX_FAILED'}
$prefixHash=(Get-FileHash -LiteralPath $prefixReport -Algorithm SHA256).Hash
$prefix=Get-Content -LiteralPath $prefixReport -Raw | ConvertFrom-Json
if($prefix.exe_sha256 -cne $expectedExe -or $prefix.existing_metadata_sha256 -cne $expectedMetadata -or
   $prefix.function_bounds_proof -ne 0 -or $prefix.decompilation_permission -ne 0 -or
   $prefix.region_rva -ne 14396192 -or $prefix.region_bytes -ne 64 -or
   $prefix.game_calls -ne 0 -or $prefix.process_reads -ne 0 -or $prefix.code_export_workspace -ne 0){
    throw 'PICK_ANCHORS_PREFIX_CONTRACT_MISMATCH'
}
$reportName='preset-pick-geometry-20261020-anchors-'+$identity+'.txt'
$report=Join-Path $reportDirectory $reportName
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath ($report+'.log'))){throw 'PICK_ANCHORS_REPORT_EXISTS'}
$classDirectory=Join-Path $reportDirectory 'own-classes'
New-Item -ItemType Directory -Path $classDirectory -ErrorAction Stop | Out-Null
$oldClassPath=$env:CLASSPATH
$oldAppData=$env:APPDATA
$oldLocalAppData=$env:LOCALAPPDATA
try {
    $env:CLASSPATH=$classDirectory+';'+((Get-ChildItem -LiteralPath (Join-Path $ghidraDirectory 'Ghidra') -Recurse -Filter '*.jar').FullName -join ';')
    $env:APPDATA=Join-Path $projectDirectory 'build\tools\ghidra-user\roaming'
    $env:LOCALAPPDATA=Join-Path $projectDirectory 'build\tools\ghidra-user\local'
    & $javac -proc:none -d $classDirectory $decompiler
    if($LASTEXITCODE -ne 0){throw 'PICK_ANCHORS_JAVA_COMPILE_FAILED'}
    $compiledClass=Join-Path $classDirectory 'Eu5PresetPickGeometryDecompiler.class'
    $compiledHash=(Get-FileHash -LiteralPath $compiledClass -Algorithm SHA256).Hash
    foreach($file in $hashes.Keys){
        if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
            throw 'PICK_ANCHORS_INPUT_CHANGED_BEFORE_JAVA'
        }
    }
    & $java '-Xmx2G' '-Djava.system.class.loader=ghidra.GhidraClassLoader' '-Djava.awt.headless=true' Eu5PresetPickGeometryDecompiler $ghidraDirectory $scratch EU5Static $report @targets
    if($LASTEXITCODE -ne 0){throw 'PICK_ANCHORS_GHIDRA_FAILED'}
    if((Get-FileHash -LiteralPath $compiledClass -Algorithm SHA256).Hash -cne $compiledHash){throw 'PICK_ANCHORS_CLASS_CHANGED'}
} finally {
    $env:CLASSPATH=$oldClassPath
    $env:APPDATA=$oldAppData
    $env:LOCALAPPDATA=$oldLocalAppData
}
foreach($file in $hashes.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){throw 'PICK_ANCHORS_INPUT_CHANGED_AFTER'}
}
if((Get-FileHash -LiteralPath $prefixReport -Algorithm SHA256).Hash -cne $prefixHash){throw 'PICK_ANCHORS_PREFIX_CHANGED'}
'PICK_ANCHORS_GHIDRA_REPORT '+$report
'PICK_ANCHORS_UNKNOWN_POINT_TEST rva=DBAB20 decompiled=0 function_bounds_proof=0 prefix_only=1'
'PICK_ANCHORS_STATIC_ONLY targets=2 game_calls=0 process_reads=0 game_copy=0 bodies_workspace=0'
