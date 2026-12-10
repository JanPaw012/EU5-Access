# Compile only actual candidate read-surface V3, not the installed DLL.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessMapReadSurfaceProbeV3-20261018.exe' 'native\map_read_surface_probe_v3_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'MAP_READ_SURFACE_V3_PROBE_BUILD_FAILED'}
    'MAP_READ_SURFACE_V3_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
