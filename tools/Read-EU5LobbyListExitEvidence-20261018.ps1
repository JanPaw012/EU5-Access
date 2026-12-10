# Exact Start38/6ABA installation/session metadata around the existing bounded
# own-log reader. No game memory, own DLL layout, PDB, input, launch or build.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=33392
$expectedCreation=[int64]134368261512022434
$expectedCoreBase=[int64]140713219522560
$expectedCoreSize=8458240
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='6ABACDC0FE886A602565C5F2D3A5B9B930ACFF34112D5BDE25A666DCEFEC6063'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-list-exit-6ABACDC0FE88.dll'
$evidenceScript=Join-Path $PSScriptRoot 'Read-EU5ActivationEvidence.ps1'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$report=Join-Path $projectDirectory ('build\reports\lobby-list-exit-evidence-33392-134368261512022434-6ABA-20261018-'+$stamp+'.txt')
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'LOBBY_LIST_EXIT_EVIDENCE_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'LOBBY_LIST_EXIT_EVIDENCE_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'LOBBY_LIST_EXIT_EVIDENCE_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'LOBBY_LIST_EXIT_EVIDENCE_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('LOBBY_LIST_EXIT_EVIDENCE_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'LOBBY_LIST_EXIT_EVIDENCE_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'LOBBY_LIST_EXIT_EVIDENCE_ARCHIVE_CORE_MISMATCH'}
}
ConfirmSessionAndInstallation
$manifestHash=FileHash $manifestPath
$scriptHash=FileHash $evidenceScript
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('LOBBY_LIST_EXIT_EVIDENCE_PRE pid={0} creation={1} session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={2} reader_hash={3} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 foreground_proof=0' -f $expectedPid,$expectedCreation,$manifestHash,$scriptHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$readComplete=$false
try {
    # The existing reader copies at most two own logs (16 MiB each) and
    # prints their last25 lines. Its log copies are separate from this new
    # CreateNew wrapper report; no additional reader/probe is invoked.
    & $evidenceScript | Tee-Object -FilePath $report -Append
    $readComplete=$true
} catch {
    'LOBBY_LIST_EXIT_EVIDENCE_READER_REFUSED' | Out-File -LiteralPath $report -Encoding utf8 -Append
    throw
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $evidenceScript) -ne $scriptHash){throw 'LOBBY_LIST_EXIT_EVIDENCE_OWN_FILES_CHANGED'}
    ('LOBBY_LIST_EXIT_EVIDENCE_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 reader_unchanged=1 reader_complete={0} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0' -f [int]$readComplete) | Out-File -LiteralPath $report -Encoding utf8 -Append
}
'LOBBY_LIST_EXIT_EVIDENCE_REPORT '+$report
