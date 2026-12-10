# Compile only the bounded V2 popup-origin metadata diagnostic. No run/install.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessMapPopupOriginProbeV2-20261018.exe' 'native\map_surface_popup_origin_probe_v2_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'MAP_POPUP_ORIGIN_V2_PROBE_BUILD_FAILED'}
    'MAP_POPUP_ORIGIN_V2_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
