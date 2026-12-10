# Compile ONE new PDB-free MRW path/geometry helper, then perform ONE guarded read.
# No EU5 start/input/native calls/installation. Immutable helper/sidecar/reports.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_preset_pick_geometry_probe_20261020.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesPresetPickGeometryProbe-20261020.exe'
$metadata=$binary+'.build.json'
if((Test-Path -LiteralPath $binary) -or (Test-Path -LiteralPath $metadata)){throw 'RPG20_OUTPUT_ALREADY_EXISTS'}
$frozenScaffold=Join-Path $projectDirectory 'native\rules_preset_pick_hit_probe_20261020.c'
if((Get-FileHash -LiteralPath $frozenScaffold -Algorithm SHA256).Hash -cne 'C51C2F4738CC566824A0AE103D4B9613E776F28ECDB10A4366019CD63F458717'){throw 'RPG20_FROZEN_SCAFFOLD_MISMATCH'}
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'RPG20_SOURCE_OUTSIDE_WORKSPACE'}
    if($sourceHashes.ContainsKey($full)){return}
    $sourceHashes[$full]=(Get-FileHash -LiteralPath $full -Algorithm SHA256).Hash
    $body=Get-Content -LiteralPath $full -Raw
    foreach($include in [regex]::Matches($body,'(?m)^\s*#include\s+"([^"]+)"')) {
        AddSource (Join-Path (Split-Path -Parent $full) $include.Groups[1].Value)
    }
}
AddSource $probeSource
$compiler=(Resolve-Path -LiteralPath (Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe')).ProviderPath
$compilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash
if($compilerHash -cne '1DDF230367E07738C4A769EAE66C1DB7469E37BD520E81C86356453D0DB2B9FD'){throw 'RPG20_COMPILER_MISMATCH'}

$builderHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$stagingDirectory=Join-Path $projectDirectory ('build\rules-preset-pick-geometry-20261020-build-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stagingDirectory -ErrorAction Stop | Out-Null
$stagedBinary=Join-Path $stagingDirectory 'probe.exe'
Push-Location $projectDirectory
try {
    & $compiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $stagedBinary $probeSource -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'RPG20_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'RPG20_SOURCE_CHANGED_DURING_BUILD'}
    }
    if((Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $builderHash){throw 'RPG20_BUILDER_CHANGED_DURING_BUILD'}
    if((Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash -cne $compilerHash){throw 'RPG20_COMPILER_CHANGED'}
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    $binaryHash=(Get-FileHash -LiteralPath $stagedBinary -Algorithm SHA256).Hash
    # File.Copy(overwrite:false) is the actual no-clobber gate, independent
    # of the early existence check or the duration of the compiler.
    [IO.File]::Copy($stagedBinary,$binary,$false)
    if((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $binaryHash){throw 'RPG20_PUBLISHED_BINARY_MISMATCH'}
    $build=[ordered]@{
        Kind='RulesPresetPickGeometryV1';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedExeVersion='1.0'
        ExpectedCoreHash='76DAAF4D79A80B9DA701756972187D0F495DB644F3C49CF508BE27A5E88C35B8'
        ProbeSource='native\rules_preset_pick_geometry_probe_20261020.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=$binaryHash;BuilderSha256=$builderHash;Sources=$sources
        CompilerPath=$compiler;CompilerSha256=$compilerHash
        Run=$false;PdbRequired=$false;NativeCalls=0
        ExpectedProcessId=23452;ExpectedCreation=[int64]134369272711482984
        ExpectedExeBase=[int64]140700125233152;ExpectedExeSize=144310272
        ExpectedCoreBase=[int64]140714560323584;ExpectedCoreSize=9744384
    }
    $metadataBytes=[Text.UTF8Encoding]::new($false).GetBytes(($build | ConvertTo-Json -Depth 6))
    $metadataStream=[IO.File]::Open($metadata,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {$metadataStream.Write($metadataBytes,0,$metadataBytes.Length)} finally {$metadataStream.Dispose()}
    'RPG20_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_OK; read follows; no install or game start'
    'RPG20_BUILD_METADATA '+$metadata
} finally {Pop-Location}


# Read only exact48 and current classification of token11's path/geometry seeds.
# No input, native call, PDB, own installed layout, game launch or installation.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=23452
$expectedCreation=[int64]134369272711482984
$expectedCoreBase=[int64]140714560323584
$expectedCoreSize=9744384
$expectedExeBase=[int64]140700125233152
$expectedExeSize=144310272
$expectedExeVersion='1.0'
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='76DAAF4D79A80B9DA701756972187D0F495DB644F3C49CF508BE27A5E88C35B8'
    Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
    License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$gameDirectory=Split-Path -Parent $expectedExe
$installedFiles=@{
    Proxy=Join-Path $gameDirectory 'VERSION.dll'
    Core=Join-Path $gameDirectory 'EU5AccessCore.dll'
    Controller=Join-Path $gameDirectory 'nvdaControllerClient.dll'
    License=Join-Path $gameDirectory 'EU5Access-NVDA-license.txt'
}
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-stabilization-76DAAF4D79A8.dll'
$probe=Join-Path $projectDirectory 'build\EU5AccessRulesPresetPickGeometryProbe-20261020.exe'
$metadataPath=$probe+'.build.json'
$builder=$PSCommandPath
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$identity=$stamp+'-'+[Guid]::NewGuid().ToString('N')
$report=Join-Path $projectDirectory ('build\reports\rules-preset-pick-geometry-23452-134369272711482984-76DA-20261020-'+$identity+'.txt')
$runDirectory=Join-Path $projectDirectory ('build\reports\rules-preset-pick-geometry-20261020-'+$identity+'.run')
$rawOutput=Join-Path $runDirectory 'stdout.txt'
$rawError=Join-Path $runDirectory 'stderr.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'RPG20_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'RPG20_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.FileVersionInfo.FileVersion -ne $expectedExeVersion -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'RPG20_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'RPG20_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('RPG20_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'RPG20_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'RPG20_ARCHIVE_CORE_MISMATCH'}
}
function ConfirmBuild {
    if($build.Kind -ne 'RulesPresetPickGeometryV1' -or $build.ExpectedExeHash -ne $expectedExeHash -or
       $build.ExpectedExeVersion -ne $expectedExeVersion -or $build.ExpectedCoreHash -ne $expectedFiles.Core -or
       $build.ExpectedProcessId -ne $expectedPid -or $build.ExpectedCreation -ne $expectedCreation -or
       $build.ExpectedExeBase -ne $expectedExeBase -or $build.ExpectedExeSize -ne $expectedExeSize -or
       $build.ExpectedCoreBase -ne $expectedCoreBase -or $build.ExpectedCoreSize -ne $expectedCoreSize -or
       $build.ProbeSource -ne 'native\rules_preset_pick_geometry_probe_20261020.c' -or
       $build.PdbRequired -ne $false -or $build.Run -ne $false -or $build.NativeCalls -ne 0 -or
       $build.BinarySha256 -ne (FileHash $probe) -or $build.BuilderSha256 -ne (FileHash $builder) -or
       $build.CompilerPath -ne $compiler -or $build.CompilerSha256 -ne $compilerHash -or
       (FileHash $compiler) -ne $compilerHash){
        throw 'RPG20_BUILD_METADATA_MISMATCH'
    }
    $root=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
    $mainSeen=$false;$sourceSeen=$false;$coreSeen=$false
    foreach($source in $build.Sources) {
        $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $source.Path))
        if(-not $full.StartsWith($root,[StringComparison]::OrdinalIgnoreCase) -or (FileHash $full) -ne $source.Sha256){throw 'RPG20_SOURCE_CHANGED'}
        if($source.Path -eq $build.ProbeSource){$mainSeen=$true;if($source.Sha256 -ne $build.ProbeSourceHash){throw 'RPG20_MAIN_SOURCE_HASH_MISMATCH'}}
        if($source.Path -eq 'native\map_rules_preset_source.inc'){$sourceSeen=$true}
        if($source.Path -eq 'native\eu5access_inprocess.c'){$coreSeen=$true}
    }
    if(-not $mainSeen -or -not $sourceSeen -or -not $coreSeen){throw 'RPG20_SOURCE_PROVENANCE_MISSING'}
}

$seedPath=Join-Path $projectDirectory 'build\reports\lobby-stabilization-evidence-23452-134369272711482984-20261019-235805-1091534-b809f8092d264158a532a90d8059cc11.txt'
$seedHash='BD9B919080BBD53126A02ED1207F326DF593FAAE04E1E4BD1EEF8C0F6B959A8B'
function ConfirmHistoricalSeed {
    if((FileHash $seedPath) -cne $seedHash){throw 'RPG20_HISTORICAL_EVIDENCE_CHANGED'}
    $seedLines=@(Get-Content -LiteralPath $seedPath)
    if(@($seedLines | Where-Object {$_ -ceq 'LOBBY_EVIDENCE_PRE session=1 exe=1 manifest4=1 installed4=1 loaded_core=1 archive=1 game_memory=0 native_calls=0 input=0'}).Count -ne 1 -or
       @($seedLines | Where-Object {$_ -ceq 'LOBBY_EVIDENCE_POST session=1 exe=1 manifest4=1 installed4=1 loaded_core=1 archive=1 inputs_unchanged=1 reader_complete=1 game_memory=0 native_calls=0 input=0'}).Count -ne 1 -or
       @($seedLines | Where-Object {$_ -cmatch '^LOBBY_SESSION pid=23452 creation=134369272711482984 exe_base=140700125233152 core_base=140714560323584 core_size=9744384 core_hash=76DAAF4D79A80B9DA701756972187D0F495DB644F3C49CF508BE27A5E88C35B8 artifact_hash=5842265C7303B058A5B6ED0D45DF72528A68748346A25DE70C8B0ED6445988DC$'}).Count -ne 1 -or
       @($seedLines | Where-Object {$_ -cmatch '^2026-10-19T23:55:41\.581Z menu_validation entered=0 state=0 tree=16 native=4294967295 repeat=4294967295 dispatch=4294967295 expired_reason=0 native_rejection=5 mrw_pick=1 pick_target=273024f6000 pick_root=27215fade00 pick_hit=274b7f45400 pick_screen=447A1999,42580001,4179999A,4179999A pick_point=447C0CCC,42773334 pick_local=44D20AA9,42CE0000 token=11 thread=44232 expected_thread=44232 window=2c01346 button=273024f6000 model=27215b111c0 callback=273024ad980 result=3 menu=1 id=118 age_ms=16$'}).Count -ne 1){throw 'RPG20_HISTORICAL_SEED_NOT_EXACT'}
}

ConfirmSessionAndInstallation
ConfirmHistoricalSeed
$build=Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json
ConfirmBuild
$manifestHash=FileHash $manifestPath
$probeHash=FileHash $probe
$metadataHash=FileHash $metadataPath
$readerHash=FileHash $PSCommandPath
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
('RPG20_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={4} probe_hash={5} metadata_hash={6} reader_hash={7} source_hash={8} pdb=0 own_layout=0 native_calls=0 input=0' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$manifestHash,$probeHash,$metadataHash,$readerHash,$build.ProbeSourceHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
'RPG20_SEED_PROVENANCE evidence_sha256='+$seedHash+' token=11 current_classification_only=1 historical_atomic_proof=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
'RPG20_BUILD_PROVENANCE '+($build | ConvertTo-Json -Compress -Depth 6) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    # New-Item without Force refuses an existing directory. Redirects write
    # only inside this new private run directory, never historical raw files.
    New-Item -ItemType Directory -Path $runDirectory -ErrorAction Stop | Out-Null
    $child=Start-Process -FilePath $probe -ArgumentList @($expectedPid,$expectedCreation,'--preset-pick-geometry-v1','273024f6000','274b7f45400','11','27215fade00','447A1999,42580001,4179999A,4179999A','447C0CCC,42773334','44D20AA9,42CE0000') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Tee-Object -FilePath $report -Append
    if((Get-Item -LiteralPath $rawError).Length){throw 'RPG20_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    ConfirmBuild
    ConfirmHistoricalSeed
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash -or
       (FileHash $metadataPath) -ne $metadataHash -or (FileHash $PSCommandPath) -ne $readerHash){throw 'RPG20_OWN_FILES_CHANGED'}
    'RPG20_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 helper_unchanged=1 source_unchanged=1 pdb=0 own_layout=0 native_calls=0 input=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('RPG20_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'RPG20_REPORT '+$report
