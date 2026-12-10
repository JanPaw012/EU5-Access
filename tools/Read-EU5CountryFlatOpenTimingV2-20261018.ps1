# Diagnostic V2: unchanged guards, split stages101..106; four bounded pairs.
# No PDB, names, input, writes, game launch, installation or list opening.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$coreHash='D0C4599087F3CD7708C314A04BE1F89A931DA81BD74CAD74ADFCE848E3682C7B'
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
$probe=Join-Path $projectDirectory 'build\EU5AccessCountryFlatOpenTimingProbeV2-20261018.exe'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'COUNTRY_FLAT_OPEN_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
# Discover once and freeze the exact identity. No historical PID is reused.
$initialGames=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($initialGames.Count -ne 1){throw 'COUNTRY_FLAT_OPEN_REQUIRES_ONE_EU5'}
$expectedPid=$initialGames[0].Id
$expectedCreation=$initialGames[0].StartTime.ToFileTimeUtc()
$coreBase=$null
$coreSize=$null
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'COUNTRY_FLAT_OPEN_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'COUNTRY_FLAT_OPEN_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'COUNTRY_FLAT_OPEN_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or
           (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){throw ('COUNTRY_FLAT_OPEN_INSTALLED_FILE_MISMATCH: '+$key)}
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].ModuleMemorySize -le 0){throw 'COUNTRY_FLAT_OPEN_LOADED_CORE_MISMATCH'}
    $observedBase=$loadedCore[0].BaseAddress.ToInt64()
    $observedSize=$loadedCore[0].ModuleMemorySize
    if($null -eq $script:coreBase) {$script:coreBase=$observedBase;$script:coreSize=$observedSize}
    elseif($script:coreBase -ne $observedBase -or $script:coreSize -ne $observedSize){throw 'COUNTRY_FLAT_OPEN_LOADED_CORE_CHANGED'}
}
ConfirmSessionAndInstallation
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'COUNTRY_FLAT_OPEN_PROBE_NOT_BUILT'}
$report=Join-Path $projectDirectory ('build\reports\country-flat-open-timing-{0}-{1}-20261018-v2.txt' -f $expectedPid,$expectedCreation)
if(Test-Path -LiteralPath $report){throw 'COUNTRY_FLAT_OPEN_REPORT_ALREADY_EXISTS'}
& $probe $expectedPid $expectedCreation --flat-open-timing | Tee-Object -FilePath $report
$probeCode=$LASTEXITCODE
ConfirmSessionAndInstallation
if($probeCode -ne 0){throw ('COUNTRY_FLAT_OPEN_PROBE_REFUSED: '+$report)}
'COUNTRY_FLAT_OPEN_REPORT '+$report
