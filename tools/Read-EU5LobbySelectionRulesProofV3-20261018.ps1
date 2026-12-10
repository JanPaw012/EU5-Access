# Exact Start35/CoreEFE6, RPM metadata only; no request/predicate/select/input.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=42536
$expectedCreation=[int64]134368159116270358
$expectedCoreBase=[int64]140714751950848
$expectedCoreSize=8421376
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='EFE6278836CEF1E70E10CC2999760A595C2C9A02679ED8DB8A4FA61996911EFF'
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
$probe=Join-Path $projectDirectory 'build\EU5AccessLobbySelectionRulesProofProbeV3-20261018.exe'
$report=Join-Path $projectDirectory 'build\reports\lobby-selection-rules-proof-42536-134368159116270358-EFE6-20261018-v3.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'LOBBY_SELECTION_RULES_PROOF_V3_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'LOBBY_SELECTION_RULES_PROOF_V3_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'LOBBY_SELECTION_RULES_PROOF_V3_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'LOBBY_SELECTION_RULES_PROOF_V3_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or
           (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){throw ('LOBBY_SELECTION_RULES_PROOF_V3_INSTALLED_FILE_MISMATCH: '+$key)}
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'LOBBY_SELECTION_RULES_PROOF_V3_LOADED_CORE_MISMATCH'}
}
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'LOBBY_SELECTION_RULES_PROOF_V3_PROBE_NOT_BUILT'}
if(Test-Path -LiteralPath $report){throw 'LOBBY_SELECTION_RULES_PROOF_V3_REPORT_ALREADY_EXISTS'}
ConfirmSessionAndInstallation
$probeHash=FileHash $probe
$manifestHash=FileHash $manifestPath
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('MSV_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} core_base_pinned=1 core_size_pinned=1 manifest4=1 installed4=1 loaded_core=1 probe_hash={4}' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$probeHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    & $probe $expectedPid $expectedCreation --selection-rules-proof-v3 | Tee-Object -FilePath $report -Append
    $probeCode=$LASTEXITCODE
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash){throw 'LOBBY_SELECTION_RULES_PROOF_V3_OWN_FILES_CHANGED'}
    'MSV_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('LOBBY_SELECTION_RULES_PROOF_V3_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'LOBBY_SELECTION_RULES_PROOF_V3_REPORT '+$report
