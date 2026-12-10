# Compile only our PDB-free pure GUI metadata helper. Never opens/starts EU5.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessTooltipGuiGateProbeV4-20261018.exe' 'native\tooltip_gui_gate_probe_v4_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'TOOLTIP_GUI_GATE_V4_BUILD_FAILED'}
    'TOOLTIP_GUI_GATE_V4_BUILD_OK; pdb=0; no game run or install'
} finally {Pop-Location}
