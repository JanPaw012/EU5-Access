# Exact measured PID16276/6C7C. Read the reviewed bounded return V1 helper once.
# No input, native call, PDB, own installed layout, game launch or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=16276
$expectedCreation=[int64]134369197415506678
$expectedCoreBase=[int64]140714753589248
$expectedCoreSize=9732096
$expectedExeBase=[int64]140700125233152
$expectedExeSize=144310272
$expectedExeVersion='1.0'
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='6C7C72DBEB34585C491C9C7916AE114847579D77C98E40BFC2C41BC48E29278A'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.preset-diplomacy-access-6C7C72DBEB34.dll'
$probe=Join-Path $projectDirectory 'build\EU5AccessRulesPresetReturnProbe-20261020.exe'
$metadataPath=$probe+'.build.json'
$builder=Join-Path $PSScriptRoot 'Build-EU5RulesPresetReturnProbe-20261020.ps1'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$identity=$stamp+'-'+[Guid]::NewGuid().ToString('N')
$report=Join-Path $projectDirectory ('build\reports\rules-preset-return-16276-134369197415506678-6C7C-20261020-'+$identity+'.txt')
$runDirectory=Join-Path $projectDirectory ('build\reports\rules-preset-return-20261020-'+$identity+'.run')
$rawOutput=Join-Path $runDirectory 'stdout.txt'
$rawError=Join-Path $runDirectory 'stderr.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'RPR20_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'RPR20_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.FileVersionInfo.FileVersion -ne $expectedExeVersion -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'RPR20_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'RPR20_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('RPR20_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'RPR20_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'RPR20_ARCHIVE_CORE_MISMATCH'}
}
function ConfirmBuild {
    if($build.Kind -ne 'RulesPresetReturnV1' -or $build.ExpectedExeHash -ne $expectedExeHash -or
       $build.ExpectedExeVersion -ne $expectedExeVersion -or $build.ExpectedCoreHash -ne $expectedFiles.Core -or
       $build.ExpectedProcessId -ne $expectedPid -or $build.ExpectedCreation -ne $expectedCreation -or
       $build.ExpectedExeBase -ne $expectedExeBase -or $build.ExpectedExeSize -ne $expectedExeSize -or
       $build.ExpectedCoreBase -ne $expectedCoreBase -or $build.ExpectedCoreSize -ne $expectedCoreSize -or
       $build.ProbeSource -ne 'native\rules_preset_return_probe_20261020.c' -or
       $build.PdbRequired -ne $false -or $build.Run -ne $false -or $build.NativeCalls -ne 0 -or
       $build.BinarySha256 -ne (FileHash $probe) -or $build.BuilderSha256 -ne (FileHash $builder)){
        throw 'RPR20_BUILD_METADATA_MISMATCH'
    }
    $root=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
    $mainSeen=$false;$sourceSeen=$false;$coreSeen=$false
    foreach($source in $build.Sources) {
        $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $source.Path))
        if(-not $full.StartsWith($root,[StringComparison]::OrdinalIgnoreCase) -or (FileHash $full) -ne $source.Sha256){throw 'RPR20_SOURCE_CHANGED'}
        if($source.Path -eq $build.ProbeSource){$mainSeen=$true;if($source.Sha256 -ne $build.ProbeSourceHash){throw 'RPR20_MAIN_SOURCE_HASH_MISMATCH'}}
        if($source.Path -eq 'native\map_rules_preset_source.inc'){$sourceSeen=$true}
        if($source.Path -eq 'native\eu5access_inprocess.c'){$coreSeen=$true}
    }
    if(-not $mainSeen -or -not $sourceSeen -or -not $coreSeen){throw 'RPR20_SOURCE_PROVENANCE_MISSING'}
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
('RPR20_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={4} probe_hash={5} metadata_hash={6} reader_hash={7} source_hash={8} pdb=0 own_layout=0 native_calls=0 input=0' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$manifestHash,$probeHash,$metadataHash,$readerHash,$build.ProbeSourceHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
'RPR20_BUILD_PROVENANCE '+($build | ConvertTo-Json -Compress -Depth 6) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    # New-Item without Force refuses an existing directory. Redirects write
    # only inside this new private run directory, never historical raw files.
    New-Item -ItemType Directory -Path $runDirectory -ErrorAction Stop | Out-Null
    $child=Start-Process -FilePath $probe -ArgumentList @($expectedPid,$expectedCreation,'--preset-return-v1') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Tee-Object -FilePath $report -Append
    if((Get-Item -LiteralPath $rawError).Length){throw 'RPR20_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    ConfirmBuild
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash -or
       (FileHash $metadataPath) -ne $metadataHash -or (FileHash $PSCommandPath) -ne $readerHash){throw 'RPR20_OWN_FILES_CHANGED'}
    'RPR20_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 helper_unchanged=1 source_unchanged=1 pdb=0 own_layout=0 native_calls=0 input=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('RPR20_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'RPR20_REPORT '+$report

