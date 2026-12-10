# Own Core + explicitly selected fixtures only. No game read/call/input/start/install.
# ExtraSources is the final reviewed Diplomacy/integration allowlist, supplied
# AFTER production READY. Empty means refusal, not permission to guess it.
[CmdletBinding(PositionalBinding=$false)]
param(
    [string[]]$ExtraSources=@(),
    [ValidateSet('preset_read','preset_controller','preset_source','engine','diplomacy',
        'country_panel','workspace','country_panel_scope','map_source_boundary','map_read_boundary','navigation')]
    [string[]]$Checks=@('preset_read','preset_controller','preset_source','engine','diplomacy',
        'country_panel','workspace','map_source_boundary','map_read_boundary','navigation')
)
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$reportsDirectory=Join-Path $projectDirectory 'build\reports'
$baselinePath=Join-Path $reportsDirectory 'tooltip-witness-list-diag-artifact-096985099AF7-20261019.json'
$baselineArchive=Join-Path $projectDirectory 'build\EU5AccessCore.tooltip-witness-list-diag-096985099AF7.dll'
$expectedBaselineHash='6D2864BE5E1611188C8FB1C571D03998137E551C53E05675D94ED7A3B3594F6C'
$expectedBaselineCore='096985099AF76E73F94E40ED687BE9FD09112F1CA78AF20E36A027D671BCFB8A'
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$testSources=@{
    preset_read='native\map_rules_preset_read_selftest.c'
    preset_controller='native\map_rules_preset_controller_selftest.c'
    preset_source='native\map_rules_preset_source_selftest.c'
    engine='tools\tooltip_engine_selftest.c'
    diplomacy='native\map_country_diplomacy_selftest.c'
    country_panel='native\map_country_panel_selftest.c'
    workspace='native\map_workspace_selftest.c'
    country_panel_scope='native\map_country_panel_scope_selftest.c'
    map_source_boundary='tools\tooltip_map_source_boundary_selftest.c'
    map_read_boundary='native\tooltip_map_read_boundary_selftest.c'
    navigation='native\inprocess_navigation_selftest.c'
}
# Already frozen Presets reader/controller + ROOT nonbutton engine delta.
# Additional changed/new production and fixture files have NO implicit allowance.
$preparedSources=@(
    'native\map_rules_preset_navigation.inc','native\map_rules_preset_read.inc',
    'native\map_rules_preset_read_selftest.c','native\map_rules_preset_controller.inc',
    'native\map_rules_preset_controller_selftest.c','native\map_rules_preset_source_selftest.c',
    'native\tooltip_engine.inc','tools\tooltip_engine_selftest.c'
)
function Hash([string]$path) {
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ProjectPath([string]$relative) {
    if([string]::IsNullOrWhiteSpace($relative) -or [IO.Path]::IsPathRooted($relative)){
        throw 'PRESET_DIPLOMACY_SOURCE_PATH_INVALID'
    }
    $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $relative))
    if(-not $full.StartsWith($projectDirectory+'\',[StringComparison]::OrdinalIgnoreCase)){
        throw 'PRESET_DIPLOMACY_SOURCE_PATH_OUTSIDE_PROJECT'
    }
    $full
}
function SourceRelative([string]$relative) {
    $full=ProjectPath $relative
    $name=$full.Substring($projectDirectory.Length+1)
    if($name -notmatch '^(native|tools)\\' -or [IO.Path]::GetExtension($name) -notin @('.c','.h','.inc')){
        throw 'PRESET_DIPLOMACY_ALLOWLIST_SOURCE_INVALID'
    }
    if(-not [IO.File]::Exists($full)){throw ('PRESET_DIPLOMACY_SOURCE_MISSING: '+$name)}
    $name
}
function AssertBaseline {
    if((Hash $baselinePath) -cne $expectedBaselineHash){throw 'PRESET_DIPLOMACY_BASELINE_METADATA_CHANGED'}
    if((Hash $baselineArchive) -cne $expectedBaselineCore){throw 'PRESET_DIPLOMACY_BASELINE_ARCHIVE_CHANGED'}
}
AssertBaseline
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
if($baseline.CoreHash -cne $expectedBaselineCore -or
   [IO.Path]::GetFullPath([string]$baseline.Archive) -cne $baselineArchive){
    throw 'PRESET_DIPLOMACY_BASELINE_IDENTITY_MISMATCH'
}
$compiledSources=@($baseline.SourceHashesAfter | Where-Object {
    [IO.Path]::GetExtension($_.File) -in @('.c','.h','.inc')
})
if(-not $compiledSources.Count){throw 'PRESET_DIPLOMACY_BASELINE_SOURCES_MISSING'}
if(-not $ExtraSources.Count){throw 'PRESET_DIPLOMACY_FINAL_EXTRA_SOURCES_REQUIRED_AFTER_READY'}
if(-not $Checks.Count -or @($Checks | Sort-Object -Unique).Count -ne $Checks.Count){
    throw 'PRESET_DIPLOMACY_CHECKS_EMPTY_OR_DUPLICATE'
}
$changed=@(@($preparedSources)+@($ExtraSources) | ForEach-Object {SourceRelative $_} | Sort-Object -Unique)
foreach($check in $Checks){
    if(-not $testSources.ContainsKey($check)){throw 'PRESET_DIPLOMACY_UNKNOWN_CHECK'}
    [void](SourceRelative $testSources[$check])
}
function AssertUnchangedBaselineSources {
    foreach($entry in $compiledSources){
        if($entry.File -in $changed){continue}
        if((Hash (ProjectPath $entry.File)) -cne $entry.Hash){
            throw ('PRESET_DIPLOMACY_UNEXPECTED_BASELINE_SOURCE_CHANGE: '+$entry.File)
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
                throw 'PRESET_DIPLOMACY_QUOTED_INCLUDE_OUTSIDE_PROJECT'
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
        throw ('PRESET_DIPLOMACY_UNLISTED_NEW_COMPILED_SOURCE: '+$relative)
    }
}
function SourceHashes {
    # Includes every baseline C/H/INC and the complete CURRENT set, including
    # new files/includes. Set equality also catches additions/removals mid-build.
    $current=@(Get-ChildItem -LiteralPath @((Join-Path $projectDirectory 'native'),(Join-Path $projectDirectory 'tools')) -Recurse -File |
        Where-Object {$_.Extension -in @('.c','.h','.inc')} |
        ForEach-Object {$_.FullName.Substring($projectDirectory.Length+1)})
    $paths=@($compiledSources.File)+$current+$changed+$closure+@($PSCommandPath.Substring($projectDirectory.Length+1))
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
        throw 'PRESET_DIPLOMACY_IMMUTABLE_COPY_HASH_MISMATCH'
    }
    [ordered]@{Source=$source;Path=$destination;Hash=$expected}
}
AssertUnchangedBaselineSources
$before=SourceHashes
$compilerHash=Hash $compiler
AssertBaseline
$started=[DateTime]::UtcNow.ToString('o')
$runId=[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$runDirectory=Join-Path $projectDirectory ('build\preset-diplomacy-access-'+$runId)
if([IO.Directory]::Exists($runDirectory) -or [IO.File]::Exists($runDirectory)){throw 'PRESET_DIPLOMACY_RUN_PATH_EXISTS'}
[void][IO.Directory]::CreateDirectory($runDirectory)
$core=Join-Path $projectDirectory 'build\EU5AccessCore.dll'
$testResults=@()
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
Push-Location $projectDirectory
try {
    # Exactly ONE Core compilation. No proxy, diagnostic probe or old suite builder.
    & $compiler @argsBase '-shared' '-o' $core 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
    if($LASTEXITCODE -ne 0){throw 'PRESET_DIPLOMACY_CORE_BUILD_FAILED'}
    foreach($check in $Checks){
        $binary=Join-Path $runDirectory ($check+'.exe')
        & $compiler @argsBase '-Wno-unused-function' '-o' $binary $testSources[$check] '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0){throw ('PRESET_DIPLOMACY_TEST_BUILD_FAILED: '+$check)}
        $output=@(& $binary 2>&1);$exitCode=$LASTEXITCODE
        $log=Join-Path $runDirectory ($check+'.txt')
        WriteNewUtf8 $log (($output | ForEach-Object {[string]$_}) -join [Environment]::NewLine)
        $output | ForEach-Object {Write-Output $_}
        if($exitCode -ne 0){throw ('PRESET_DIPLOMACY_TEST_FAILED: '+$check)}
        $testResults+=@{Check=$check;Source=$testSources[$check];Binary=$binary;BinaryHash=(Hash $binary);Log=$log;LogHash=(Hash $log);ExitCode=$exitCode}
    }
} finally {Pop-Location}
$after=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($after | ConvertTo-Json -Depth 4 -Compress)){
    throw 'PRESET_DIPLOMACY_SOURCES_CHANGED_DURING_BUILD'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $compiler) -cne $compilerHash){throw 'PRESET_DIPLOMACY_COMPILER_CHANGED'}
