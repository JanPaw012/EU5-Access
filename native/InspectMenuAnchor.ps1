param([Parameter(Mandatory=$true)][string]$Report)
$ErrorActionPreference = 'Stop'
$source = @'
using System;
using System.Runtime.InteropServices;
public static class AnchorMemory {
    [DllImport("kernel32.dll", SetLastError=true)] public static extern IntPtr OpenProcess(uint access, bool inherit, int pid);
    [DllImport("kernel32.dll", SetLastError=true)] public static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32.dll", SetLastError=true)] public static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] bytes, UIntPtr size, out UIntPtr count);
}
'@
Add-Type -TypeDefinition $source
$reportData = Get-Content -Raw -LiteralPath $Report | ConvertFrom-Json
$menu = $reportData.MenuButtons
$anchor = $menu.SettingsTextAnchor
if (-not $reportData.Complete -or -not $menu.Usable -or -not $anchor) { throw 'Raport nie zawiera kompletnej kotwicy.' }
$game = Get-Process -Id $menu.Pid -ErrorAction Stop
if ($game.StartTime.ToUniversalTime().Ticks -ne $menu.StartTicks) { throw 'Inna sesja procesu EU5.' }
$handle = [AnchorMemory]::OpenProcess(0x10, $false, [int]$menu.Pid)
if ($handle -eq [IntPtr]::Zero) { throw 'Nie można otworzyć procesu tylko do odczytu.' }
function Read-Bytes([long]$address, [int]$size) {
    $bytes = New-Object byte[] $size
    $count = [UIntPtr]::Zero
    if (-not [AnchorMemory]::ReadProcessMemory($handle, [IntPtr]::new($address), $bytes, [UIntPtr]::new([uint64]$size), [ref]$count) -or $count.ToUInt64() -ne [uint64]$size) { return $null }
    return $bytes
}
function Read-Observed([byte[]]$bytes, [int]$offset) {
    $strict = [Text.UTF8Encoding]::new($false, $true)
    $field = New-Object byte[] 16
    [Array]::Copy($bytes, $offset, $field, 0, 16)
    $zero = [Array]::IndexOf($field, [byte]0)
    $inline = $null
    if ($zero -gt 0) { try { $inline = $strict.GetString($field, 0, $zero) } catch {} }
    $pointer = [BitConverter]::ToUInt64($field, 0)
    $indirect = $null
    if ($pointer -ge 65536 -and $pointer -le 0x7fffffffffff) {
        $heap = Read-Bytes ([long]$pointer) 96
        if ($heap) {
            $end = [Array]::IndexOf($heap, [byte]0)
            if ($end -gt 0) { try { $indirect = $strict.GetString($heap, 0, $end) } catch {} }
        }
    }
    if ($null -eq $inline) { $inline = '[brak]' }
    if ($null -eq $indirect) { $indirect = '[brak]' }
    return ('inline=' + $inline + '; pośredni=' + $indirect)
}
try {
    $button = Read-Bytes ([long]$anchor.ButtonAddress) 0x1A8
    $text = Read-Bytes ([long]$anchor.TextAddress) 0x3D8
    'PID=' + $menu.Pid + '; tożsamość procesu potwierdzona'
    if ($button) {
        'Przycisk: vtable=' + ([BitConverter]::ToUInt64($button,0) -eq [uint64]$anchor.ButtonVtable) + '; rodzic=' + ([BitConverter]::ToUInt64($button,0xF0) -eq [uint64]$anchor.ButtonParent) + '; nazwa ' + (Read-Observed $button 0x198)
    } else { 'Przycisk: brak pełnego odczytu' }
    if ($text) {
        'Tekst: vtable=' + ([BitConverter]::ToUInt64($text,0) -eq [uint64]$anchor.TextVtable) + '; rodzic=' + ([BitConverter]::ToUInt64($text,0xF0) -eq [uint64]$anchor.TextParent) + '; wartość ' + (Read-Observed $text 0x3C8)
    } else { 'Tekst: brak pełnego odczytu' }
} finally { [void][AnchorMemory]::CloseHandle($handle) }
