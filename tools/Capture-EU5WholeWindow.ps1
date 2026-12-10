param(
    [Parameter(Mandatory = $true)]
    [ValidateRange(1, 2147483647)][int]$TargetProcessId
)

# One-shot diagnostic: ask Windows to render the complete EU5 client area.
# PrintWindow may return a blank image for DX12; a successful API call is not
# evidence that the image is complete or current. Inspect the PNG before use.
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class Eu5WholeCaptureNative {
    [StructLayout(LayoutKind.Sequential)]
    public struct Point { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll", SetLastError = true)]
    public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [DllImport("user32.dll")]
    public static extern int GetSystemMetrics(int index);
    [DllImport("user32.dll")]
    public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr window, out uint processId);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool GetClientRect(IntPtr window, out Rect rectangle);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool ClientToScreen(IntPtr window, ref Point point);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool PrintWindow(IntPtr window, IntPtr hdc, uint flags);
}
'@
# Windows may expose a 3200x2000 physical desktop as 1600x1000 to an
# unaware PowerShell thread. Apply per-monitor DPI awareness before any
# screen or window geometry calls, or the image captures only a quadrant.
$previousDpi = [Eu5WholeCaptureNative]::SetThreadDpiAwarenessContext([IntPtr]::new(-4))
if ($previousDpi -eq [IntPtr]::Zero) { throw 'DPI_AWARENESS_UNAVAILABLE' }
Add-Type -AssemblyName System.Drawing

$game = Get-Process -Id $TargetProcessId -ErrorAction Stop
if ($game.ProcessName -ine 'eu5') { throw 'TARGET_IS_NOT_EU5' }
$creationFiletime = $game.StartTime.ToFileTimeUtc()
$window = $game.MainWindowHandle
if ($window -eq [IntPtr]::Zero) { throw 'EU5_WINDOW_UNAVAILABLE' }
$client = [Eu5WholeCaptureNative+Rect]::new()
if (-not [Eu5WholeCaptureNative]::GetClientRect($window, [ref]$client)) {
    throw 'EU5_CLIENT_RECT_UNAVAILABLE'
}
$width = $client.Right - $client.Left
$height = $client.Bottom - $client.Top
if ($width -lt 32 -or $height -lt 32 -or
    ([long]$width * $height) -gt 16777216L) {
    throw "EU5_CLIENT_RECT_INVALID: ${width}x${height}"
}
Write-Output ('WHOLE_WINDOW_TARGET pid={0} creation_filetime_utc={1} client={2}x{3}' -f
    $TargetProcessId, $creationFiletime, $width, $height)
$screenWidth = [Eu5WholeCaptureNative]::GetSystemMetrics(0)
$screenHeight = [Eu5WholeCaptureNative]::GetSystemMetrics(1)
Write-Output ('PHYSICAL_SCREEN size={0}x{1}' -f $screenWidth, $screenHeight)

$reports = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\build\reports'))
if (-not (Test-Path -LiteralPath $reports -PathType Container)) {
    throw 'REPORTS_DIRECTORY_MISSING'
}
$started = [DateTime]::UtcNow
$name = 'eu5-whole-window-{0}-{1}-{2}.png' -f $TargetProcessId,
    $creationFiletime,
    $started.ToString('yyyyMMdd-HHmmss-fff', [Globalization.CultureInfo]::InvariantCulture)
$path = Join-Path $reports $name
$bitmap = [System.Drawing.Bitmap]::new($width, $height)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$hdc = [IntPtr]::Zero
$succeeded = $false
try {
    $hdc = $graphics.GetHdc()
    try {
        $succeeded = [Eu5WholeCaptureNative]::PrintWindow($window, $hdc, 3u)
    } finally {
        $graphics.ReleaseHdc($hdc)
        $hdc = [IntPtr]::Zero
    }
    if (-not $succeeded) { throw 'PRINT_WINDOW_FAILED' }
    $bitmap.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    $graphics.Dispose()
    $bitmap.Dispose()
}
$finished = [DateTime]::UtcNow
Write-Output ('WHOLE_WINDOW_SAVED pid={0} creation_filetime_utc={1} window=0x{2:X} size={3}x{4} utc_before={5:o} utc_after={6:o} path={7} image_unverified=true' -f
    $TargetProcessId, $creationFiletime, $window.ToInt64(), $width, $height,
    $started, $finished, $path)

# When EU5 owns the foreground and the complete client fits on the physical
# desktop, also save the independent direct-screen image for verification.
$foreground = [Eu5WholeCaptureNative]::GetForegroundWindow()
$foregroundPid = [uint32]0
if ($foreground -ne [IntPtr]::Zero) {
    [void][Eu5WholeCaptureNative]::GetWindowThreadProcessId($foreground, [ref]$foregroundPid)
}
$origin = [Eu5WholeCaptureNative+Point]::new()
if ($foregroundPid -eq $TargetProcessId -and
    [Eu5WholeCaptureNative]::ClientToScreen($window, [ref]$origin) -and
    $origin.X -ge 0 -and $origin.Y -ge 0 -and
    ($origin.X + $width) -le $screenWidth -and
    ($origin.Y + $height) -le $screenHeight) {
    $screenPath = [System.IO.Path]::ChangeExtension($path, '.screen.png')
    $screenBitmap = [System.Drawing.Bitmap]::new($width, $height)
    $screenGraphics = [System.Drawing.Graphics]::FromImage($screenBitmap)
    try {
        $screenGraphics.CopyFromScreen($origin.X, $origin.Y, 0, 0,
            $screenBitmap.Size)
        $screenBitmap.Save($screenPath, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $screenGraphics.Dispose()
        $screenBitmap.Dispose()
    }
    Write-Output ('SCREEN_IMAGE_SAVED foreground_pid={0} path={1}' -f
        $foregroundPid, $screenPath)
} else {
    Write-Output ('SCREEN_IMAGE_SKIPPED foreground_pid={0} origin={1},{2}' -f
        $foregroundPid, $origin.X, $origin.Y)
}
