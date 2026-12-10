# One own Core Werror build and focused changed-consumer fixtures. No game/process access,
# native game call, input, launch or installation. Based on pinned BFA0.
# ChangedSources MUST be the final explicit reviewed list supplied after READY.
# There is no prepared/implicit allowlist; empty means refusal.
[CmdletBinding(PositionalBinding=$false)]
param([string[]]$ChangedSources=@())
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$reportsDirectory=Join-Path $projectDirectory 'build\reports'
$baselinePath=Join-Path $reportsDirectory 'preset-return-access-artifact-BFA09C0DB5AE-20261020.json'
$baselineArchive=Join-Path $projectDirectory 'build\EU5AccessCore.preset-return-access-BFA09C0DB5AE.dll'
$expectedBaselineHash='DB20E1A053B9490331C01EC4FF316B8BF183E92E4B853DECC94814D657C7E812'
$expectedBaselineCore='BFA09C0DB5AECD398F76A6D8401BA2794BD05CC2EC744DC616B952112473A79F'
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$testSources=@{
    natural_frame='tools\tooltip_natural_frame_selftest.c'
    natural_provider='tools\tooltip_natural_provider_selftest.c'
    transport='native\tooltip_transport_selftest.c'
    tooltip_controller='native\tooltip_controller_selftest.c'
    mode_diag='native\menu_mode_diagnostic_selftest.c'
    map_popup='native\map_popup_selftest.c'
    map_surface='native\map_read_surface_selftest.c'
    map_controller='native\map_controller_selftest.c'
    navigation='native\inprocess_navigation_selftest.c'
}
# Fixed focused consumers of this delta. Unchanged passing suites are not rerun.
$Checks=@('natural_frame','natural_provider','transport','tooltip_controller','mode_diag','map_popup','map_surface','map_controller','navigation')
$scriptInputs=@('tools\Test-EU5DiplomacyTooltipLogSchema-20261020.ps1',
    'tools\Read-EU5DiplomacyTooltipLog-20261020.ps1',
    'tools\Read-EU5DiplomacyTooltipEvidence-20261020.ps1',
    'tools\Read-EU5LobbyStabilizationEvidence-20261020.ps1')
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
AssertUnchangedBaselineSources
$before=SourceHashes
$compilerHash=Hash $compiler
AssertBaseline
$started=[DateTime]::UtcNow.ToString('o')
$runId=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$runDirectory=Join-Path $projectDirectory ('build\lobby-stabilization-'+$runId)
if([IO.Directory]::Exists($runDirectory) -or [IO.File]::Exists($runDirectory)){throw 'LOBBY_STABILIZATION_RUN_PATH_EXISTS'}
[void][IO.Directory]::CreateDirectory($runDirectory)
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$testResults=@()
$scriptResult=$null
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
Push-Location $projectDirectory
try {
    # Exactly ONE Core compilation. No proxy, diagnostic probe or old suite builder.
    & $compiler @argsBase '-shared' '-o' $core 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
    if($LASTEXITCODE -ne 0){throw 'LOBBY_STABILIZATION_CORE_BUILD_FAILED'}
    foreach($check in $Checks){
        $binary=Join-Path $runDirectory ($check+'.exe')
        & $compiler @argsBase '-Wno-unused-function' '-o' $binary $testSources[$check] '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0){throw ('LOBBY_STABILIZATION_TEST_BUILD_FAILED: '+$check)}
        $output=@(& $binary 2>&1);$exitCode=$LASTEXITCODE
        $log=Join-Path $runDirectory ($check+'.txt')
        WriteNewUtf8 $log (($output | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
        $output | ForEach-Object {Write-Output $_}
        if($exitCode -ne 0){throw ('LOBBY_STABILIZATION_TEST_FAILED: '+$check)}
        $testResults+=@{Check=$check;Source=$testSources[$check];Binary=$binary;BinaryHash=(Hash $binary);Log=$log;LogHash=(Hash $log);ExitCode=$exitCode}
    }
    foreach($script in $scriptInputs){
        $tokens=$null;$errors=$null
        [void][System.Management.Automation.Language.Parser]::ParseFile((ProjectPath $script),[ref]$tokens,[ref]$errors)
        if(@($errors).Count){throw ('LOBBY_STABILIZATION_SCRIPT_AST_FAILED: '+$script)}
    }
    $scriptOutput=@(& (ProjectPath $scriptInputs[0]) 2>&1)
    if(-not $?){throw 'LOBBY_STABILIZATION_READER_FIXTURE_FAILED'}
    $scriptLog=Join-Path $runDirectory 'tooltip_log_schema.txt'
    WriteNewUtf8 $scriptLog (($scriptOutput | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
    $scriptOutput | ForEach-Object {Write-Output $_}
    $scriptResult=[ordered]@{Check='tooltip_log_schema';Source=$scriptInputs[0];Log=$scriptLog;LogHash=(Hash $scriptLog)}
} finally {Pop-Location}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'LOBBY_STABILIZATION_SOURCES_CHANGED_DURING_BUILD'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $compiler) -cne $compilerHash){throw 'LOBBY_STABILIZATION_COMPILER_CHANGED'}
$hash=Hash $core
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
$reports=@()
foreach($result in $testResults){
    if((Hash $result.Log) -cne $result.LogHash -or (Hash $result.Binary) -cne $result.BinaryHash){
        throw 'LOBBY_STABILIZATION_TEST_OUTPUT_CHANGED'
    }
    $destination=Join-Path $reportsDirectory ('lobby-stabilization-'+$result.Check+'-'+$short+'-20261020.txt')
    $record=CopyImmutable $result.Log $destination
    $reports+=@{Check=$result.Check;Source=$result.Source;Path=$record.Path;Hash=$record.Hash;Binary=$result.Binary;BinaryHash=$result.BinaryHash;ExitCode=$result.ExitCode}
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
if((Hash $core) -cne $hash -or (Hash $archive) -cne $hash -or (Hash $compiler) -cne $compilerHash){
    throw 'LOBBY_STABILIZATION_PUBLISHED_BINARY_CHANGED'
}
$metadata=[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;CoreImageSize=$coreImageSize;Archive=$archive;Installed=$false
    SourceHashesBefore=$before;SourceHashesAfter=$publishedSources;Reports=$reports
    BaselineArtifact=$baselinePath;BaselineHash=$expectedBaselineHash;BaselineCoreHash=$expectedBaselineCore;BaselineArchive=$baselineArchive
    AllowedChangedSources=$changed;ExplicitChangedSources=$ChangedSources;CompiledInputClosure=$closure
    OtherCompiledBaselineSourcesUnchanged=$true;CompiledBaselineSources=$compiledSources.Count
    CoreBuildWerror=$true;CoreBuildCount=1;Checks=$Checks;FixtureCount=$Checks.Count;Compiler=$compiler;CompilerHash=$compilerHash
    ScriptInputs=$scriptInputs;ScriptCheck=$scriptResult
    RunDirectory=$runDirectory;FrameProviderSchemaRerun=$true;GameRead=$false;GameStart=$false;Installation=$false
    NativeGameCalls=$false;Input=$false;PdbClaim=$false
}
$report=Join-Path $reportsDirectory ('lobby-stabilization-artifact-'+$short+'-20261020.json')
WriteNewUtf8 $report ($metadata | ConvertTo-Json -Depth 8)
'LOBBY_STABILIZATION_ARTIFACT '+$hash
'LOBBY_STABILIZATION_REPORT '+$report
