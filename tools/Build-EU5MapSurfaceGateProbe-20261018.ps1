# Compile only this bounded numeric RPM diagnostic. Never runs or installs.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessMapSurfaceGateProbe-20261018.exe' 'native\map_surface_gate_probe_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'MAP_SURFACE_GATE_PROBE_BUILD_FAILED'}
    'MAP_SURFACE_GATE_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
