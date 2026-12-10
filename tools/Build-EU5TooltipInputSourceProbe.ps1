# Compile only; no process reads, install, game launch or native game calls.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessTooltipInputSourceProbe.exe' 'native\tooltip_input_source_probe.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'INPUT_TOOLTIP_PROBE_BUILD_FAILED'}
    'INPUT_TOOLTIP_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
