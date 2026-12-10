# Exactly one bounded RPM-only root-history read of session 38748/D0C4.
# No input, target writes, hooks, native calls, game launch or installation.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=38748
$expectedCreation=[int64]134367496735580201
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$coreHash='D0C4599087F3CD7708C314A04BE1F89A931DA81BD74CAD74ADFCE848E3682C7B'
$pdbHash='C8240AEB3C70A5B18633355A592777B722AC85BD764C78EB7053D68F9BE04611'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core=$coreHash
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
$ownDll=Join-Path $projectDirectory 'build\EU5AccessCore.rules-all-read-D0C4599087F3.dll'
$ownPdb=Join-Path $projectDirectory 'build\EU5AccessCore.rules-all-read-D0C4599087F3.pdb'
$symbolsDirectory=Join-Path $projectDirectory 'build\diagnostics\core-D0C4-symbols'
$probe=Join-Path $projectDirectory 'build\EU5AccessTooltipRootHistoryProbe-20261018.exe'
$report=Join-Path $projectDirectory 'build\reports\tooltip-root-history-38748-134367496735580201-20261018.txt'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'D0C4_ROOT_HISTORY_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'D0C4_ROOT_HISTORY_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'D0C4_ROOT_HISTORY_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'D0C4_ROOT_HISTORY_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or
           (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){throw ('D0C4_ROOT_HISTORY_INSTALLED_FILE_MISMATCH: '+$key)}
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].ModuleMemorySize -le 0){throw 'D0C4_ROOT_HISTORY_LOADED_CORE_MISMATCH'}
    if((FileHash $ownDll) -ne $coreHash -or (FileHash $ownPdb) -ne $pdbHash){throw 'D0C4_ROOT_HISTORY_OWN_SYMBOL_SOURCE_MISMATCH'}
}
function CopyVerifiedOwnSymbol([string]$source,[string]$name,[string]$hash) {
    $destination=Join-Path $symbolsDirectory $name
    # Preserve an existing pair; refuse any different content instead of replacing it.
    if(Test-Path -LiteralPath $destination) {
        if((FileHash $destination) -ne $hash){throw 'D0C4_ROOT_HISTORY_EXISTING_SYMBOL_MISMATCH'}
    } else {
        Copy-Item -LiteralPath $source -Destination $destination -ErrorAction Stop
    }
    if((FileHash $destination) -ne $hash){throw 'D0C4_ROOT_HISTORY_SYMBOL_COPY_MISMATCH'}
}
# Refuse before any file copy if this is a different session or installation.
ConfirmSessionAndInstallation
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'D0C4_ROOT_HISTORY_PROBE_NOT_BUILT'}
if(Test-Path -LiteralPath $report){throw 'D0C4_ROOT_HISTORY_REPORT_ALREADY_EXISTS'}
New-Item -ItemType Directory -Path $symbolsDirectory -Force | Out-Null
CopyVerifiedOwnSymbol $ownDll 'EU5AccessCore.dll' $coreHash
CopyVerifiedOwnSymbol $ownPdb 'EU5AccessCore.pdb' $pdbHash
# Recheck session, all four installed files and symbol sources immediately before RPM.
ConfirmSessionAndInstallation
& $probe $expectedPid $expectedCreation --root-history | Tee-Object -FilePath $report
$probeCode=$LASTEXITCODE
ConfirmSessionAndInstallation
if((FileHash (Join-Path $symbolsDirectory 'EU5AccessCore.dll')) -ne $coreHash -or
   (FileHash (Join-Path $symbolsDirectory 'EU5AccessCore.pdb')) -ne $pdbHash){throw 'D0C4_ROOT_HISTORY_SYMBOL_PAIR_CHANGED'}
if($probeCode -ne 0){throw ('D0C4_ROOT_HISTORY_PROBE_REFUSED: '+$report)}
'D0C4_ROOT_HISTORY_REPORT '+$report
