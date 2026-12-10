# Before NoClobber fix SHA256: CA8D3C794E4565E751012EBE4B5448CFE625E7A9B71AD3DFE53556FB492396E3
# Exact Start45/91C9 installation/session metadata around the existing bounded
# activation-only own-log reader. No game memory, own DLL layout, PDB, input,
# tooltip reader, launch, build or native call. This file does not run a probe.
[CmdletBinding(PositionalBinding=$false)]
param()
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
$evidenceScript=Join-Path $PSScriptRoot 'Read-EU5ActivationEvidenceNoClobberV45-20261019.ps1'
$expectedActivationReaderHash='0FDBCC34AA6C4C09F8621061F31C8086B5652C9F73092650860A3F8C881C7B63'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$report=Join-Path $projectDirectory ('build\reports\rules-activation-evidence-45604-134368441771887268-91C9-20261019-v45-'+$stamp+'.txt')
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'RULES_ACTIVATION_V45_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'RULES_ACTIVATION_V45_SESSION_MISMATCH'}
    $game=$games[0]
    $exeMetadata=Get-Item -LiteralPath $expectedExe
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or
       $exeMetadata.VersionInfo.FileVersion -ne $expectedExeVersion -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'RULES_ACTIVATION_V45_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'RULES_ACTIVATION_V45_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('RULES_ACTIVATION_V45_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'RULES_ACTIVATION_V45_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'RULES_ACTIVATION_V45_ARCHIVE_CORE_MISMATCH'}
}
ConfirmSessionAndInstallation
$manifestHash=FileHash $manifestPath
$scriptHash=FileHash $evidenceScript
$readerHash=FileHash $PSCommandPath
if($scriptHash -ne $expectedActivationReaderHash){throw 'RULES_ACTIVATION_V45_INNER_READER_MISMATCH'}
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('RULES_ACTIVATION_V45_PRE pid={0} creation={1} session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={2} activation_reader_hash={3} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0 foreground_proof=0' -f $expectedPid,$expectedCreation,$manifestHash,$scriptHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$readComplete=$false
try {
    # The existing reader assigns one second-resolution timestamp to its two
    # bounded own-log copies. Refuse previous destinations around this call;
    # the wrapper's primary evidence report is independently CreateNew.
    $copyNow=[DateTime]::UtcNow
    foreach($copyStamp in @($copyNow.ToString('yyyyMMdd-HHmmss'),$copyNow.AddSeconds(1).ToString('yyyyMMdd-HHmmss'))) {
        foreach($kind in @('activation','menu-discovery')) {
            $copyPath=Join-Path $projectDirectory ('build\reports\social-profile-{0}-{1}-{2}.txt' -f $kind,$expectedPid,$copyStamp)
            if(Test-Path -LiteralPath $copyPath){throw 'RULES_ACTIVATION_V45_EXISTING_INNER_REPORT'}
        }
    }
    # At most activation and menu-discovery, 16 MiB each; last25 lines.
    # This is the only invoked script. No tooltip reader or fixed tooltip report.
    & $evidenceScript | Tee-Object -FilePath $report -Append
    $readComplete=$true
} catch {
    'RULES_ACTIVATION_V45_READER_REFUSED' | Out-File -LiteralPath $report -Encoding utf8 -Append
    throw
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $evidenceScript) -ne $scriptHash -or
       (FileHash $PSCommandPath) -ne $readerHash){throw 'RULES_ACTIVATION_V45_OWN_FILES_CHANGED'}
    ('RULES_ACTIVATION_V45_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 reader_unchanged=1 reader_complete={0} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0' -f [int]$readComplete) | Out-File -LiteralPath $report -Encoding utf8 -Append
}
'RULES_ACTIVATION_V45_REPORT '+$report

