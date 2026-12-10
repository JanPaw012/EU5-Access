# One own Core Werror build and focused changed-consumer fixtures. No game/process access,
# native game call, input, launch or installation. Based on pinned 17D9;
# numeric diagnostic delta only; no change to action authorization.
# ChangedSources MUST be the final explicit reviewed list supplied after READY.
# There is no prepared/implicit allowlist; empty means refusal.
[CmdletBinding(PositionalBinding=$false)]
param([string[]]$ChangedSources=@(),[string]$ResumeDirectory='')
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$reportsDirectory=Join-Path $projectDirectory 'build\reports'
$baselinePath=Join-Path $reportsDirectory 'lobby-stabilization-artifact-17D98BBBBBAC-20261020.json'
$baselineArchive=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-stabilization-17D98BBBBBAC.dll'
$expectedBaselineHash='CD2CF6354BFB4F32C219874D3C3AE12B9F66CCCCDA063A8549C7D85FFE9B62C3'
$expectedBaselineCore='17D98BBBBBACF1554EBEFEEA62B5DBCABA56738C7FC166D112E3DAAE64E7B350'
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$testSources=@{
    trace='tools\tooltip_trace_selftest.c'
    rules_controller='native\map_rules_controller_selftest.c'
    rules_activation='native\map_rules_activation_selftest.c'
    rules_read_scope='native\map_rules_read_scope_selftest.c'
    natural_frame='tools\tooltip_natural_frame_selftest.c'
    natural_provider='tools\tooltip_natural_provider_selftest.c'
    natural_read='tools\tooltip_natural_read_selftest.c'
    map_boundary='tools\tooltip_map_source_boundary_selftest.c'
    map_read_boundary='native\tooltip_map_read_boundary_selftest.c'
    transport='native\tooltip_transport_selftest.c'
    retired='tools\tooltip_retired_diagnostic_selftest.c'
    navigation='native\inprocess_navigation_selftest.c'
    map_controller='native\map_controller_selftest.c'
    map_popup='native\map_popup_selftest.c'
    map_surface='native\map_read_surface_selftest.c'
    preset_controller='native\map_rules_preset_controller_selftest.c'
    preset_activation='native\map_rules_preset_activation_selftest.c'
    rules_edit_controller='native\map_rules_edit_controller_selftest.c'
}
# Fixed focused consumers of this delta. Unchanged passing suites are not rerun.
$Checks=@('natural_frame','natural_provider','natural_read','map_boundary','map_read_boundary',
    'trace','rules_controller','rules_activation','rules_read_scope','transport','retired','navigation','map_controller','map_popup','map_surface','preset_controller','preset_activation','rules_edit_controller')
$scriptInputs=@('tools\Test-EU5TooltipReadCostLogSchema-20261020.ps1',
    'tools\Read-EU5TooltipReadCostLog-20261020.ps1',
    'tools\Read-EU5TooltipReadCostEvidence-20261020.ps1',
    'tools\TooltipDetailSchema.ps1','tools\Test-EU5TooltipDetailSchema.ps1')
