# Exact Start38/Core6ABA. Hidden, bounded RPM-only metadata helper. No native
# calls, input, names, own DLL layout/PDB, installation or game launch.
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
$probe=Join-Path $projectDirectory 'build\EU5AccessLobbyListCloseStateProbeV38-20261018.exe'
$report=Join-Path $projectDirectory 'build\reports\lobby-list-close-state-33392-134368261512022434-6ABA-20261018-v38.txt'
$rawOutput=$report+'.stdout'
$rawError=$report+'.stderr'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'LIST_CLOSE_STATE_V38_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'LIST_CLOSE_STATE_V38_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or (FileHash $expectedExe) -ne $expectedExeHash){throw 'LIST_CLOSE_STATE_V38_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'LIST_CLOSE_STATE_V38_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('LIST_CLOSE_STATE_V38_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'LIST_CLOSE_STATE_V38_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'LIST_CLOSE_STATE_V38_ARCHIVE_CORE_MISMATCH'}
}
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'LIST_CLOSE_STATE_V38_PROBE_NOT_BUILT'}
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath $rawOutput) -or (Test-Path -LiteralPath $rawError)){
    throw 'LIST_CLOSE_STATE_V38_REPORT_ALREADY_EXISTS'
}
ConfirmSessionAndInstallation
$manifestHash=FileHash $manifestPath
$probeHash=FileHash $probe
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('LCS38_WRAPPER_PRE session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 core_hash={0} manifest_hash={1} probe_hash={2} pdb=0 own_layout=0 native_calls=0 input=0' -f $expectedFiles.Core,$manifestHash,$probeHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    $child=Start-Process -FilePath $probe -ArgumentList @($expectedPid,$expectedCreation,'--list-close-v38') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Tee-Object -FilePath $report -Append
    if((Get-Item -LiteralPath $rawError).Length){throw 'LIST_CLOSE_STATE_V38_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash){throw 'LIST_CLOSE_STATE_V38_OWN_FILES_CHANGED'}
    'LCS38_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 helper_unchanged=1 pdb=0 own_layout=0 native_calls=0 input=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('LIST_CLOSE_STATE_V38_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'LIST_CLOSE_STATE_V38_REPORT '+$report
