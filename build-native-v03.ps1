param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$zig = Join-Path $projectRoot 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'

if (-not (Test-Path -LiteralPath $zig)) { throw 'Brak przenośnego Zig 0.14.1.' }
if (-not (Test-Path -LiteralPath $csc)) { throw 'Brak kompilatora .NET Framework x64.' }
if (-not (Test-Path -LiteralPath (Join-Path $projectRoot 'build\EU5AccessProbe-v064.exe'))) { throw 'Brak czytnika 0.6.4; najpierw zbuduj go istniejącym skryptem.' }

Push-Location $projectRoot
try {
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -shared -o 'build\EU5AccessNative-v03.dll' 'native\eu5access_v03.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja DLL v03 nie powiodła się.' }
    & $csc /nologo /target:exe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessLoader-v04.exe' /r:System.dll /r:System.Core.dll /r:System.Web.Extensions.dll 'native\Eu5AccessLoader-v04.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja loadera v04 nie powiodła się.' }
    if ($SelfTest) {
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessNativeTarget-v03.exe' 'native\synthetic_target_v03.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja procesu testowego nie powiodła się.' }
        & 'build\EU5AccessLoader-v04.exe' --self-test-inject
        if ($LASTEXITCODE -ne 0) { throw 'Test odczytu pośredniej nazwy przez DLL v03 nie powiódł się.' }
    }
    Write-Output 'Gotowe: DLL v03 i loader v04. Zachowano poprzednie wersje.'
} finally { Pop-Location }
