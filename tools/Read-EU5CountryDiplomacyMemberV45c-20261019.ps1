# Exact Start45/91C9. Read the reviewed bounded Diplomacy V45c member metadata helper once.
# No input, native call, PDB, own installed layout, game launch or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=45604
$expectedCreation=[int64]134368441771887268
$expectedCoreBase=[int64]140714561568768
$expectedCoreSize=8478720
$expectedExeBase=[int64]140700125233152
$expectedExeSize=144310272
$expectedExeVersion='1.0'
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='91C925237B4D63D908F0D44C0CD78B7693A6166D8084EC2A7C7503BA47D9FE25'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.tooltip-preset-keyboard-surface-91C925237B4D.dll'
$probe=Join-Path $projectDirectory 'build\EU5AccessCountryDiplomacyMemberProbeV45c-20261019.exe'
$metadataPath=$probe+'.build.json'
$builder=Join-Path $PSScriptRoot 'Build-EU5CountryDiplomacyMemberProbeV45c-20261019.ps1'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$identity=$stamp+'-'+[Guid]::NewGuid().ToString('N')
$report=Join-Path $projectDirectory ('build\reports\country-diplomacy-member-45604-134368441771887268-91C9-20261019-v45c-'+$identity+'.txt')
$runDirectory=Join-Path $projectDirectory ('build\reports\country-diplomacy-member-v45c-'+$identity+'.run')
$rawOutput=Join-Path $runDirectory 'stdout.txt'
$rawError=Join-Path $runDirectory 'stderr.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'CDS45C_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'CDS45C_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.FileVersionInfo.FileVersion -ne $expectedExeVersion -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'CDS45C_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'CDS45C_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('CDS45C_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'CDS45C_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'CDS45C_ARCHIVE_CORE_MISMATCH'}
}
function ConfirmBuild {
    if($build.Kind -ne 'CountryDiplomacyMemberV45c' -or $build.ExpectedExeHash -ne $expectedExeHash -or
       $build.ExpectedExeVersion -ne $expectedExeVersion -or $build.ExpectedCoreHash -ne $expectedFiles.Core -or
       $build.ExpectedProcessId -ne $expectedPid -or $build.ExpectedCreation -ne $expectedCreation -or
       $build.ExpectedExeBase -ne $expectedExeBase -or $build.ExpectedExeSize -ne $expectedExeSize -or
       $build.ExpectedCoreBase -ne $expectedCoreBase -or $build.ExpectedCoreSize -ne $expectedCoreSize -or
       $build.ProbeSource -ne 'native\country_diplomacy_member_probe_v45c_20261019.c' -or
       $build.PdbRequired -ne $false -or $build.Run -ne $false -or $build.NativeCalls -ne 0 -or
       $build.BinarySha256 -ne (FileHash $probe) -or $build.BuilderSha256 -ne (FileHash $builder)){
        throw 'CDS45C_BUILD_METADATA_MISMATCH'
    }
    $root=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
    $mainSeen=$false;$sourceSeen=$false;$coreSeen=$false
    foreach($source in $build.Sources) {
        $full=[IO.Path]::GetFullPath((Join-Path $projectDirectory $source.Path))
        if(-not $full.StartsWith($root,[StringComparison]::OrdinalIgnoreCase) -or (FileHash $full) -ne $source.Sha256){throw 'CDS45C_SOURCE_CHANGED'}
        if($source.Path -eq $build.ProbeSource){$mainSeen=$true;if($source.Sha256 -ne $build.ProbeSourceHash){throw 'CDS45C_MAIN_SOURCE_HASH_MISMATCH'}}
        if($source.Path -eq 'native\map_country_panel.inc'){$sourceSeen=$true}
        if($source.Path -eq 'native\eu5access_inprocess.c'){$coreSeen=$true}
    }
    if(-not $mainSeen -or -not $sourceSeen -or -not $coreSeen){throw 'CDS45C_SOURCE_PROVENANCE_MISSING'}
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
('CDS45C_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={4} probe_hash={5} metadata_hash={6} reader_hash={7} source_hash={8} pdb=0 own_layout=0 native_calls=0 input=0' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$manifestHash,$probeHash,$metadataHash,$readerHash,$build.ProbeSourceHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
'CDS45C_BUILD_PROVENANCE '+($build | ConvertTo-Json -Compress -Depth 6) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    # New-Item without Force refuses an existing directory. Redirects write
    # only inside this new private run directory, never historical raw files.
    New-Item -ItemType Directory -Path $runDirectory -ErrorAction Stop | Out-Null
    $child=Start-Process -FilePath $probe -ArgumentList @($expectedPid,$expectedCreation,'--diplomacy-member-v45c') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Out-File -LiteralPath $report -Encoding utf8 -Append
    Get-Content -LiteralPath $rawOutput | Where-Object {$_ -cmatch '^CDS45C_(BEGIN|ROUND|ITEM|END)\b'} | Write-Output
    if((Get-Item -LiteralPath $rawError).Length){throw 'CDS45C_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    ConfirmBuild
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash -or
       (FileHash $metadataPath) -ne $metadataHash -or (FileHash $PSCommandPath) -ne $readerHash){throw 'CDS45C_OWN_FILES_CHANGED'}
    'CDS45C_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 helper_unchanged=1 source_unchanged=1 pdb=0 own_layout=0 native_calls=0 input=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('CDS45C_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'CDS45C_REPORT '+$report
