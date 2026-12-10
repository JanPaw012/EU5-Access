# One start only with fresh terminal approval (require_escalated, no prefix).
# All normal accessibility runs in own DLLs; the frame helper is bounded.
param([switch]$CheckOnly)
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
$bin = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
if (Get-Process eu5 -ErrorAction SilentlyContinue) { throw 'EU5_ALREADY_RUNNING' }
$manifest = Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$expectedExe = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$pinned = @{
    Core = '7A663CF089D8CF15625CE23B9A086CBDDC94E954AE975ACFD2AC89A924750A60'
    Proxy = '3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Controller = '598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
    License = '36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$filenames = @{
    Core = 'EU5AccessCore.dll'; Proxy = 'VERSION.dll'
    Controller = 'nvdaControllerClient.dll'; License = 'EU5Access-NVDA-license.txt'
}
if ($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or
    @($manifest.Files.PSObject.Properties).Count -ne 4 -or
    (Get-FileHash -LiteralPath (Join-Path $bin 'eu5.exe') -Algorithm SHA256).Hash -ne $expectedExe) {
    throw 'TRIAL_EXE_OR_MANIFEST_MISMATCH'
}
foreach ($name in $pinned.Keys) {
    if ($manifest.Files.$name -ne $pinned[$name] -or
        (Get-FileHash -LiteralPath (Join-Path $bin $filenames[$name]) -Algorithm SHA256).Hash -ne $pinned[$name]) {
        throw "TRIAL_BUILD_MISMATCH_$name"
    }
}
if($CheckOnly) { 'ACTIVATION_TRIAL_GUARDS_OK; no start, no helper'; return }
$steam = @(Get-Process steam -ErrorAction Stop)
if ($steam.Count -ne 1 -or -not $steam[0].Path) { throw 'STEAM_PROCESS_AMBIGUOUS' }
$reports = Join-Path $projectDirectory 'build\reports'
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$captureOut = Join-Path $reports ('achievements-capture-' + $stamp + '.out.txt')
$captureErr = Join-Path $reports ('achievements-capture-' + $stamp + '.err.txt')
$shellPath = (Get-Process -Id $PID).Path
$captureScript = Join-Path $PSScriptRoot 'Capture-EU5Frames.ps1'
$captureArguments = @('-NoProfile', '-File', ('"' + $captureScript + '"'),
    '-WaitForGameSeconds', '90', '-DurationSeconds', '180', '-CaptureAccessLogs')
$capture = Start-Process -FilePath $shellPath -ArgumentList $captureArguments -WindowStyle Hidden -PassThru -RedirectStandardOutput $captureOut -RedirectStandardError $captureErr
Write-Output ('TEMP_CAPTURE helper_pid={0} duration_seconds=180 out={1} err={2}' -f $capture.Id, $captureOut, $captureErr)
Start-Process -FilePath $steam[0].Path -ArgumentList @('-applaunch', '3450310') -WindowStyle Hidden
Write-Output ('ONE_EU5_START_REQUESTED utc={0:o}' -f [DateTime]::UtcNow)
$timer = [Diagnostics.Stopwatch]::StartNew()
while ($timer.ElapsedMilliseconds -lt 60000) {
    $game = @(Get-Process eu5 -ErrorAction SilentlyContinue)
    if ($game.Count -gt 1) { throw 'MORE_THAN_ONE_EU5_PROCESS' }
    if ($game.Count -eq 1) {
        Write-Output ('EU5_TRIAL pid={0} start_utc={1:o}' -f $game[0].Id, $game[0].StartTime.ToUniversalTime())
        return
    }
    Start-Sleep -Milliseconds 250
}
throw 'EU5_DID_NOT_APPEAR_WITHIN_ONE_MINUTE'






