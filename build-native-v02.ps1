param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$zig = Join-Path $projectRoot 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$framework = Split-Path $csc
if (-not (Test-Path -LiteralPath $zig)) { throw 'Brak przenośnego Zig 0.14.1.' }
if (-not (Test-Path -LiteralPath $csc)) { throw 'Brak kompilatora .NET Framework x64.' }
New-Item -ItemType Directory -Path (Join-Path $projectRoot 'build') -Force | Out-Null
Push-Location $projectRoot
try {
    $sources = @(Get-ChildItem -LiteralPath 'src' -Filter '*.cs' | ForEach-Object { $_.FullName })
    & $csc /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessProbe-v064.exe' /r:System.dll /r:System.Core.dll /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:System.Web.Extensions.dll "/r:$framework\WPF\UIAutomationClient.dll" "/r:$framework\WPF\UIAutomationTypes.dll" "/r:$framework\WPF\WindowsBase.dll" $sources
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja czytnika 0.6.4 nie powiodła się.' }
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -shared -o 'build\EU5AccessNative-v02.dll' 'native\eu5access_v02.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja DLL v02 nie powiodła się.' }
    & $csc /nologo /target:exe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessLoader-v03.exe' /r:System.dll /r:System.Core.dll /r:System.Web.Extensions.dll 'native\Eu5AccessLoader-v03.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja loadera v03 nie powiodła się.' }
    if ($SelfTest) {
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessNativeTarget-v02.exe' 'native\synthetic_target_v02.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Kompilacja procesu testowego nie powiodła się.' }
        & 'build\EU5AccessProbe-v064.exe' --self-test 'build\reports\self-test-v064.json'
        if ($LASTEXITCODE -ne 0) { throw 'Test czytnika 0.6.4 nie powiódł się.' }
        & 'build\EU5AccessLoader-v03.exe' --self-test-inject
        if ($LASTEXITCODE -ne 0) { throw 'Test DLL v02 nie powiódł się.' }
        & 'build\EU5AccessLoader-v03.exe' --self-test-controller
        if ($LASTEXITCODE -ne 0) { throw 'Kontrola pakietu Controller Client nie powiodła się.' }
    }
    Write-Output 'Gotowe: czytnik 0.6.4, DLL v02, loader v03.'
} finally { Pop-Location }
