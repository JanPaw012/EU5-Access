param(
    [Parameter(Mandatory = $true)][string]$Path,
    [switch]$NoOpen
)

$source = (Resolve-Path -LiteralPath $Path).Path
$raw = [System.IO.File]::ReadAllBytes($source)
$skip = 0
if ($raw.Length -ge 3 -and $raw[0] -eq 0xEF -and $raw[1] -eq 0xBB -and $raw[2] -eq 0xBF) {
    $skip = 3
}
$utf8 = [System.Text.UTF8Encoding]::new($false, $true)
$content = $utf8.GetString($raw, $skip, $raw.Length - $skip)
$name = [System.IO.Path]::GetFileNameWithoutExtension($source)
$view = Join-Path ([System.IO.Path]::GetDirectoryName($source)) ($name + '-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-notatnik.txt')
$utf16 = [System.Text.Encoding]::Unicode
$bom = $utf16.GetPreamble()
$body = $utf16.GetBytes($content)
$bytes = New-Object byte[] ($bom.Length + $body.Length)
[System.Array]::Copy($bom, 0, $bytes, 0, $bom.Length)
[System.Array]::Copy($body, 0, $bytes, $bom.Length, $body.Length)
[System.IO.File]::WriteAllBytes($view, $bytes)
if (-not $NoOpen) {
    Start-Process -FilePath "$env:SystemRoot\System32\notepad.exe" -ArgumentList ('"' + $view + '"') -WindowStyle Normal
}
Write-Output $view
