param([switch]$Remove)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$gameBin = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$gameExe = Join-Path $gameBin 'eu5.exe'
$gameHash = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$sourceProxy = Join-Path $projectRoot 'build\Eu5VersionProxy.dll'
$autoHostPath = Join-Path $projectRoot 'build\EU5AccessAutoHost.exe'
$installedProxy = Join-Path $gameBin 'VERSION.dll'
$installedIni = Join-Path $gameBin 'EU5AccessAutostart.ini'
$manifest = Join-Path $projectRoot 'build\autostart-install.json'
$expectedIni = "[EU5Access]`r`nHost=$autoHostPath`r`n"

if (-not (Test-Path -LiteralPath $gameExe -PathType Leaf)) { throw 'Nie znaleziono eu5.exe w sprawdzonej instalacji.' }
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $gameExe).Hash -ne $gameHash) { throw 'Wersja eu5.exe zmieniła się; nie modyfikuję instalacji.' }

if ($Remove) {
    if (Get-Process -Name eu5 -ErrorAction SilentlyContinue) { throw 'Zamknij EU5 przed wycofaniem automatycznego ładowania.' }
    if (-not (Test-Path -LiteralPath $manifest)) { throw 'Brak manifestu własnej instalacji; niczego nie usuwam.' }
    $saved = Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json
    if ($saved.Proxy -ne $installedProxy -or $saved.Ini -ne $installedIni) { throw 'Manifest nie wskazuje sprawdzonych ścieżek.' }
    if (Test-Path -LiteralPath $installedProxy) {
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $installedProxy).Hash -ne $saved.ProxyHash) { throw 'VERSION.dll zmieniła się; niczego nie usuwam.' }
    }
    if (Test-Path -LiteralPath $installedIni) {
        if ([IO.File]::ReadAllText($installedIni, [Text.Encoding]::Unicode) -ne $expectedIni) { throw 'Plik konfiguracji zmienił się; niczego nie usuwam.' }
    }
    if (Test-Path -LiteralPath $installedProxy) { Remove-Item -LiteralPath $installedProxy }
    if (Test-Path -LiteralPath $installedIni) { Remove-Item -LiteralPath $installedIni }
    Remove-Item -LiteralPath $manifest
    'Wycofano własny proxy i konfigurację; pliki gry pozostały bez zmian.'
    return
}

if (-not (Test-Path -LiteralPath $sourceProxy -PathType Leaf) -or -not (Test-Path -LiteralPath $autoHostPath -PathType Leaf)) { throw 'Najpierw zbuduj proxy i host.' }
if (Test-Path -LiteralPath $installedProxy) { throw 'W instalacji istnieje VERSION.dll; nie nadpisuję tego pliku.' }
if (Test-Path -LiteralPath $installedIni) { throw 'W instalacji istnieje EU5AccessAutostart.ini; nie nadpisuję tego pliku.' }
$proxyHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $sourceProxy).Hash
[IO.File]::WriteAllText($installedIni, $expectedIni, [Text.Encoding]::Unicode)
try {
    Copy-Item -LiteralPath $sourceProxy -Destination $installedProxy
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $installedProxy).Hash -ne $proxyHash) { throw 'Kopia proxy ma inny SHA-256.' }
    [pscustomobject]@{ Proxy=$installedProxy; Ini=$installedIni; ProxyHash=$proxyHash; GameHash=$gameHash; InstalledUtc=[DateTime]::UtcNow.ToString('o') } |
        ConvertTo-Json | Set-Content -LiteralPath $manifest -Encoding UTF8
    'Zainstalowano automatyczny start EU5 Access dla następnego uruchomienia gry. Bez zastępowania plików gry.'
} catch {
    if (Test-Path -LiteralPath $installedProxy) {
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $installedProxy).Hash -eq $proxyHash) { Remove-Item -LiteralPath $installedProxy }
    }
    if (Test-Path -LiteralPath $installedIni) {
        if ([IO.File]::ReadAllText($installedIni, [Text.Encoding]::Unicode) -eq $expectedIni) { Remove-Item -LiteralPath $installedIni }
    }
    throw
}
