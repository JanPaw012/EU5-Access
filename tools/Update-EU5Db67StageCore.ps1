[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$expectedExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$oldExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='0217A895BEA7BD984649855BAA1688249A059CBA93BEE069FF500E75C2410F02'
$tag='DB67-stage-tester-v2-20261112'
$manifestPath=Join-Path $workspace 'build/inprocess-install.json'
$buildPath=Join-Path $workspace 'build/reports/db67-stage-build-20261112.json'
$mcpPath=Join-Path $workspace 'build/reports/mcp-db67-tests-20261112.json'
$core=Join-Path $workspace 'build/EU5AccessCoreDB67Stage.dll'
$files=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function AssertClosed {
    # Run elevated/outside the sandbox: sandbox process views are not proof of closure.
    $processes=@(Get-CimInstance Win32_Process -Filter "Name='eu5.exe'" -ErrorAction Stop)
    if($processes.Count -or (Get-Process -Name eu5 -ErrorAction SilentlyContinue)){throw 'EU5_RUNNING_CLOSE_NORMALLY'}
}
function AssertUnchanged($rows){foreach($row in $rows){if((Hash $row.Path) -cne $row.Hash){throw ('SOURCE_CHANGED '+$row.Path)}}}
AssertClosed
if((Hash (Join-Path $bin 'eu5.exe')) -cne $expectedExe){throw 'DB67_EXE_MISMATCH'}
$manifestBytes=[IO.File]::ReadAllBytes($manifestPath)
$manifest=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
$keys=@($manifest.Files.PSObject.Properties.Name)
if($manifest.Mode -cne 'Active' -or $keys.Count -ne 4 -or @($keys|Where-Object{-not $files.ContainsKey($_)}).Count -or
 $manifest.ExeHash -notin @($oldExe,$expectedExe)){throw 'UNKNOWN_OWN_INSTALLATION'}
if($manifest.ExeHash -ceq $oldExe -and $manifest.Files.Core -cne $oldCore){throw 'UNEXPECTED_C0DB_CORE'}
$oldFiles=@{}
foreach($key in $files.Keys){
 $dest=Join-Path $bin $files[$key]
 if((Get-Item -LiteralPath $dest -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'OWN_FILE_REPARSE_POINT'}
 $oldFiles[$key]=Hash $dest
 if($oldFiles[$key] -cne $manifest.Files.$key){throw ('OWN_FILE_CHANGED '+$key)}
}
$buildHash=Hash $buildPath;$build=Get-Content -LiteralPath $buildPath -Raw|ConvertFrom-Json
if($build.Kind -cne 'EU5DB67LimitedStageCoreBuild' -or $build.ExpectedExeHash -cne $expectedExe -or $build.CoreBuild -cne $tag -or
 $build.Werror -ne $true -or $build.LinkedExactAuditedIR -ne $true -or $build.OldDispatchDefinitionsAbsent -ne $true -or
 [IO.Path]::GetFullPath($build.CorePath) -cne $core -or (Hash $core) -cne $build.CoreHash -or
 (Hash $build.LinkedIR) -cne $build.LinkedIRHash -or (Hash $build.OptimizedIRAudit) -cne $build.OptimizedIRAuditHash){throw 'DB67_CORE_BUILD_PROVENANCE'}
$expectedTests=@('db67_menu_extras','db67_credits_content','db67_tester_reader','db67_tester_dispatch','db67_mode','db67_input_readiness','db67_native_preflight','db67_propagation_metadata','db67_animation_contract_growth','db67_stage_picker_point','db67_stage_reader','db67_stage_actor','db67_stage_worker')
$names=@($build.Tests.Name)
if($names.Count -ne 13 -or @($names|Sort-Object -Unique).Count -ne 13 -or @($expectedTests|Where-Object{$_ -notin $names}).Count){throw 'DB67_TEST_SET'}
$checks=0
foreach($test in $build.Tests){
 if($test.ExitCode -ne 0 -or (Hash $test.Log) -cne $test.Hash -or $test.Output -notmatch ('^PASS '+[regex]::Escape($test.Name)+' checks=(\d+)')){throw 'DB67_TEST_EVIDENCE'}
 $checks+=[int]$Matches[1]
}
if($checks -ne 69465){throw 'DB67_TEST_COUNT'}
AssertUnchanged $build.Sources
. (Join-Path $workspace 'tools/compat_20261111/Get-Db67StageSources.ps1')
$current=@(Get-Db67StageSources -Workspace $workspace)
if(($current|ConvertTo-Json -Compress) -cne ($build.Sources|ConvertTo-Json -Compress)){throw 'DB67_SOURCE_CLOSURE_CHANGED'}
$mcpHash=Hash $mcpPath;$mcp=Get-Content -LiteralPath $mcpPath -Raw|ConvertFrom-Json
if($mcp.Kind -cne 'EU5McpDB67ProfilesTests' -or $mcp.Tests -ne 28 -or $mcp.Passed -ne $true -or (Hash $mcp.Log) -cne $mcp.LogHash){throw 'DB67_MCP_TEST_EVIDENCE'}
AssertUnchanged $mcp.Sources
$result=[ordered]@{Kind='EU5DB67StageCoreUpdate';Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o');ExeHash=$expectedExe;CoreHash=$build.CoreHash;CoreBuild=$tag
 Scope=$build.Scope;Checks=$checks;McpTests=28;RuntimeConfirmed=$false;NvdaConfirmed=$false;BuildReceiptHash=$buildHash;McpReceiptHash=$mcpHash
 PreviousExeHash=$manifest.ExeHash;PreviousFiles=$oldFiles;CoreOnly=$true;GameStarted=$false;Installed=$false}
if($CheckOnly){$result.Result='CHECK_ONLY_PASS';$result|ConvertTo-Json -Depth 5;return}
$backup=Join-Path $workspace ('build/inprocess-backups/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'-db67')
[void][IO.Directory]::CreateDirectory($backup)
foreach($key in $files.Keys){$copy=Join-Path $backup $files[$key];Copy-Item -LiteralPath (Join-Path $bin $files[$key]) -Destination $copy
 if((Hash $copy) -cne $oldFiles[$key]){throw 'BACKUP_HASH_MISMATCH'}}
[IO.File]::WriteAllBytes((Join-Path $backup 'inprocess-install.json'),$manifestBytes)
AssertClosed
if((Hash (Join-Path $bin 'eu5.exe')) -cne $expectedExe -or (Hash $buildPath) -cne $buildHash -or (Hash $mcpPath) -cne $mcpHash){throw 'PRE_COPY_IDENTITY_CHANGED'}
foreach($key in $files.Keys){if((Hash (Join-Path $bin $files[$key])) -cne $oldFiles[$key]){throw 'PRE_COPY_OWN_FILE_CHANGED'}}
AssertUnchanged $build.Sources;AssertUnchanged $mcp.Sources
$destination=Join-Path $bin $files.Core
try {
 if((Hash $core) -cne $build.CoreHash){throw 'CORE_CHANGED_BEFORE_COPY'}
 Copy-Item -LiteralPath $core -Destination $destination -Force
 if((Hash $destination) -cne $build.CoreHash){throw 'CORE_COPY_HASH_MISMATCH'}
 $manifest.ExeHash=$expectedExe;$manifest.Files.Core=$build.CoreHash
 $manifest|Add-Member -NotePropertyName CoreBuild -NotePropertyValue $tag -Force
 $manifest|Add-Member -NotePropertyName Scope -NotePropertyValue $build.Scope -Force
 [IO.File]::WriteAllText($manifestPath,($manifest|ConvertTo-Json -Depth 5)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 $saved=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
 if($saved.ExeHash -cne $expectedExe -or $saved.Files.Core -cne $build.CoreHash -or $saved.CoreBuild -cne $tag){throw 'MANIFEST_WRITE_FAILED'}
 foreach($key in $files.Keys){if((Hash (Join-Path $bin $files[$key])) -cne $saved.Files.$key){throw 'FINAL_OWN_FILE_HASH_MISMATCH'}}
} catch {
 Copy-Item -LiteralPath (Join-Path $backup $files.Core) -Destination $destination -Force
 [IO.File]::WriteAllBytes($manifestPath,$manifestBytes)
 if((Hash $destination) -cne $oldFiles.Core){throw 'ROLLBACK_CORE_HASH_MISMATCH'}
 throw
}
$result.Result='CORE_INSTALLED';$result.Installed=$true;$result.Backup=$backup
$receipt=Join-Path $workspace 'build/reports/db67-stage-install-20261112.json'
[IO.File]::WriteAllText($receipt,($result|ConvertTo-Json -Depth 5)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
$result|ConvertTo-Json -Depth 5
