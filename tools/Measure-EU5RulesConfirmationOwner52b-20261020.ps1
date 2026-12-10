# Compile ONE PDB-free confirmation-owner helper after actual Mode refusal, then ONE bounded read.
# No EU5 start/input/native calls/installation. Immutable helper/sidecar/reports.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_confirmation_owner52b_probe_20261020.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesConfirmationOwner52bProbe-20261020.exe'
$metadata=$binary+'.build.json'
if((Test-Path -LiteralPath $binary) -or (Test-Path -LiteralPath $metadata)){throw 'CFP52_OUTPUT_ALREADY_EXISTS'}
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'CFP52_SOURCE_OUTSIDE_WORKSPACE'}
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
if($compilerHash -cne '1DDF230367E07738C4A769EAE66C1DB7469E37BD520E81C86356453D0DB2B9FD'){throw 'CFP52_COMPILER_MISMATCH'}

$builderHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$stagingDirectory=Join-Path $projectDirectory ('build\rules-confirmation-owner52b-20261020-build-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stagingDirectory -ErrorAction Stop | Out-Null
$stagedBinary=Join-Path $stagingDirectory 'probe.exe'
Push-Location $projectDirectory
try {
    & $compiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $stagedBinary $probeSource -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'CFP52_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'CFP52_SOURCE_CHANGED_DURING_BUILD'}
    }
    if((Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $builderHash){throw 'CFP52_BUILDER_CHANGED_DURING_BUILD'}
    if((Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash -cne $compilerHash){throw 'CFP52_COMPILER_CHANGED'}
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    $binaryHash=(Get-FileHash -LiteralPath $stagedBinary -Algorithm SHA256).Hash
    # File.Copy(overwrite:false) is the actual no-clobber gate, independent
    # of the early existence check or the duration of the compiler.
    [IO.File]::Copy($stagedBinary,$binary,$false)
    if((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $binaryHash){throw 'CFP52_PUBLISHED_BINARY_MISMATCH'}
    $build=[ordered]@{
        Kind='RulesConfirmationOwner52V2';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedExeVersion='1.0'
        ExpectedCoreHash='AD9C3D7C076E6AB6662ACED87D7525E5FABFCDE53CB4E95542B3F4F4D287551B'
        ProbeSource='native\rules_confirmation_owner52b_probe_20261020.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=$binaryHash;BuilderSha256=$builderHash;Sources=$sources
        CompilerPath=$compiler;CompilerSha256=$compilerHash
        Run=$false;PdbRequired=$false;NativeCalls=0
        ExpectedProcessId=7088;ExpectedCreation=[int64]134369989602564875
        ExpectedExeBase=[int64]140700125233152;ExpectedExeSize=144310272
        ExpectedCoreBase=[int64]140713952804864;ExpectedCoreSize=9822208
    }
    $metadataBytes=[Text.UTF8Encoding]::new($false).GetBytes(($build | ConvertTo-Json -Depth 6))
    $metadataStream=[IO.File]::Open($metadata,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {$metadataStream.Write($metadataBytes,0,$metadataBytes.Length)} finally {$metadataStream.Dispose()}
    'CFP52_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_OK; read follows; no install or game start'
    'CFP52_BUILD_METADATA '+$metadata
} finally {Pop-Location}


# Read only exact52 confirmation-owner metadata after token29; cached context/root are freshly verified.
# No input, native call, PDB, own installed layout, game launch or installation.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=7088
$expectedCreation=[int64]134369989602564875
$expectedCoreBase=[int64]140713952804864
$expectedCoreSize=9822208
$expectedExeBase=[int64]140700125233152
$expectedExeSize=144310272
$expectedExeVersion='1.0'
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='AD9C3D7C076E6AB6662ACED87D7525E5FABFCDE53CB4E95542B3F4F4D287551B'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-stabilization-AD9C3D7C076E.dll'
$probe=Join-Path $projectDirectory 'build\EU5AccessRulesConfirmationOwner52bProbe-20261020.exe'
$metadataPath=$probe+'.build.json'
$builder=$PSCommandPath
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$identity=$stamp+'-'+[Guid]::NewGuid().ToString('N')
$report=Join-Path $projectDirectory ('build\reports\rules-confirmation-owner52b-7088-134369989602564875-AD9C-20261020-'+$identity+'.txt')
$runDirectory=Join-Path $projectDirectory ('build\reports\rules-confirmation-owner52b-20261020-'+$identity+'.run')
$rawOutput=Join-Path $runDirectory 'stdout.txt'
$rawError=Join-Path $runDirectory 'stderr.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'CFP52_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'CFP52_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.FileVersionInfo.FileVersion -ne $expectedExeVersion -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'CFP52_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'CFP52_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('CFP52_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'CFP52_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'CFP52_ARCHIVE_CORE_MISMATCH'}
}
function ConfirmBuild {
    if($build.Kind -ne 'RulesConfirmationOwner52V2' -or $build.ExpectedExeHash -ne $expectedExeHash -or
       $build.ExpectedExeVersion -ne $expectedExeVersion -or $build.ExpectedCoreHash -ne $expectedFiles.Core -or
       $build.ExpectedProcessId -ne $expectedPid -or $build.ExpectedCreation -ne $expectedCreation -or
       $build.ExpectedExeBase -ne $expectedExeBase -or $build.ExpectedExeSize -ne $expectedExeSize -or
       $build.ExpectedCoreBase -ne $expectedCoreBase -or $build.ExpectedCoreSize -ne $expectedCoreSize -or
       $build.ProbeSource -ne 'native\rules_confirmation_owner52b_probe_20261020.c' -or
       $build.PdbRequired -ne $false -or $build.Run -ne $false -or $build.NativeCalls -ne 0 -or
       $build.BinarySha256 -ne (FileHash $probe) -or $build.BuilderSha256 -ne (FileHash $builder) -or
       $build.CompilerPath -ne $compiler -or $build.CompilerSha256 -ne $compilerHash -or
       (FileHash $compiler) -ne $compilerHash){
        throw 'CFP52_BUILD_METADATA_MISMATCH'
    }
    $root=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
    $mainSeen=$false;$sourceSeen=$false;$coreSeen=$false;$stackSeen=$false;$threadSeen=$false;$popupSeen=$false;$popupOwnerSeen=$false;$gatesSeen=$false
    foreach($source in $build.Sources) {
        $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $source.Path))
        if(-not $full.StartsWith($root,[StringComparison]::OrdinalIgnoreCase) -or (FileHash $full) -ne $source.Sha256){throw 'CFP52_SOURCE_CHANGED'}
        if($source.Path -eq $build.ProbeSource){$mainSeen=$true;if($source.Sha256 -ne $build.ProbeSourceHash){throw 'CFP52_MAIN_SOURCE_HASH_MISMATCH'}}
        if($source.Path -eq 'native\map_rules_preset_source.inc'){$sourceSeen=$true}
        if($source.Path -eq 'native\eu5access_inprocess.c'){$coreSeen=$true}
        if($source.Path -eq 'tools\rules_preset_input_stack_metadata_20261020.inc'){$stackSeen=$true}
        if($source.Path -eq 'tools\rules_preset_context_gates52_metadata_20261020.inc'){$gatesSeen=$true}
        if($source.Path -eq 'tools\rules_input_thread_metadata_20261020.inc'){$threadSeen=$true}
        if($source.Path -eq 'tools\confirmation_popup_metadata_20261020.inc'){$popupSeen=$true}
        if($source.Path -eq 'tools\confirmation_popup_owner_metadata_20261020.inc'){$popupOwnerSeen=$true}
    }
    if(-not $mainSeen -or -not $sourceSeen -or -not $coreSeen -or -not $stackSeen -or -not $threadSeen -or -not $gatesSeen -or -not $popupSeen -or -not $popupOwnerSeen){throw 'CFP52_SOURCE_PROVENANCE_MISSING'}
}

ConfirmSessionAndInstallation
$build=Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json
ConfirmBuild
$manifestHash=FileHash $manifestPath
$probeHash=FileHash $probe
$metadataHash=FileHash $metadataPath
$readerHash=FileHash $PSCommandPath
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
('CFP52_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={4} probe_hash={5} metadata_hash={6} reader_hash={7} source_hash={8} pdb=0 own_layout=0 native_calls=0 input=0' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$manifestHash,$probeHash,$metadataHash,$readerHash,$build.ProbeSourceHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
'CFP52_BUILD_PROVENANCE '+($build | ConvertTo-Json -Compress -Depth 6) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    # New-Item without Force refuses an existing directory. Redirects write
    # only inside this new private run directory, never historical raw files.
    New-Item -ItemType Directory -Path $runDirectory -ErrorAction Stop | Out-Null
    $child=Start-Process -FilePath $probe -ArgumentList @('--confirmation-owner-session52-token29-v2') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Tee-Object -FilePath $report -Append
    if((Get-Item -LiteralPath $rawError).Length){throw 'CFP52_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    ConfirmBuild
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash -or
       (FileHash $metadataPath) -ne $metadataHash -or (FileHash $PSCommandPath) -ne $readerHash){throw 'CFP52_OWN_FILES_CHANGED'}
    'CFP52_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 helper_unchanged=1 source_unchanged=1 pdb=0 own_layout=0 native_calls=0 input=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('CFP52_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'CFP52_REPORT '+$report

