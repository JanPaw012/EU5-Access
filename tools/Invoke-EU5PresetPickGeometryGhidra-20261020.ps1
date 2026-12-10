# One bounded static research batch, only after coordinator review/approval.
# No game process, native call, input, installation or automatic analysis.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$python=(Get-Command python -CommandType Application -ErrorAction Stop).Source
$metadataReader=Join-Path $PSScriptRoot 'Read-EU5PresetPickGeometryMetadata-20261020.py'
$metadataPath=Join-Path $projectDirectory 'build\reports\preset-pick-geometry-metadata-20261020.json'
$decompiler=Join-Path $PSScriptRoot 'Eu5PresetPickGeometryDecompiler.java'
$ghidraDirectory=Join-Path $projectDirectory 'build\tools\ghidra_12.1.4_PUBLIC'
$jdkDirectory=Join-Path $projectDirectory 'build\tools\jdk-21.0.12.1+1'
$javac=Join-Path $jdkDirectory 'bin\javac.exe'
$java=Join-Path $jdkDirectory 'bin\java.exe'
$scratch=[IO.Path]::GetFullPath((Join-Path $env:TEMP 'eu5-ghidra-static'))
if(-not (Test-Path -LiteralPath (Join-Path $scratch 'EU5Static.gpr') -PathType Leaf)){
    throw 'PICK_GEOMETRY_EXISTING_TEMP_PROJECT_MISSING'
}
if($scratch.StartsWith([IO.Path]::GetFullPath($projectDirectory)+'\',[StringComparison]::OrdinalIgnoreCase)){
    throw 'PICK_GEOMETRY_BODY_REPORT_INSIDE_WORKSPACE'
}
if(Test-Path -LiteralPath $metadataPath){throw 'PICK_GEOMETRY_METADATA_REPORT_EXISTS'}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE'}
$hashes=@{}
foreach($file in @($PSCommandPath,$metadataReader,$decompiler,$python,$javac,$java)){
    $hashes[$file]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
}
$identity=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$reportDirectory=Join-Path $scratch ('preset-pick-geometry-20261020-'+$identity+'.run')
New-Item -ItemType Directory -Path $reportDirectory -ErrorAction Stop | Out-Null
& $python $metadataReader --temporary-instructions $reportDirectory
if($LASTEXITCODE -ne 0){throw 'PICK_GEOMETRY_METADATA_FAILED'}
$metadataHash=(Get-FileHash -LiteralPath $metadataPath -Algorithm SHA256).Hash
$metadata=Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json
if($metadata.kind -cne 'PresetPickGeometryStatic20261020' -or
   $metadata.exe_sha256 -cne $expectedExe -or $metadata.script_sha256 -cne $hashes[$metadataReader] -or
   $metadata.game_calls -ne 0 -or $metadata.process_reads -ne 0 -or
   $metadata.game_copy -ne 0 -or $metadata.code_export_workspace -ne 0 -or
   $metadata.point_test_slots.Count -ne 6 -or $metadata.targets.Count -lt 2 -or $metadata.targets.Count -gt 8){
    throw 'PICK_GEOMETRY_METADATA_CONTRACT_MISMATCH'
}
$knownVtables=@('631BF20','6565C10','6315CE8','630FE00','630F7E0','6566B50')
$methodRvas=@('30DBAF0','30DBC50')
foreach($slot in $metadata.point_test_slots){
    if($slot.vtable_rva -cnotin $knownVtables -or $slot.slot -cne '58' -or
       $slot.method_rva -cnotmatch '^[0-9A-F]{1,8}$') {throw 'PICK_GEOMETRY_SLOT_MISMATCH'}
    $methodRvas+=@($slot.method_rva)
}
$targets=@()
foreach($target in $metadata.targets){
    if($target.rva -cnotin $methodRvas -or $target.rva -ceq '30EA0C0' -or
       $target.name -cnotmatch '^[A-Za-z][A-Za-z0-9]{0,47}$' -or $target.refusal -or
       $target.length -cnotmatch '^[0-9A-F]{1,4}$' -or
       $target.span_source -cnotin @('PE_pdata_exact_start','bounded_linear_return_not_CFG')){
        throw 'PICK_GEOMETRY_TARGET_BOUND_REFUSED'
    }
    $length=[Convert]::ToUInt32($target.length,16)
    if($length -eq 0 -or $length -gt 4096){throw 'PICK_GEOMETRY_TARGET_SIZE_LIMIT'}
    $targets+=('{0}:{1}:{2}' -f $target.rva,$target.length,$target.name)
}
if(@($metadata.targets.rva | Select-Object -Unique).Count -ne $metadata.targets.Count -or
   '30DBAF0' -cnotin $metadata.targets.rva -or '30DBC50' -cnotin $metadata.targets.rva){
    throw 'PICK_GEOMETRY_TARGET_SET_MISMATCH'
}
foreach($file in $hashes.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
        throw 'PICK_GEOMETRY_RESEARCH_INPUT_CHANGED_BEFORE_GHIDRA'
    }
}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE_BEFORE_GHIDRA'}
$reportName='preset-pick-geometry-20261020-'+$identity+'.txt'
$report=Join-Path $reportDirectory $reportName
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath ($report+'.log'))){
    throw 'PICK_GEOMETRY_GHIDRA_REPORT_EXISTS'
}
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
    if($LASTEXITCODE -ne 0){throw 'PICK_GEOMETRY_JAVA_COMPILE_FAILED'}
    $compiledClass=Join-Path $classDirectory 'Eu5PresetPickGeometryDecompiler.class'
    $compiledHash=(Get-FileHash -LiteralPath $compiledClass -Algorithm SHA256).Hash
    foreach($file in $hashes.Keys){
        if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
            throw 'PICK_GEOMETRY_RESEARCH_INPUT_CHANGED_BEFORE_JAVA'
        }
    }
    if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE_BEFORE_JAVA'}
    & $java '-Xmx2G' '-Djava.system.class.loader=ghidra.GhidraClassLoader' '-Djava.awt.headless=true' Eu5PresetPickGeometryDecompiler $ghidraDirectory $scratch EU5Static $report @targets
    if($LASTEXITCODE -ne 0){throw 'PICK_GEOMETRY_GHIDRA_FAILED'}
    if((Get-FileHash -LiteralPath $compiledClass -Algorithm SHA256).Hash -cne $compiledHash){throw 'PICK_GEOMETRY_JAVA_CLASS_CHANGED'}
} finally {
    $env:CLASSPATH=$oldClassPath
    $env:APPDATA=$oldAppData
    $env:LOCALAPPDATA=$oldLocalAppData
}
foreach($file in $hashes.Keys){
    if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -cne $hashes[$file]){
        throw 'PICK_GEOMETRY_RESEARCH_INPUT_CHANGED_AFTER'
    }
}
if((Get-FileHash -LiteralPath $metadataPath -Algorithm SHA256).Hash -cne $metadataHash){throw 'PICK_GEOMETRY_METADATA_CHANGED'}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expectedExe){throw 'UNSUPPORTED_EXE_AFTER'}
'PICK_GEOMETRY_GHIDRA_REPORT '+$report
'PICK_GEOMETRY_INSTRUCTIONS_TEMP '+$metadata.instructions_temp
'PICK_GEOMETRY_STATIC_ONLY targets='+$targets.Count+' game_calls=0 process_reads=0 game_copy=0 bodies_workspace=0'
