# Compile a bounded RPM-only timing probe. No game launch/install or probe run.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessTooltipMapSourceProbe.exe' 'native\tooltip_map_source_probe.c' -lkernel32 -ladvapi32 -luser32 -ldbghelp
    if($LASTEXITCODE -ne 0){throw 'MAP_TOOLTIP_SOURCE_PROBE_BUILD_FAILED'}
    'MAP_TOOLTIP_SOURCE_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
