# One supervised trial. The assistant must invoke this only with fresh terminal
# approval (require_escalated, no prefix rule). Does not install/update anything.
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
$bin = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
if (Get-Process eu5 -ErrorAction SilentlyContinue) { throw 'EU5_ALREADY_RUNNING' }
$manifest = Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$expectedExe = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedCore = '01840DEEE7E497573C0752CA00E17CDC3BA5EA18AB37068F2AEF99D632FA0902'
if ($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or
    $manifest.Files.Core -ne $expectedCore -or
    (Get-FileHash -LiteralPath (Join-Path $bin 'eu5.exe') -Algorithm SHA256).Hash -ne $expectedExe -or
    (Get-FileHash -LiteralPath (Join-Path $bin 'EU5AccessCore.dll') -Algorithm SHA256).Hash -ne $expectedCore) {
    throw 'TRIAL_BUILD_MISMATCH'
}
$steam = @(Get-Process steam -ErrorAction Stop)
if ($steam.Count -ne 1 -or -not $steam[0].Path) { throw 'STEAM_PROCESS_AMBIGUOUS' }
$reports = Join-Path $projectDirectory 'build\reports'
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$captureOut = Join-Path $reports ('root-retry-capture-' + $stamp + '.out.txt')
$captureErr = Join-Path $reports ('root-retry-capture-' + $stamp + '.err.txt')
$shellPath = (Get-Process -Id $PID).Path
$captureScript = Join-Path $PSScriptRoot 'Capture-EU5Frames.ps1'
$captureArguments = @('-NoProfile', '-File', ('"' + $captureScript + '"'),
    '-WaitForGameSeconds', '90', '-DurationSeconds', '120')
$capture = Start-Process -FilePath $shellPath -ArgumentList $captureArguments -WindowStyle Hidden -PassThru -RedirectStandardOutput $captureOut -RedirectStandardError $captureErr
Write-Output ('TEMP_CAPTURE helper_pid={0} duration_seconds=120 out={1} err={2}' -f $capture.Id, $captureOut, $captureErr)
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
