# One pinned Core5860 session; numeric diagnostics only, no PDB or input.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=39928
$expectedCreation=[int64]134367591758204574
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='58606174DF2C76B80FE93538FE5919152B28ECA954195F43F7FB6AB7624C9688'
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
$probe=Join-Path $projectDirectory 'build\EU5AccessMapSurfaceGateProbe-20261018.exe'
$report=Join-Path $projectDirectory 'build\reports\map-surface-gates-39928-134367591758204574-5860-20261018.txt'
$coreBase=$null
$coreSize=$null
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'MAP_SURFACE_GATE_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'MAP_SURFACE_GATE_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'MAP_SURFACE_GATE_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'MAP_SURFACE_GATE_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or
           (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){throw ('MAP_SURFACE_GATE_INSTALLED_FILE_MISMATCH: '+$key)}
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].ModuleMemorySize -le 0){throw 'MAP_SURFACE_GATE_LOADED_CORE_MISMATCH'}
    $observedBase=$loadedCore[0].BaseAddress.ToInt64()
    $observedSize=$loadedCore[0].ModuleMemorySize
    if($null -eq $script:coreBase){$script:coreBase=$observedBase;$script:coreSize=$observedSize}
    elseif($script:coreBase -ne $observedBase -or $script:coreSize -ne $observedSize){throw 'MAP_SURFACE_GATE_LOADED_CORE_CHANGED'}
}
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'MAP_SURFACE_GATE_PROBE_NOT_BUILT'}
if(Test-Path -LiteralPath $report){throw 'MAP_SURFACE_GATE_REPORT_ALREADY_EXISTS'}
ConfirmSessionAndInstallation
$probeHash=FileHash $probe
$manifestHash=FileHash $manifestPath
# Reserve atomically: an old diagnostic report can never be overwritten.
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('MSP_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 loaded_core=1 probe_hash={4}' -f $expectedPid,$expectedCreation,$expectedExeHash,$expectedFiles.Core,$probeHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    & $probe $expectedPid $expectedCreation --surface-gates | Tee-Object -FilePath $report -Append
    $probeCode=$LASTEXITCODE
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash){throw 'MAP_SURFACE_GATE_OWN_FILES_CHANGED'}
    'MSP_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_unchanged=1' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('MAP_SURFACE_GATE_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'MAP_SURFACE_GATE_REPORT '+$report
