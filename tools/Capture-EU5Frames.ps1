param(
    [ValidateRange(0, 2147483647)][int]$TargetProcessId = 0,
    [ValidateRange(1, 180)][int]$DurationSeconds = 120,
    [ValidateRange(0, 300)][int]$WaitForGameSeconds = 0,
    [switch]$Preflight,
    [switch]$CaptureAccessLogs
)

# Temporary visual diagnostic. This script never starts or controls EU5.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class Eu5CaptureNative {
    [DllImport("user32.dll", SetLastError = true)]
    public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [StructLayout(LayoutKind.Sequential)]
    public struct Point { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")]
    public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr window, out uint processId);
    [DllImport("user32.dll")]
    public static extern bool GetClientRect(IntPtr window, out Rect rectangle);
    [DllImport("user32.dll")]
    public static extern bool ClientToScreen(IntPtr window, ref Point point);
}
'@

# Capture physical client pixels, as in the validated one-shot capture helper.
# This setting is confined to this temporary diagnostic process/thread.
$previousDpi = [Eu5CaptureNative]::SetThreadDpiAwarenessContext([IntPtr]::new(-4))
if ($previousDpi -eq [IntPtr]::Zero) { throw 'DPI_AWARENESS_UNAVAILABLE' }

function Get-ForegroundOwner {
    $window = [Eu5CaptureNative]::GetForegroundWindow()
    $owner = [uint32]0
    if ($window -ne [IntPtr]::Zero) {
        [void][Eu5CaptureNative]::GetWindowThreadProcessId($window, [ref]$owner)
    }
    return [pscustomobject]@{ Window = $window; ProcessId = $owner }
}

if ($Preflight) {
    if ($TargetProcessId -ne 0 -or $WaitForGameSeconds -ne 0) {
        throw 'Tryb Preflight nie przyjmuje identyfikatora procesu ani oczekiwania.'
    }
    $bounds = [System.Windows.Forms.SystemInformation]::VirtualScreen
    if ($bounds.Width -le 0 -or $bounds.Height -le 0) { throw 'PREFLIGHT_SCREEN_UNAVAILABLE' }
    $bitmap = [System.Drawing.Bitmap]::new(1, 1)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
        # One pixel is held only in memory; Preflight writes no files.
        $graphics.CopyFromScreen($bounds.X, $bounds.Y, 0, 0, $bitmap.Size)
    } finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
    $owner = Get-ForegroundOwner
    if ($owner.Window -eq [IntPtr]::Zero -or $owner.ProcessId -eq 0) {
        throw 'PREFLIGHT_FOREGROUND_UNAVAILABLE'
    }
    Write-Output ('CAPTURE_OK foreground_pid={0} virtual_screen={1},{2},{3},{4}' -f
        $owner.ProcessId, $bounds.X, $bounds.Y, $bounds.Width, $bounds.Height)
    return
}

