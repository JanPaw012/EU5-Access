# Compile only the finite pure vector-alias/default-direction probe.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLobbySortStateProbeV2-20261018.exe' 'native\lobby_sort_state_probe_v2_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'D0C4_LOBBY_SORT_STATE_V2_BUILD_FAILED'}
    'D0C4_LOBBY_SORT_STATE_V2_BUILD_OK; no run or install'
} finally {Pop-Location}