$hash=Hash $core
if($hash -ceq $expectedBaselineCore){throw 'PRESET_DIPLOMACY_CORE_UNCHANGED_FROM_BASELINE'}
$short=$hash.Substring(0,12)
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.preset-diplomacy-access-'+$short+'.dll')
$archiveRecord=CopyImmutable $core $archive
if($archiveRecord.Hash -cne $hash){throw 'PRESET_DIPLOMACY_ARCHIVE_HASH_MISMATCH'}
$reports=@()
foreach($result in $testResults){
    if((Hash $result.Log) -cne $result.LogHash -or (Hash $result.Binary) -cne $result.BinaryHash){
        throw 'PRESET_DIPLOMACY_TEST_OUTPUT_CHANGED'
    }
    $destination=Join-Path $reportsDirectory ('preset-diplomacy-access-'+$result.Check+'-'+$short+'-20261019.txt')
    $record=CopyImmutable $result.Log $destination
    $reports+=@{Check=$result.Check;Source=$result.Source;Path=$record.Path;Hash=$record.Hash;Binary=$result.Binary;BinaryHash=$result.BinaryHash;ExitCode=$result.ExitCode}
}
$publishedSources=SourceHashes
if(($before | ConvertTo-Json -Depth 4 -Compress) -cne ($publishedSources | ConvertTo-Json -Depth 4 -Compress)){
    throw 'PRESET_DIPLOMACY_SOURCES_CHANGED_DURING_ARCHIVE'
}
AssertBaseline
AssertUnchangedBaselineSources
if((Hash $core) -cne $hash -or (Hash $archive) -cne $hash -or (Hash $compiler) -cne $compilerHash){
    throw 'PRESET_DIPLOMACY_PUBLISHED_BINARY_CHANGED'
}
$metadata=[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$hash;Archive=$archive;Installed=$false
    SourceHashesBefore=$before;SourceHashesAfter=$publishedSources;Reports=$reports
    BaselineArtifact=$baselinePath;BaselineHash=$expectedBaselineHash;BaselineCoreHash=$expectedBaselineCore;BaselineArchive=$baselineArchive
    AllowedChangedSources=$changed;ExplicitExtraSources=$ExtraSources;CompiledInputClosure=$closure
    OtherCompiledBaselineSourcesUnchanged=$true;CompiledBaselineSources=$compiledSources.Count
    CoreBuildWerror=$true;CoreBuildCount=1;Checks=$Checks;FixtureCount=$Checks.Count;Compiler=$compiler;CompilerHash=$compilerHash
    RunDirectory=$runDirectory;FrameProviderSchemaRerun=$false;GameRead=$false;GameStart=$false;Installation=$false
    NativeGameCalls=$false;Input=$false;PdbClaim=$false
}
$report=Join-Path $reportsDirectory ('preset-diplomacy-access-artifact-'+$short+'-20261019.json')
WriteNewUtf8 $report ($metadata | ConvertTo-Json -Depth 8)
'PRESET_DIPLOMACY_ARTIFACT '+$hash
'PRESET_DIPLOMACY_REPORT '+$report