if ($WaitForGameSeconds -gt 0) {
    if ($TargetProcessId -ne 0) { throw 'Podaj PID albo -WaitForGameSeconds, nie oba.' }
    $waitTimer = [Diagnostics.Stopwatch]::StartNew()
    while ($waitTimer.ElapsedMilliseconds -lt ($WaitForGameSeconds * 1000L)) {
        $candidates = @(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
        if ($candidates.Count -gt 1) { throw 'MORE_THAN_ONE_EU5_PROCESS' }
        if ($candidates.Count -eq 1) {
            $TargetProcessId = $candidates[0].Id
            break
        }
        Start-Sleep -Milliseconds 250
    }
    $waitTimer.Stop()
    if ($TargetProcessId -eq 0) { throw 'WAIT_FOR_EU5_TIMEOUT' }
}
if ($TargetProcessId -le 0) {
    throw 'Podaj -TargetProcessId, -WaitForGameSeconds albo -Preflight.'
}
$game = Get-Process -Id $TargetProcessId -ErrorAction Stop
if ($game.ProcessName -ine 'eu5') { throw 'TARGET_IS_NOT_EU5' }
$creationFiletime = $game.StartTime.ToFileTimeUtc()
Write-Output ('EU5_CAPTURE_TARGET pid={0} creation_filetime_utc={1}' -f
    $TargetProcessId, $creationFiletime)

$reports = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\build\reports'))
if (-not (Test-Path -LiteralPath $reports -PathType Container)) {
    throw 'Brak katalogu build/reports.'
}
$startedUtc = [DateTime]::UtcNow
$folderName = 'eu5-frames-{0}-{1}-{2}' -f $TargetProcessId, $creationFiletime,
    $startedUtc.ToString('yyyyMMdd-HHmmss-fff', [Globalization.CultureInfo]::InvariantCulture)
$folder = Join-Path $reports $folderName
[void](New-Item -ItemType Directory -Path $folder -ErrorAction Stop)
$logPath = Join-Path $folder 'frames.tsv'
$jpegCodec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |
    Where-Object { $_.MimeType -eq 'image/jpeg' } | Select-Object -First 1
if (-not $jpegCodec) { throw 'JPEG_ENCODER_UNAVAILABLE' }
$encoderParameters = [System.Drawing.Imaging.EncoderParameters]::new(1)
$encoderParameters.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new(
    [System.Drawing.Imaging.Encoder]::Quality, [long]90)
$writer = [System.IO.StreamWriter]::new($logPath, $false, [System.Text.UTF8Encoding]::new($false))
$writer.AutoFlush = $true
$writer.WriteLine(('# target_pid={0} creation_filetime_utc={1} duration_seconds={2} max_bytes=268435456 frame_interval_ms=1000 client_area_only=true format=jpeg quality=90' -f
    $TargetProcessId, $creationFiletime, $DurationSeconds))
$writer.WriteLine('utc_before\tutc_after\telapsed_ms\tforeground_pid\tstatus\tfilename\tbytes\tx\ty\twidth\theight\tdetail'.Replace('\t', "`t"))

$maxBytes = 256MB
$maxPixels = 16777216L
$savedBytes = [long]0
$savedFrames = 0
$sample = 0
$stopReason = 'duration_limit'
$timer = [Diagnostics.Stopwatch]::StartNew()
try {
    while ($timer.ElapsedMilliseconds -lt ($DurationSeconds * 1000L) -and $sample -lt 180) {
        $before = [DateTime]::UtcNow
        $elapsed = $timer.ElapsedMilliseconds
        $nextCaptureMs = $elapsed + 1000L
        $after = $before
        $foreground = Get-ForegroundOwner
        $status = 'skipped'
        $detail = ''
        $name = ''
        $size = [long]0
        $area = [System.Drawing.Rectangle]::Empty
        try {
            $current = Get-Process -Id $TargetProcessId -ErrorAction Stop
            if ($current.ProcessName -ine 'eu5' -or
                $current.StartTime.ToFileTimeUtc() -ne $creationFiletime) {
                $status = 'target_identity_changed'
                $stopReason = $status
            } elseif ($foreground.Window -eq [IntPtr]::Zero -or $foreground.ProcessId -eq 0) {
                $status = 'foreground_unavailable'
            } elseif ($foreground.ProcessId -ne $TargetProcessId) {
                $status = 'other_foreground'
            } else {
                $client = [Eu5CaptureNative+Rect]::new()
                $origin = [Eu5CaptureNative+Point]::new()
                if (-not [Eu5CaptureNative]::GetClientRect($foreground.Window, [ref]$client) -or
                    -not [Eu5CaptureNative]::ClientToScreen($foreground.Window, [ref]$origin)) {
                    $status = 'client_bounds_unavailable'
                } else {
                    $windowArea = [System.Drawing.Rectangle]::FromLTRB(
                        $origin.X, $origin.Y,
                        $origin.X + $client.Right - $client.Left,
                        $origin.Y + $client.Bottom - $client.Top)
                    $area = [System.Drawing.Rectangle]::Intersect(
                        $windowArea, [System.Windows.Forms.SystemInformation]::VirtualScreen)
                    if ($area.Width -lt 32 -or $area.Height -lt 32 -or
                        ([long]$area.Width * $area.Height) -gt $maxPixels) {
                        $status = 'invalid_or_too_large_client_area'
                    } else {
                        $name = '{0:D3}-{1}.jpg' -f $sample,
                            $before.ToString('yyyyMMdd-HHmmss-fff', [Globalization.CultureInfo]::InvariantCulture)
                        $path = Join-Path $folder $name
                        $bitmap = [System.Drawing.Bitmap]::new($area.Width, $area.Height)
                        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
                        try {
                            $graphics.CopyFromScreen($area.X, $area.Y, 0, 0, $bitmap.Size)
                            $after = [DateTime]::UtcNow
                            $bitmap.Save($path, $jpegCodec, $encoderParameters)
                        } finally {
                            $graphics.Dispose()
                            $bitmap.Dispose()
                        }
                        $size = ([System.IO.FileInfo]::new($path)).Length
                        if ($savedBytes + $size -gt $maxBytes) {
                            Remove-Item -LiteralPath $path -Force
                            $name = ''
                            $size = 0
                            $status = 'disk_limit'
                            $stopReason = $status
                        } else {
                            $savedBytes += $size
                            ++$savedFrames
                            $status = 'saved'
                        }
                    }
                }
            }
        } catch [Microsoft.PowerShell.Commands.ProcessCommandException] {
            $status = 'target_exited'
            $stopReason = $status
        } catch {
            $status = 'capture_error'
            $detail = $_.Exception.Message.Replace("`t", ' ').Replace("`r", ' ').Replace("`n", ' ')
            $stopReason = $status
            if ($name) {
                $partial = Join-Path $folder $name
                if (Test-Path -LiteralPath $partial -PathType Leaf) {
                    Remove-Item -LiteralPath $partial -Force
                }
                $name = ''
            }
        }
        $writer.WriteLine((('{0:o}' + "`t" + '{1:o}' + "`t" + '{2}' + "`t" + '{3}' + "`t" +
            '{4}' + "`t" + '{5}' + "`t" + '{6}' + "`t" + '{7}' + "`t" + '{8}' +
            "`t" + '{9}' + "`t" + '{10}' + "`t" + '{11}') -f
            $before, $after, $elapsed, $foreground.ProcessId, $status, $name, $size,
            $area.X, $area.Y, $area.Width, $area.Height, $detail))
        ++$sample
        if ($stopReason -ne 'duration_limit') { break }
        $remaining = $nextCaptureMs - $timer.ElapsedMilliseconds
        if ($remaining -gt 0) { Start-Sleep -Milliseconds ([int]$remaining) }
    }
} finally {
    $timer.Stop()
    $writer.Dispose()
    $encoderParameters.Dispose()
}

Write-Output ('CAPTURE_DONE reason={0} saved_frames={1} saved_bytes={2} samples={3} manifest={4}' -f
    $stopReason, $savedFrames, $savedBytes, $sample, $logPath)
if ($CaptureAccessLogs) {
    # Only the three own per-PID diagnostic logs; copy after capture, not during
    # startup. No source writes and no general desktop/user-file collection.
    $accessLogDirectory = Join-Path $env:LOCALAPPDATA 'EU5Access'
    foreach ($accessLogName in @("startup-$TargetProcessId.txt", "menu-discovery-$TargetProcessId.txt", "activation-$TargetProcessId.txt")) {
        try {
            $accessLogSource = Join-Path $accessLogDirectory $accessLogName
            if (Test-Path -LiteralPath $accessLogSource -PathType Leaf) {
                Copy-Item -LiteralPath $accessLogSource -Destination (Join-Path $folder $accessLogName)
                Write-Output ("ACCESS_LOG_COPY filename=$accessLogName")
            } else {
                Write-Output ("ACCESS_LOG_MISSING filename=$accessLogName")
            }
        } catch {
            Write-Output ("ACCESS_LOG_COPY_FAILED filename=$accessLogName")
        }
    }
}
if ($stopReason -eq 'capture_error' -or $savedFrames -eq 0) {
    throw 'NO_USABLE_EU5_FRAMES'
}