function Hash([string]$path) {
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ProjectPath([string]$relative) {
    if([string]::IsNullOrWhiteSpace($relative) -or [IO.Path]::IsPathRooted($relative)){
        throw 'LOBBY_STABILIZATION_SOURCE_PATH_INVALID'
    }
    $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $relative))
    if(-not $full.StartsWith($projectDirectory+'\',[StringComparison]::OrdinalIgnoreCase)){
        throw 'LOBBY_STABILIZATION_SOURCE_PATH_OUTSIDE_PROJECT'
    }
    $full
}
function SourceRelative([string]$relative) {
    $full=ProjectPath $relative
    $name=$full.Substring($projectDirectory.Length+1)
    if($name -notmatch '^(native|tools)\\' -or [IO.Path]::GetExtension($name) -notin @('.c','.h','.inc')){
        throw 'LOBBY_STABILIZATION_ALLOWLIST_SOURCE_INVALID'
    }
    if(-not [IO.File]::Exists($full)){throw ('LOBBY_STABILIZATION_SOURCE_MISSING: '+$name)}
    $name
}
function AssertBaseline {
    if((Hash $baselinePath) -cne $expectedBaselineHash){throw 'LOBBY_STABILIZATION_BASELINE_METADATA_CHANGED'}
    if((Hash $baselineArchive) -cne $expectedBaselineCore){throw 'LOBBY_STABILIZATION_BASELINE_ARCHIVE_CHANGED'}
}
AssertBaseline
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
if($baseline.CoreHash -cne $expectedBaselineCore -or
   [IO.Path]::GetFullPath([string]$baseline.Archive) -cne $baselineArchive){
    throw 'LOBBY_STABILIZATION_BASELINE_IDENTITY_MISMATCH'
}
$compiledSources=@($baseline.SourceHashesAfter | Where-Object {
    [IO.Path]::GetExtension($_.File) -in @('.c','.h','.inc')
})
if(-not $compiledSources.Count){throw 'LOBBY_STABILIZATION_BASELINE_SOURCES_MISSING'}
if(-not $ChangedSources.Count){throw 'LOBBY_STABILIZATION_EXPLICIT_CHANGED_SOURCES_REQUIRED_AFTER_READY'}
if(-not $Checks.Count -or @($Checks | Sort-Object -Unique).Count -ne $Checks.Count){
    throw 'LOBBY_STABILIZATION_CHECKS_EMPTY_OR_DUPLICATE'
}
$changed=@($ChangedSources | ForEach-Object {SourceRelative $_} | Sort-Object -Unique)
foreach($check in $Checks){
    if(-not $testSources.ContainsKey($check)){throw 'LOBBY_STABILIZATION_UNKNOWN_CHECK'}
    [void](SourceRelative $testSources[$check])
}
function AssertUnchangedBaselineSources {
    foreach($entry in $compiledSources){
        if($entry.File -in $changed){continue}
        if((Hash (ProjectPath $entry.File)) -cne $entry.Hash){
            throw ('LOBBY_STABILIZATION_UNEXPECTED_BASELINE_SOURCE_CHANGE: '+$entry.File)
        }
    }
}
# Resolve quoted project includes from actual Core/selected fixture roots.
# An unlisted NEW compiled input is refused; unrelated new diagnostic files
# are frozen as data below, but do not become an implicit compiler allowlist.
function QuotedClosure([string[]]$entries) {
    $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $queue=[Collections.Generic.Queue[string]]::new()
    foreach($entry in $entries){$queue.Enqueue((SourceRelative $entry))}
    while($queue.Count){
        $relative=$queue.Dequeue();if(-not $seen.Add($relative)){continue}
        $full=ProjectPath $relative
        $text=[IO.File]::ReadAllText($full)
        foreach($include in [regex]::Matches($text,'(?m)^\s*#\s*include\s+"([^"\r\n]+)"')){
            $child=[IO.Path]::GetFullPath((Join-Path ([IO.Path]::GetDirectoryName($full)) $include.Groups[1].Value))
            if(-not $child.StartsWith($projectDirectory+'\',[StringComparison]::OrdinalIgnoreCase)){
                throw 'LOBBY_STABILIZATION_QUOTED_INCLUDE_OUTSIDE_PROJECT'
            }
            $queue.Enqueue((SourceRelative $child.Substring($projectDirectory.Length+1)))
        }
    }
    @($seen | Sort-Object)
}
$entrySources=@('native\eu5access_inprocess.c')+@($Checks | ForEach-Object {$testSources[$_]})
$closure=QuotedClosure $entrySources
$baselineNames=@($compiledSources.File)
foreach($relative in $closure){
    if($relative -notin $baselineNames -and $relative -notin $changed){
        throw ('LOBBY_STABILIZATION_UNLISTED_NEW_COMPILED_SOURCE: '+$relative)
    }
}
function SourceHashes {
    # Includes every baseline C/H/INC and the complete CURRENT set, including
    # new files/includes. Set equality also catches additions/removals mid-build.
    $current=@(Get-ChildItem -LiteralPath @((Join-Path $projectDirectory 'native'),(Join-Path $projectDirectory 'tools')) -Recurse -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} |
        ForEach-Object {$_.FullName.Substring($projectDirectory.Length+1)})
    $paths=@($compiledSources.File)+$current+$changed+$closure+$scriptInputs+@($PSCommandPath.Substring($projectDirectory.Length+1))
    @($paths | Sort-Object -Unique | ForEach-Object {[ordered]@{File=$_;Hash=(Hash (ProjectPath $_))}})
}
function WriteNewUtf8([string]$path,[string]$text) {
    $bytes=[Text.UTF8Encoding]::new($false).GetBytes($text)
    $stream=[IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
}
function CopyImmutable([string]$source,[string]$destination) {
    $expected=Hash $source
    [IO.File]::Copy($source,$destination,$false)
    if((Hash $source) -cne $expected -or (Hash $destination) -cne $expected){
        throw 'LOBBY_STABILIZATION_IMMUTABLE_COPY_HASH_MISMATCH'
    }
    [ordered]@{Source=$source;Path=$destination;Hash=$expected}
}
# Checkpoints are local build receipts, not published artifacts. Every stage
# owns its quoted include closure; a fixture-only edit cannot invalidate Core.
# Resume never executes an old binary: it copies verified results into a new
# run. Failed/missing receipts are rebuilt, while malformed receipts refuse.
function JsonEqual($left,$right) {
    ($left | ConvertTo-Json -Depth 10 -Compress) -ceq ($right | ConvertTo-Json -Depth 10 -Compress)
}
function UnitInputs([string[]]$roots,[switch]$Scripts) {
    $paths=if($Scripts){@($roots | Sort-Object -Unique)}else{@(QuotedClosure $roots)}
    @($paths | ForEach-Object {[ordered]@{File=$_;Hash=(Hash (ProjectPath $_))}})
}
function AssertUnitInputs($expected,[string[]]$roots,[switch]$Scripts) {
    if(-not (JsonEqual $expected @(UnitInputs $roots -Scripts:$Scripts)) -or
       (Hash $compiler) -cne $compilerHash -or (Hash $PSCommandPath) -cne $builderHash){
        throw 'LOBBY_STABILIZATION_STAGE_INPUTS_CHANGED'
    }
}
function CheckpointFile([string]$directory,[string]$leaf) {
    if([IO.Path]::GetFileName($leaf) -cne $leaf -or $leaf -notmatch '^[a-z_]+\.(dll|exe|txt|compile\.txt|compile\.checkpoint\.json|test\.checkpoint\.json)$'){
        throw 'LOBBY_STABILIZATION_CHECKPOINT_PATH_INVALID'
    }
    $path=Join-Path $directory $leaf
    if([IO.File]::Exists($path) -and ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw 'LOBBY_STABILIZATION_CHECKPOINT_REPARSE_POINT'
    }
    $path
}
function ReadCheckpoint([string]$name,[string]$kind,$inputs,[string[]]$recipe,[string]$requiredBinaryHash='') {
    if(-not $resumePath){return $null}
    $path=CheckpointFile $resumePath ($name+'.'+$kind+'.checkpoint.json')
    if(-not [IO.File]::Exists($path)){return $null}
    $receipt=Get-Content -LiteralPath $path -Raw | ConvertFrom-Json
    if($receipt.Schema -ne 1 -or $receipt.Kind -cne $kind -or $receipt.Name -cne $name -or
       $receipt.ExitCode -ne 0 -or $receipt.BuilderHash -cne $builderHash -or
       $receipt.CompilerHash -cne $compilerHash -or $receipt.Compiler -cne $compiler -or
       -not (JsonEqual @($receipt.InputsBefore) @($receipt.InputsAfter))){
        throw ('LOBBY_STABILIZATION_CHECKPOINT_INVALID: '+$name+'/'+$kind)
    }
    if(-not (JsonEqual @($receipt.InputsBefore) @($inputs)) -or -not (JsonEqual @($receipt.Recipe) @($recipe))){return $null}
    $expectedBinary=if($name -eq 'core'){'core.dll'}elseif($name -eq 'tooltip_log_schema'){''}else{$name+'.exe'}
    $expectedLog=if($kind -eq 'compile'){$name+'.compile.txt'}else{$name+'.txt'}
    if($receipt.BinaryFile -cne $expectedBinary -or $receipt.LogFile -cne $expectedLog -or
       $receipt.LogHash -notmatch '^[A-F0-9]{64}$' -or
       (Hash (CheckpointFile $resumePath $expectedLog)) -cne $receipt.LogHash){
        throw ('LOBBY_STABILIZATION_CHECKPOINT_OUTPUT_INVALID: '+$name+'/'+$kind)
    }
    if($expectedBinary){
        if($receipt.BinaryHash -notmatch '^[A-F0-9]{64}$' -or
           (Hash (CheckpointFile $resumePath $expectedBinary)) -cne $receipt.BinaryHash){
            throw ('LOBBY_STABILIZATION_CHECKPOINT_BINARY_INVALID: '+$name+'/'+$kind)
        }
        if($requiredBinaryHash -and $requiredBinaryHash -cne $receipt.BinaryHash){return $null}
    }elseif($receipt.BinaryHash){throw 'LOBBY_STABILIZATION_SCRIPT_CHECKPOINT_BINARY_UNEXPECTED'}
    $receipt
}
function SaveCheckpoint([string]$name,[string]$kind,$beforeInputs,$afterInputs,[string[]]$recipe,
                        [string]$binary,[string]$log,[bool]$reused) {
    if(-not (JsonEqual @($beforeInputs) @($afterInputs))){throw 'LOBBY_STABILIZATION_CHECKPOINT_INPUTS_DIFFER'}
    $receipt=[ordered]@{
        Schema=1;Kind=$kind;Name=$name;CompletedUtc=[DateTime]::UtcNow.ToString('o');ExitCode=0
        BuilderHash=$builderHash;Compiler=$compiler;CompilerHash=$compilerHash;Recipe=@($recipe)
        InputsBefore=@($beforeInputs);InputsAfter=@($afterInputs)
        BinaryFile=$(if($binary){[IO.Path]::GetFileName($binary)}else{''})
        BinaryHash=$(if($binary){Hash $binary}else{''});LogFile=[IO.Path]::GetFileName($log);LogHash=(Hash $log)
        Reused=$reused;ResumeDirectory=$(if($reused){$resumePath}else{''})
    }
    WriteNewUtf8 (CheckpointFile $runDirectory ($name+'.'+$kind+'.checkpoint.json')) ($receipt | ConvertTo-Json -Depth 10)
    $receipt
}
function CompileUnit([string]$name,[string]$source,[switch]$Shared) {
    $inputs=@(UnitInputs @($source));AssertUnitInputs $inputs @($source)
    $leaf=if($Shared){'core.dll'}else{$name+'.exe'}
    $binary=CheckpointFile $runDirectory $leaf
    $log=CheckpointFile $runDirectory ($name+'.compile.txt')
    $extra=if($Shared){@('-shared')}else{@('-Wno-unused-function')}
    $recipe=@($argsBase)+$extra+@('-o','{BINARY}',$source,'-lkernel32','-ladvapi32','-luser32')
    $prior=ReadCheckpoint $name 'compile' $inputs $recipe
    if($prior){
        $null=CopyImmutable (CheckpointFile $resumePath $prior.BinaryFile) $binary
        $null=CopyImmutable (CheckpointFile $resumePath $prior.LogFile) $log
        if((Hash $binary) -cne $prior.BinaryHash -or (Hash $log) -cne $prior.LogHash){
            throw 'LOBBY_STABILIZATION_REUSED_COMPILE_OUTPUT_CHANGED'
        }
        Write-Host ('LOBBY_STABILIZATION_REUSE_COMPILE '+$name)
    }else{
        $arguments=@($argsBase)+$extra+@('-o',$binary,$source,'-lkernel32','-ladvapi32','-luser32')
        $output=@(& $compiler @arguments 2>&1);$code=$LASTEXITCODE
        WriteNewUtf8 $log (($output | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
        $output | ForEach-Object {Write-Host ([string]$_)}
        AssertUnitInputs $inputs @($source)
        if($code -ne 0){throw ('LOBBY_STABILIZATION_COMPILE_FAILED: '+$name)}
    }
    AssertUnitInputs $inputs @($source)
    $afterInputs=@(UnitInputs @($source))
    $receipt=SaveCheckpoint $name 'compile' $inputs $afterInputs $recipe $binary $log ([bool]$prior)
    [ordered]@{Binary=$binary;BinaryHash=$receipt.BinaryHash;Reused=[bool]$prior;Inputs=$inputs}
}
function TestUnit([string]$name,[string]$source,$compiled) {
    $inputs=@(UnitInputs @($source));AssertUnitInputs $inputs @($source)
    if(-not (JsonEqual $inputs $compiled.Inputs) -or (Hash $compiled.Binary) -cne $compiled.BinaryHash){throw 'LOBBY_STABILIZATION_TEST_COMPILE_CHANGED'}
    $log=CheckpointFile $runDirectory ($name+'.txt');$recipe=@('{BINARY}')
    $prior=ReadCheckpoint $name 'test' $inputs $recipe $compiled.BinaryHash
    if($prior){
        $null=CopyImmutable (CheckpointFile $resumePath $prior.LogFile) $log
        if((Hash $log) -cne $prior.LogHash){throw 'LOBBY_STABILIZATION_REUSED_TEST_OUTPUT_CHANGED'}
        Write-Host ('LOBBY_STABILIZATION_REUSE_TEST '+$name)
    }else{
        $output=@(& $compiled.Binary 2>&1);$code=$LASTEXITCODE
        WriteNewUtf8 $log (($output | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
        $output | ForEach-Object {Write-Host ([string]$_)}
        AssertUnitInputs $inputs @($source)
        if($code -ne 0){throw ('LOBBY_STABILIZATION_TEST_FAILED: '+$name)}
    }
    AssertUnitInputs $inputs @($source)
    if((Hash $compiled.Binary) -cne $compiled.BinaryHash){throw 'LOBBY_STABILIZATION_TEST_BINARY_CHANGED'}
    $receipt=SaveCheckpoint $name 'test' $inputs @(UnitInputs @($source)) $recipe $compiled.Binary $log ([bool]$prior)
    [ordered]@{Check=$name;Source=$source;Binary=$compiled.Binary;BinaryHash=$receipt.BinaryHash;Log=$log;LogHash=$receipt.LogHash;ExitCode=0;CompileReused=$compiled.Reused;TestReused=[bool]$prior}
}
AssertUnchangedBaselineSources
$before=SourceHashes
$compilerHash=Hash $compiler
$builderHash=Hash $PSCommandPath
$resumePath=''
if($ResumeDirectory){
    $resumePath=[IO.Path]::GetFullPath($ResumeDirectory)
    $buildRoot=Join-Path $projectDirectory 'build'
    if([IO.Path]::GetDirectoryName($resumePath) -cne $buildRoot -or
       [IO.Path]::GetFileName($resumePath) -notmatch '^lobby-stabilization-[0-9]{6}-[0-9]{7}-[a-f0-9]{32}$' -or
       -not [IO.Directory]::Exists($resumePath) -or
       ((Get-Item -LiteralPath $resumePath).Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw 'LOBBY_STABILIZATION_RESUME_DIRECTORY_INVALID'
    }
    $resumeManifestPath=Join-Path $resumePath 'checkpoint-run.json'
    if(-not [IO.File]::Exists($resumeManifestPath) -or
       ((Get-Item -LiteralPath $resumeManifestPath).Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw 'LOBBY_STABILIZATION_RESUME_NO_CHECKPOINT_MANIFEST'
    }
    $resumeManifest=Get-Content -LiteralPath $resumeManifestPath -Raw | ConvertFrom-Json
    if($resumeManifest.Schema -ne 1 -or $resumeManifest.Kind -cne 'TooltipReadCostCheckpoints' -or
       $resumeManifest.RunDirectory -cne $resumePath -or $resumeManifest.ProjectDirectory -cne $projectDirectory -or
       $resumeManifest.BuilderHash -cne $builderHash -or $resumeManifest.Compiler -cne $compiler -or
       $resumeManifest.CompilerHash -cne $compilerHash -or $resumeManifest.BaselineHash -cne $expectedBaselineHash -or
       $resumeManifest.BaselineCoreHash -cne $expectedBaselineCore){
        throw 'LOBBY_STABILIZATION_RESUME_MANIFEST_MISMATCH'
    }
}
AssertBaseline
$started=[DateTime]::UtcNow.ToString('o')
$runId=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$runDirectory=Join-Path $projectDirectory ('build\lobby-stabilization-'+$runId)
if([IO.Directory]::Exists($runDirectory) -or [IO.File]::Exists($runDirectory)){throw 'LOBBY_STABILIZATION_RUN_PATH_EXISTS'}
[void][IO.Directory]::CreateDirectory($runDirectory)
$runManifest=[ordered]@{Schema=1;Kind='TooltipReadCostCheckpoints';RunDirectory=$runDirectory;ProjectDirectory=$projectDirectory
    BuilderHash=$builderHash;Compiler=$compiler;CompilerHash=$compilerHash;BaselineHash=$expectedBaselineHash
    BaselineCoreHash=$expectedBaselineCore;StartedUtc=$started;ResumeDirectory=$resumePath}
WriteNewUtf8 (Join-Path $runDirectory 'checkpoint-run.json') ($runManifest | ConvertTo-Json -Depth 4)
Write-Output ('LOBBY_STABILIZATION_RUN_DIRECTORY '+$runDirectory)
$core=CheckpointFile $runDirectory 'core.dll'
$coreResult=$null
$testResults=@()
$scriptResult=$null
$failures=@()
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
Push-Location $projectDirectory
try {
    # Core has a separate closure and receipt. A prior failed test run can
    # supply its exact binary even when only that fixture has since changed.
    try{$coreResult=CompileUnit 'core' 'native\eu5access_inprocess.c' -Shared}
    catch{$failures+=@{Check='core';Error=$_.Exception.Message};Write-Warning ('LOBBY_STABILIZATION_FAILED core: '+$_.Exception.Message)}
    foreach($check in $Checks){
        try{
            $compiled=CompileUnit $check $testSources[$check]
            $testResults+=TestUnit $check $testSources[$check] $compiled
        }catch{
            $failures+=@{Check=$check;Error=$_.Exception.Message}
            Write-Warning ('LOBBY_STABILIZATION_FAILED '+$check+': '+$_.Exception.Message)
        }
    }
    try{
        $scriptBefore=@(UnitInputs $scriptInputs -Scripts)
        AssertUnitInputs $scriptBefore $scriptInputs -Scripts
        $scriptRecipe=@('PowerShellASTAndFixture',$PSVersionTable.PSVersion.ToString(),
            (Hash (Join-Path $PSHOME 'pwsh.exe')))+$scriptInputs
        $prior=ReadCheckpoint 'tooltip_log_schema' 'test' $scriptBefore $scriptRecipe
        $scriptLog=CheckpointFile $runDirectory 'tooltip_log_schema.txt'
        if($prior){
            $null=CopyImmutable (CheckpointFile $resumePath $prior.LogFile) $scriptLog
            if((Hash $scriptLog) -cne $prior.LogHash){throw 'LOBBY_STABILIZATION_REUSED_SCHEMA_OUTPUT_CHANGED'}
            Write-Host 'LOBBY_STABILIZATION_REUSE_TEST tooltip_log_schema'
        }else{
            foreach($script in $scriptInputs){
                $tokens=$null;$errors=$null
                [void][System.Management.Automation.Language.Parser]::ParseFile((ProjectPath $script),[ref]$tokens,[ref]$errors)
                if(@($errors).Count){throw ('LOBBY_STABILIZATION_SCRIPT_AST_FAILED: '+$script)}
            }
            $scriptOutput=@();$scriptError=$null
            try{$scriptOutput=@(& (ProjectPath $scriptInputs[0]) 2>&1)}catch{$scriptError=$_; $scriptOutput+=@([string]$_)}
            WriteNewUtf8 $scriptLog (($scriptOutput | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
            $scriptOutput | ForEach-Object {Write-Host ([string]$_)}
            AssertUnitInputs $scriptBefore $scriptInputs -Scripts
            if($scriptError){throw $scriptError}
            if(-not @($scriptOutput | Where-Object {[string]$_ -cmatch '^TOOLTIP_READ_COST_SCHEMA_PASS checks=\d+ '}).Count){
                throw 'LOBBY_STABILIZATION_READER_FIXTURE_FAILED'
            }
        }
        AssertUnitInputs $scriptBefore $scriptInputs -Scripts
        $receipt=SaveCheckpoint 'tooltip_log_schema' 'test' $scriptBefore @(UnitInputs $scriptInputs -Scripts) $scriptRecipe '' $scriptLog ([bool]$prior)
        $scriptResult=[ordered]@{Check='tooltip_log_schema';Source=$scriptInputs[0];Log=$scriptLog;LogHash=$receipt.LogHash;TestReused=[bool]$prior}
    }catch{
        $failures+=@{Check='tooltip_log_schema';Error=$_.Exception.Message}
        Write-Warning ('LOBBY_STABILIZATION_FAILED tooltip_log_schema: '+$_.Exception.Message)
    }
} finally {Pop-Location}
$runSummary=[ordered]@{CompletedUtc=[DateTime]::UtcNow.ToString('o');RunDirectory=$runDirectory;ResumeDirectory=$resumePath
    Core=$coreResult;Tests=$testResults;Script=$scriptResult;Failures=$failures;Published=$false}
WriteNewUtf8 (Join-Path $runDirectory 'checkpoint-summary.json') ($runSummary | ConvertTo-Json -Depth 10)
if($failures.Count){throw ('LOBBY_STABILIZATION_FAILED_NO_PUBLICATION count='+$failures.Count+'; checkpoints='+$runDirectory)}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'LOBBY_STABILIZATION_SOURCES_CHANGED_DURING_BUILD'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $compiler) -cne $compilerHash -or (Hash $PSCommandPath) -cne $builderHash){throw 'LOBBY_STABILIZATION_COMPILER_OR_BUILDER_CHANGED'}
$hash=Hash $core
if($hash -cne $coreResult.BinaryHash){throw 'LOBBY_STABILIZATION_CORE_RECEIPT_CHANGED'}
$coreBytes=[IO.File]::ReadAllBytes($core)
$corePe=[BitConverter]::ToInt32($coreBytes,0x3C)
if($corePe -lt 0 -or $corePe -gt $coreBytes.Length-84 -or
   [BitConverter]::ToUInt32($coreBytes,$corePe) -ne 0x4550 -or
   [BitConverter]::ToUInt16($coreBytes,$corePe+24) -ne 0x20B){throw 'LOBBY_STABILIZATION_CORE_PE_INVALID'}
$coreImageSize=[BitConverter]::ToUInt32($coreBytes,$corePe+80)
if(-not $coreImageSize){throw 'LOBBY_STABILIZATION_CORE_IMAGE_SIZE_INVALID'}
$coreBytes=$null
if($hash -ceq $expectedBaselineCore){throw 'LOBBY_STABILIZATION_CORE_UNCHANGED_FROM_BASELINE'}
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.lobby-stabilization-'+$short+'.dll')
$archiveRecord=CopyImmutable $core $archive
if($archiveRecord.Hash -cne $hash){throw 'LOBBY_STABILIZATION_ARCHIVE_HASH_MISMATCH'}
# Keep the conventional own build output only after every required check
# passed. The immutable run and archive remain the source of this receipt.
$ordinaryCore=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
[IO.File]::Copy($core,$ordinaryCore,$true)
if((Hash $ordinaryCore) -cne $hash){throw 'LOBBY_STABILIZATION_CORE_OUTPUT_HASH_MISMATCH'}
$reports=@()
foreach($result in $testResults){
    if((Hash $result.Log) -cne $result.LogHash -or (Hash $result.Binary) -cne $result.BinaryHash){
        throw 'LOBBY_STABILIZATION_TEST_OUTPUT_CHANGED'
    }
    $destination=Join-Path $reportsDirectory ('lobby-stabilization-'+$result.Check+'-'+$short+'-20261020.txt')
    $record=CopyImmutable $result.Log $destination
    $reports+=@{Check=$result.Check;Source=$result.Source;Path=$record.Path;Hash=$record.Hash;Binary=$result.Binary;BinaryHash=$result.BinaryHash;ExitCode=$result.ExitCode;CompileReused=$result.CompileReused;TestReused=$result.TestReused}
}
if((Hash $scriptResult.Log) -cne $scriptResult.LogHash){throw 'LOBBY_STABILIZATION_READER_OUTPUT_CHANGED'}
$scriptDestination=Join-Path $reportsDirectory ('lobby-stabilization-tooltip_log_schema-'+$short+'-20261020.txt')
$scriptRecord=CopyImmutable $scriptResult.Log $scriptDestination
$scriptResult['Path']=$scriptRecord.Path
$scriptResult['Hash']=$scriptRecord.Hash
$publishedSources=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($publishedSources | ConvertTo-Json -Depth 4 -Compress)){
    throw 'LOBBY_STABILIZATION_SOURCES_CHANGED_DURING_ARCHIVE'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $core) -cne $hash -or (Hash $ordinaryCore) -cne $hash -or (Hash $archive) -cne $hash -or (Hash $compiler) -cne $compilerHash){
    throw 'LOBBY_STABILIZATION_PUBLISHED_BINARY_CHANGED'
}
$metadata=[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;CoreImageSize=$coreImageSize;Archive=$archive;Installed=$false
    SourceHashesBefore=$before;SourceHashesAfter=$publishedSources;Reports=$reports
    BaselineArtifact=$baselinePath;BaselineHash=$expectedBaselineHash;BaselineCoreHash=$expectedBaselineCore;BaselineArchive=$baselineArchive
    AllowedChangedSources=$changed;ExplicitChangedSources=$ChangedSources;CompiledInputClosure=$closure
    OtherCompiledBaselineSourcesUnchanged=$true;CompiledBaselineSources=$compiledSources.Count
    CoreBuildWerror=$true;CoreBuildCount=$(if($coreResult.Reused){0}else{1});CoreBuildReused=$coreResult.Reused
    Checks=$Checks;FixtureCount=$Checks.Count;Compiler=$compiler;CompilerHash=$compilerHash;BuilderHash=$builderHash
    ScriptInputs=$scriptInputs;ScriptCheck=$scriptResult
    RunDirectory=$runDirectory;ResumeDirectory=$resumePath;CheckpointSchema=1
    FrameProviderSchemaRerun=(-not $scriptResult.TestReused);RetirementSchemaRerun=(-not $scriptResult.TestReused);ReadCostSchemaRerun=(-not $scriptResult.TestReused);GameRead=$false;GameStart=$false;Installation=$false
    NativeGameCalls=$false;Input=$false;PdbClaim=$false
}
$report=Join-Path $reportsDirectory ('lobby-stabilization-artifact-'+$short+'-20261020.json')
WriteNewUtf8 $report ($metadata | ConvertTo-Json -Depth 8)
'LOBBY_STABILIZATION_ARTIFACT '+$hash
'LOBBY_STABILIZATION_REPORT '+$report

