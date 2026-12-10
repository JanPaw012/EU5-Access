param(
    [string]$CorePath = (Join-Path $PSScriptRoot 'build\EU5AccessCore.dll'),
    [string]$ProxyPath = '',
    [switch]$CheckOnly
)
$ErrorActionPreference = 'Stop'
$bin = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$expectedExe = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$manifestPath = Join-Path $PSScriptRoot 'build\inprocess-install.json'
$destinations = @{
    Proxy = Join-Path $bin 'VERSION.dll'
    Core = Join-Path $bin 'EU5AccessCore.dll'
    Controller = Join-Path $bin 'nvdaControllerClient.dll'
    License = Join-Path $bin 'EU5Access-NVDA-license.txt'
}
function FileHash([string]$path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
if (Get-Process eu5 -ErrorAction SilentlyContinue) { throw 'Zamknij EU5 przed aktualizacją.' }
if ((FileHash (Join-Path $bin 'eu5.exe')) -ne $expectedExe) { throw 'Nieznany EXE. Aktualizacja wstrzymana.' }
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if ($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe) { throw 'Wymagana znana aktywna instalacja.' }
$keys = @($manifest.Files.PSObject.Properties.Name)
if ($keys.Count -ne 4 -or @($keys | Where-Object { -not $destinations.ContainsKey($_) }).Count) { throw 'Niepełny lub obcy manifest.' }
foreach ($name in $keys) {
    if ((FileHash $destinations[$name]) -ne $manifest.Files.$name) { throw "Zmieniony plik $name; odmowa nadpisania." }
}
$sources = @{ Core = (Resolve-Path -LiteralPath $CorePath).Path }
if ($ProxyPath) { $sources.Proxy = (Resolve-Path -LiteralPath $ProxyPath).Path }
$newHashes = @{}
$changed = @()
foreach ($name in @('Core','Proxy')) {
    if (-not $sources.ContainsKey($name)) { continue }
    $newHashes[$name] = FileHash $sources[$name]
    if ($newHashes[$name] -ne $manifest.Files.$name) { $changed += $name }
}
if (-not $changed.Count) { 'Wybrane własne DLL są już zgodne.'; return }
if ($CheckOnly) {
    'Kontrola poprawna: znany EXE i cztery własne pliki. Bez zmian instalacji.'
    foreach ($name in $changed) { "Nowy ${name}: $($newHashes[$name])" }
    return
}
$backup = Join-Path $PSScriptRoot ('build\inprocess-backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $backup -ErrorAction Stop | Out-Null
foreach ($name in $changed) {
    $backupFile = Join-Path $backup ([System.IO.Path]::GetFileName($destinations[$name]))
    Copy-Item -LiteralPath $destinations[$name] -Destination $backupFile
    if ((FileHash $backupFile) -ne $manifest.Files.$name) { throw "Niezgodna kopia wycofania: $name" }
}
Copy-Item -LiteralPath $manifestPath -Destination (Join-Path $backup 'inprocess-install.json')
if (Get-Process eu5 -ErrorAction SilentlyContinue) { throw 'EU5 uruchomiono w trakcie przygotowania; brak zmian gry.' }
try {
    foreach ($name in $changed) {
        Copy-Item -LiteralPath $sources[$name] -Destination $destinations[$name] -Force
        if ((FileHash $destinations[$name]) -ne $newHashes[$name]) { throw "Niezgodna kopia: $name" }
        $manifest.Files.$name = $newHashes[$name]
    }
    $manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifestPath -Encoding utf8
    $saved = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    foreach ($name in $changed) {
        if ($saved.Files.$name -ne $newHashes[$name]) { throw 'Błąd zapisu manifestu.' }
    }
} catch {
    foreach ($name in $changed) {
        Copy-Item -LiteralPath (Join-Path $backup ([System.IO.Path]::GetFileName($destinations[$name]))) -Destination $destinations[$name] -Force
    }
    Copy-Item -LiteralPath (Join-Path $backup 'inprocess-install.json') -Destination $manifestPath -Force
    throw
}
foreach ($name in $changed) { "Zaktualizowano własny ${name}. SHA-256: $($newHashes[$name])" }
"Kopia do wycofania: $backup"
'Wycofanie: po zamknięciu gry podaj -CorePath i, jeśli wymieniono proxy, -ProxyPath do plików z kopii.'
'Nie uruchomiono EU5 ani procesu pomocniczego.'
