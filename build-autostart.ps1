param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$zig = Join-Path $projectRoot 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $zig)) { throw 'Brak przenośnego Zig 0.14.1.' }
if (-not (Test-Path -LiteralPath $csc)) { throw 'Brak kompilatora .NET Framework x64.' }
if (-not (Test-Path -LiteralPath (Join-Path $projectRoot 'build\EU5AccessLoader-v04.exe'))) { throw 'Najpierw zbuduj loader v04.' }

Push-Location $projectRoot
try {
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -Wno-dll-attribute-on-redeclaration -shared -o 'build\Eu5VersionProxy.dll' 'native\version_proxy.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja proxy VERSION.dll nie powiodła się.' }
    & $csc /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessAutoHost.exe' /r:System.dll /r:System.Core.dll 'native\EU5AccessAutoHost.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja hosta automatycznego nie powiodła się.' }
    if ($SelfTest) {
        $testDir = Join-Path $projectRoot 'build\autostart-test'
        New-Item -ItemType Directory -Path $testDir -Force | Out-Null
        & $zig cc -target x86_64-windows-gnu -municode -std=c11 -O2 -Wall -Wextra -Werror -o (Join-Path $testDir 'test_host.exe') 'native\autostart_test_host.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja testowego hosta nie powiodła się.' }
        & $zig cc -target x86_64-windows-gnu -municode -std=c11 -O2 -Wall -Wextra -Werror -o (Join-Path $testDir 'selftest.exe') 'native\version_proxy_selftest.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja testu proxy nie powiodła się.' }
        $proxy = Join-Path $testDir 'VERSION.dll'
        Copy-Item -LiteralPath 'build\Eu5VersionProxy.dll' -Destination $proxy -Force
        $ini = Join-Path $testDir 'EU5AccessAutostart.ini'
        [IO.File]::WriteAllText($ini, "[EU5Access]`r`nHost=$(Join-Path $testDir 'test_host.exe')`r`n", [Text.Encoding]::Unicode)
        $marker = Join-Path $testDir ('marker-' + [guid]::NewGuid().ToString('N') + '.txt')
        & (Join-Path $testDir 'selftest.exe') $proxy $marker
        if ($LASTEXITCODE -ne 0) { throw 'Test proxy nie przeszedł.' }
        if ((Get-Content -Raw -LiteralPath $marker) -ne 'started') { throw 'Testowy host nie zapisał znacznika.' }
        Remove-Item -LiteralPath $marker
    }
    Write-Output 'Gotowe: proxy VERSION.dll i niewidoczny host automatyczny. Instalacja EU5 bez zmian.'
} finally { Pop-Location }
