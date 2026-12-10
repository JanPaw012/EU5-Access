param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$zig = Join-Path $projectRoot 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $zig)) {
    throw 'Brak przenośnego Zig 0.14.1. Pobierz Windows x86_64 z https://ziglang.org/download/0.14.1/ i rozpakuj do build\tools.'
}
if (-not (Test-Path -LiteralPath $csc)) { throw 'Brak kompilatora .NET Framework x64.' }
New-Item -ItemType Directory -Path (Join-Path $projectRoot 'build') -Force | Out-Null
Push-Location $projectRoot
try {
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -shared -o 'build\EU5AccessNative-v01.dll' 'native\eu5access.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja DLL nie powiodła się.' }
    & $csc /nologo /target:exe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessLoader-v02.exe' /r:System.dll /r:System.Core.dll /r:System.Web.Extensions.dll 'native\Eu5AccessLoader-v02.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja loadera nie powiodła się.' }
    if ($SelfTest) {
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessNativeSelfTest.exe' 'native\selftest_host.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja testu DLL nie powiodła się.' }
        & 'build\EU5AccessNativeSelfTest.exe' (Join-Path $projectRoot 'build\EU5AccessNative-v01.dll')
        if ($LASTEXITCODE -ne 0) { throw 'Test DLL nie powiódł się.' }
        & 'build\EU5AccessLoader-v02.exe' --inspect-report (Join-Path $projectRoot 'build\reports\20260927-233335-198309-nvda-menu.json')
        if ($LASTEXITCODE -ne 0) { throw 'Kontrola parsera raportu nie powiodła się.' }
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessNativeTarget.exe' 'native\synthetic_target.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja procesu testowego nie powiodła się.' }
        & 'build\EU5AccessLoader-v02.exe' --self-test-inject
        if ($LASTEXITCODE -ne 0) { throw 'Test zdalnego ładowania DLL nie powiódł się.' }
    }
    Write-Output 'Gotowe: build\EU5AccessNative-v01.dll oraz build\EU5AccessLoader-v02.exe'
} finally { Pop-Location }
