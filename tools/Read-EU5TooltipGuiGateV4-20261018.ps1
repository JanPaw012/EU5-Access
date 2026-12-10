# Exact Start37/AEFF. PDB-free pure metadata; does not wait for or focus EU5.
# One hidden bounded read-only helper; never starts the game or sends input.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedPid=40996
$expectedCreation=[int64]134368200738531885
$expectedCoreBase=[int64]140713219588096
$expectedCoreSize=8429568
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='AEFF853F24E0225D15AABA4E89C20D7D063520C5B7FA94A73961CC9FBDC8DC5B'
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
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-selection-rules-AEFF853F24E0.dll'
$probe=Join-Path $projectDirectory 'build\EU5AccessTooltipGuiGateProbeV4-20261018.exe'
$report=Join-Path $projectDirectory 'build\reports\tooltip-gui-gate-v4-40996-134368200738531885-AEFF-20261018.txt'
$rawOutput=$report+'.stdout'
$rawError=$report+'.stderr'
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'TOOLTIP_GUI_GATE_V4_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'TOOLTIP_GUI_GATE_V4_SESSION_MISMATCH'}
    $game=$games[0]
    if($game.MainModule.FileName -ne $expectedExe -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'TOOLTIP_GUI_GATE_V4_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'TOOLTIP_GUI_GATE_V4_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or
           (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){throw ('TOOLTIP_GUI_GATE_V4_INSTALLED_FILE_MISMATCH: '+$key)}
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'TOOLTIP_GUI_GATE_V4_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'TOOLTIP_GUI_GATE_V4_ARCHIVE_CORE_MISMATCH'}
}
if(-not(Test-Path -LiteralPath $probe -PathType Leaf)){throw 'TOOLTIP_GUI_GATE_V4_PROBE_NOT_BUILT'}
if((Test-Path -LiteralPath $report) -or (Test-Path -LiteralPath $rawOutput) -or
   (Test-Path -LiteralPath $rawError)){throw 'TOOLTIP_GUI_GATE_V4_REPORT_ALREADY_EXISTS'}
ConfirmSessionAndInstallation
$probeHash=FileHash $probe
$manifestHash=FileHash $manifestPath
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('GUI4_WRAPPER_PRE session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 own_dll_hash={0} probe_hash={1} pdb=0 foreground_proof=0' -f $expectedFiles.Core,$probeHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
$probeCode=$null
try {
    $child=Start-Process -FilePath $probe -ArgumentList @($expectedPid,$expectedCreation,'--gui-gate-v4') -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $rawOutput -RedirectStandardError $rawError
    $probeCode=$child.ExitCode
    Get-Content -LiteralPath $rawOutput | Tee-Object -FilePath $report -Append
    if((Get-Item -LiteralPath $rawError).Length){throw 'TOOLTIP_GUI_GATE_V4_STDERR_PRESENT'}
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $probe) -ne $probeHash){throw 'TOOLTIP_GUI_GATE_V4_OWN_FILES_CHANGED'}
    'GUI4_WRAPPER_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 own_core=1 pdb=0' | Out-File -LiteralPath $report -Encoding utf8 -Append
}
if($probeCode -ne 0){throw ('TOOLTIP_GUI_GATE_V4_PROBE_REFUSED: '+$probeCode+'; '+$report)}
'TOOLTIP_GUI_GATE_V4_REPORT '+$report
