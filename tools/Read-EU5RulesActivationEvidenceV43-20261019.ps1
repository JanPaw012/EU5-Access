# Exact Start43/7D02 installation/session metadata around the existing bounded
# activation-only own-log reader. No game memory, own DLL layout, PDB, input,
# tooltip reader, launch, build or native call. This file does not run a probe.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=33608
$expectedCreation=[int64]134368397705827362
$expectedCoreBase=[int64]140714601480192
$expectedCoreSize=8470528
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='7D02199CDCB02DC2F9F6A307C554C4D8DD4A677A502A46381ED17ED92FBAD9D7'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.tooltip-memo-panel-confirm-7D02199CDCB0.dll'
$evidenceScript=Join-Path $PSScriptRoot 'Read-EU5ActivationEvidence.ps1'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$report=Join-Path $projectDirectory ('build\reports\rules-activation-evidence-33608-134368397705827362-7D02-20261019-v43-'+$stamp+'.txt')
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'RULES_ACTIVATION_V43_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'RULES_ACTIVATION_V43_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'RULES_ACTIVATION_V43_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'RULES_ACTIVATION_V43_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('RULES_ACTIVATION_V43_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'RULES_ACTIVATION_V43_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'RULES_ACTIVATION_V43_ARCHIVE_CORE_MISMATCH'}
}
ConfirmSessionAndInstallation
$manifestHash=FileHash $manifestPath
$scriptHash=FileHash $evidenceScript
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('RULES_ACTIVATION_V43_PRE pid={0} creation={1} session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={2} activation_reader_hash={3} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0 foreground_proof=0' -f $expectedPid,$expectedCreation,$manifestHash,$scriptHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$readComplete=$false
try {
    # The existing reader assigns one second-resolution timestamp to its two
    # bounded own-log copies. Refuse previous destinations around this call;
    # the wrapper's primary evidence report is independently CreateNew.
    $copyNow=[DateTime]::UtcNow
    foreach($copyStamp in @($copyNow.ToString('yyyyMMdd-HHmmss'),$copyNow.AddSeconds(1).ToString('yyyyMMdd-HHmmss'))) {
        foreach($kind in @('activation','menu-discovery')) {
            $copyPath=Join-Path $projectDirectory ('build\reports\social-profile-{0}-{1}-{2}.txt' -f $kind,$expectedPid,$copyStamp)
            if(Test-Path -LiteralPath $copyPath){throw 'RULES_ACTIVATION_V43_EXISTING_INNER_REPORT'}
        }
    }
    # At most activation and menu-discovery, 16 MiB each; last25 lines.
    # This is the only invoked script. No tooltip reader or fixed tooltip report.
    & $evidenceScript | Tee-Object -FilePath $report -Append
    $readComplete=$true
} catch {
    'RULES_ACTIVATION_V43_READER_REFUSED' | Out-File -LiteralPath $report -Encoding utf8 -Append
    throw
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $evidenceScript) -ne $scriptHash){throw 'RULES_ACTIVATION_V43_OWN_FILES_CHANGED'}
    ('RULES_ACTIVATION_V43_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 reader_unchanged=1 reader_complete={0} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0' -f [int]$readComplete) | Out-File -LiteralPath $report -Encoding utf8 -Append
}
'RULES_ACTIVATION_V43_REPORT '+$report

