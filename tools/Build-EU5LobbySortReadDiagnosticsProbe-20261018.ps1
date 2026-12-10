# Compile only RPM MLS reader diagnostics. Never runs or installs.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLobbySortReadDiagnosticsProbe-20261018.exe' 'native\lobby_sort_read_diagnostics_probe_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'LOBBY_SORT_READ_DIAGNOSTICS_BUILD_FAILED'}
    'LOBBY_SORT_READ_DIAGNOSTICS_BUILD_OK; no run or install'
} finally {Pop-Location}
