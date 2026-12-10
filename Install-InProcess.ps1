param(
    [ValidateSet('Passive','Active','Remove')][string]$Mode = 'Passive'
)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$bin = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$gameExe = Join-Path $bin 'eu5.exe'
$manifestPath = Join-Path $projectRoot 'build\inprocess-install.json'
$expectedExe = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$sources = @{
    Passive = Join-Path $projectRoot 'build\EU5AccessVersionPassive.dll'
    Active = Join-Path $projectRoot 'build\EU5AccessVersionActive.dll'
    Core = Join-Path $projectRoot 'build\EU5AccessCore.dll'
    Controller = Join-Path $projectRoot 'build\third_party\nvda-controller-client-2026.2\x64\nvdaControllerClient.dll'
    License = Join-Path $projectRoot 'build\third_party\nvda-controller-client-2026.2\license.txt'
}
$destinations = @{
    Proxy = Join-Path $bin 'VERSION.dll'
    Core = Join-Path $bin 'EU5AccessCore.dll'
    Controller = Join-Path $bin 'nvdaControllerClient.dll'
    License = Join-Path $bin 'EU5Access-NVDA-license.txt'
}
function FileHash([string]$path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
function VerifyOwned($manifest) {
    foreach ($name in $manifest.Files.PSObject.Properties.Name) {
        if (-not $destinations.ContainsKey($name)) { throw "Nieznany wpis manifestu: $name" }
        $path = $destinations[$name]
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Brak własnego pliku: $path" }
        if ((FileHash $path) -ne $manifest.Files.$name) { throw "Zmieniony plik; odmowa nadpisania: $path" }
    }
}
if (-not (Test-Path -LiteralPath $gameExe -PathType Leaf)) { throw "Nie znaleziono EU5: $gameExe" }
if ((Get-Process eu5 -ErrorAction SilentlyContinue)) { throw 'Zamknij EU5 przed zmianą plików.' }
$manifest = if (Test-Path -LiteralPath $manifestPath) { Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json } else { $null }
if ($Mode -eq 'Remove') {
    if (-not $manifest) { 'Brak własnej instalacji do usunięcia.'; return }
    VerifyOwned $manifest
    foreach ($name in $manifest.Files.PSObject.Properties.Name) {
        Remove-Item -LiteralPath $destinations[$name]
    }
    Remove-Item -LiteralPath $manifestPath
    'Usunięto wyłącznie pliki EU5 Access z katalogu gry.'
    return
}
if ((FileHash $gameExe) -ne $expectedExe) { throw 'Inny SHA-256 eu5.exe; instalator nie zna tej wersji.' }
foreach ($source in $sources.Values) {
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Brak pliku do instalacji: $source" }
}
if ($Mode -eq 'Passive') {
    if ($manifest) { throw 'Własne proxy jest już zainstalowane. Najpierw je wycofaj.' }
    foreach ($destination in $destinations.Values) {
        if (Test-Path -LiteralPath $destination) { throw "Kolizja z istniejącym plikiem: $destination" }
    }
    try {
        Copy-Item -LiteralPath $sources.Passive -Destination $destinations.Proxy
        if ((FileHash $destinations.Proxy) -ne (FileHash $sources.Passive)) { throw 'Nie zgadza się kopia pasywnego proxy.' }
        [pscustomobject]@{ Mode='Passive'; ExeHash=$expectedExe; Files=[pscustomobject]@{Proxy=(FileHash $destinations.Proxy)} } |
            ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifestPath -Encoding utf8
    } catch {
        if ((Test-Path -LiteralPath $destinations.Proxy) -and
            (FileHash $destinations.Proxy) -eq (FileHash $sources.Passive)) {
            Remove-Item -LiteralPath $destinations.Proxy
        }
        throw
    }
    'Zainstalowano pasywne VERSION.dll. Nie ma skanu, mowy ani zewnętrznego procesu.'
    return
}
if (-not $manifest -or $manifest.Mode -ne 'Passive') { throw 'Aktywuj dopiero po teście startu z własnym pasywnym proxy.' }
VerifyOwned $manifest
foreach ($name in @('Core','Controller','License')) {
    if (Test-Path -LiteralPath $destinations[$name]) { throw "Kolizja z istniejącym plikiem: $($destinations[$name])" }
}
try {
    Copy-Item -LiteralPath $sources.Core -Destination $destinations.Core
    Copy-Item -LiteralPath $sources.Controller -Destination $destinations.Controller
    Copy-Item -LiteralPath $sources.License -Destination $destinations.License
    foreach ($name in @('Core','Controller','License')) {
        if ((FileHash $destinations[$name]) -ne (FileHash $sources[$name])) { throw "Błąd kopii: $name" }
    }
    Copy-Item -LiteralPath $sources.Active -Destination $destinations.Proxy -Force
    if ((FileHash $destinations.Proxy) -ne (FileHash $sources.Active)) { throw 'Nie zgadza się aktywne proxy.' }
    [pscustomobject]@{
        Mode='Active'; ExeHash=$expectedExe
        Files=[pscustomobject]@{
            Proxy=(FileHash $destinations.Proxy)
            Core=(FileHash $destinations.Core)
            Controller=(FileHash $destinations.Controller)
            License=(FileHash $destinations.License)
        }
    } | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifestPath -Encoding utf8
} catch {
    if ((Test-Path -LiteralPath $destinations.Proxy) -and
        (FileHash $destinations.Proxy) -eq (FileHash $sources.Active)) {
        Copy-Item -LiteralPath $sources.Passive -Destination $destinations.Proxy -Force
    }
    foreach ($name in @('Core','Controller','License')) {
        if ((Test-Path -LiteralPath $destinations[$name]) -and
            (FileHash $destinations[$name]) -eq (FileHash $sources[$name])) {
            Remove-Item -LiteralPath $destinations[$name]
        }
    }
    throw
}
'Zainstalowano wyłącznie DLL działające w eu5.exe. Żaden proces pomocniczy nie jest uruchamiany.'
