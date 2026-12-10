param([switch]$Remove)
$ErrorActionPreference = 'Stop'
$watcherPath = Join-Path $PSScriptRoot 'build\EU5AccessWatcher.exe'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$entryName = 'EU5AccessWatcher'
$expected = '"' + $watcherPath + '"'

if (-not (Test-Path -LiteralPath $watcherPath -PathType Leaf)) { throw 'Brak zbudowanego EU5AccessWatcher.exe.' }
$current = (Get-ItemProperty -Path $runKey -Name $entryName -ErrorAction SilentlyContinue).$entryName
if ($Remove) {
    if ($null -ne $current -and $current -ne $expected) { throw 'Wpis autostartu ma inną wartość; nie usuwam go.' }
    if ($current -eq $expected) { Remove-ItemProperty -Path $runKey -Name $entryName }
    $running = Get-Process -Name EU5AccessWatcher -ErrorAction SilentlyContinue
    foreach ($item in $running) {
        if ($item.MainModule.FileName -eq $watcherPath) { Stop-Process -Id $item.Id }
    }
    'Wyłączono autostart i zatrzymano własny obserwator. Instalacja EU5 bez zmian.'
    return
}
if ($null -ne $current -and $current -ne $expected) { throw 'Istnieje inny wpis o tej nazwie; nie nadpisuję go.' }
if ($null -eq $current) { New-ItemProperty -Path $runKey -Name $entryName -Value $expected -PropertyType String | Out-Null }
if ((Get-ItemProperty -Path $runKey -Name $entryName).$entryName -ne $expected) { throw 'Nie potwierdzono wpisu autostartu.' }
'Obserwator uruchomi się przy następnym logowaniu do Windows. Bieżąca sesja pozostaje bez zmian.'
