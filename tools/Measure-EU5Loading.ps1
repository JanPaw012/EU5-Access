param(
    [ValidateRange(1, 300)][int]$WaitForGameSeconds = 300,
    [ValidateRange(1, 180)][int]$DurationSeconds = 180
)

# Read-only diagnostic coordinator. It never starts EU5.
$ErrorActionPreference = 'Stop'
$root = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$probePath = Join-Path $root 'build\EU5AccessRootProbe.exe'
$capturePath = Join-Path $PSScriptRoot 'Capture-EU5Frames.ps1'
$reports = Join-Path $root 'build\reports'
foreach ($path in @($probePath, $capturePath, $reports)) {
    if (-not (Test-Path -LiteralPath $path)) { throw "MISSING_DIAGNOSTIC_PATH: $path" }
}

$timer = [Diagnostics.Stopwatch]::StartNew()
$game = $null
while ($timer.ElapsedMilliseconds -lt ($WaitForGameSeconds * 1000L)) {
    $candidates = @(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
    if ($candidates.Count -gt 1) { throw 'MORE_THAN_ONE_EU5_PROCESS' }
    if ($candidates.Count -eq 1) {
        $game = $candidates[0]
        break
    }
    Start-Sleep -Milliseconds 250
}
$timer.Stop()
if ($null -eq $game) { throw 'WAIT_FOR_EU5_TIMEOUT' }
if ($game.ProcessName -ine 'eu5') { throw 'TARGET_IS_NOT_EU5' }
$creationFiletime = $game.StartTime.ToFileTimeUtc()
$pidNumber = $game.Id
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff', [Globalization.CultureInfo]::InvariantCulture)
$probeOut = Join-Path $reports ("eu5-measure-probe-{0}-{1}.out.txt" -f $pidNumber, $stamp)
$probeErr = Join-Path $reports ("eu5-measure-probe-{0}-{1}.err.txt" -f $pidNumber, $stamp)
$captureOut = Join-Path $reports ("eu5-measure-capture-{0}-{1}.out.txt" -f $pidNumber, $stamp)
$captureErr = Join-Path $reports ("eu5-measure-capture-{0}-{1}.err.txt" -f $pidNumber, $stamp)
$durationMs = $DurationSeconds * 1000
Write-Output ("MEASUREMENT_TARGET pid={0} creation_filetime_utc={1} probe_ms={2}" -f
    $pidNumber, $creationFiletime, $durationMs)

# Start the visual trace first, while the executable image is still mapping.
$pwshPath = Join-Path $PSHOME 'pwsh.exe'
$capture = Start-Process -FilePath $pwshPath -ArgumentList @(
    '-NoProfile', '-File', ('"' + $capturePath + '"'),
    '-TargetProcessId', [string]$pidNumber,
    '-DurationSeconds', [string]$DurationSeconds) -WorkingDirectory $root `
    -WindowStyle Hidden -PassThru -RedirectStandardOutput $captureOut -RedirectStandardError $captureErr
# Let the image module finish mapping before the probe enumerates its sections.
Start-Sleep -Seconds 2
$capture.Refresh()
if ($capture.HasExited) {
    throw "CAPTURE_EARLY_EXIT: $captureErr"
}
$game = Get-Process -Id $pidNumber -ErrorAction Stop
if ($game.ProcessName -ine 'eu5' -or $game.StartTime.ToFileTimeUtc() -ne $creationFiletime) {
    throw 'TARGET_IDENTITY_CHANGED_BEFORE_PROBE'
}
$probe = Start-Process -FilePath $probePath -ArgumentList @(
    [string]$pidNumber, [string]$creationFiletime, [string]$durationMs, '500') -WorkingDirectory $root `
    -WindowStyle Hidden -PassThru -RedirectStandardOutput $probeOut -RedirectStandardError $probeErr

# Both diagnostics have the same bounded duration. Allow a short flush margin.
if (-not $probe.WaitForExit($durationMs + 15000)) {
    Write-Output 'PROBE_OVERRAN_DURATION'
    Stop-Process -Id $probe.Id -ErrorAction SilentlyContinue
    throw 'READ_ONLY_PROBE_TIMEOUT'
}
$probe.Refresh()
Write-Output ("PROBE_EXIT={0} STDOUT={1} STDERR={2}" -f
    $probe.ExitCode, $probeOut, $probeErr)
if (-not $capture.WaitForExit(15000)) {
    Write-Output 'CAPTURE_OVERRAN_DURATION'
    Stop-Process -Id $capture.Id -ErrorAction SilentlyContinue
    throw 'CAPTURE_TIMEOUT'
}
$capture.Refresh()
Write-Output ("CAPTURE_EXIT={0} STDOUT={1} STDERR={2}" -f
    $capture.ExitCode, $captureOut, $captureErr)
if ($probe.ExitCode -ne 0) { throw 'READ_ONLY_PROBE_FAILED' }
if ($capture.ExitCode -ne 0) { throw 'CAPTURE_FAILED' }
