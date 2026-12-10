# Compile only selection/Rules metadata proof V3. Never runs or installs.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLobbySelectionRulesProofProbeV3-20261018.exe' 'native\lobby_selection_rules_proof_probe_v3_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'LOBBY_SELECTION_RULES_PROOF_V3_BUILD_FAILED'}
    'LOBBY_SELECTION_RULES_PROOF_V3_BUILD_OK; no run or install'
} finally {Pop-Location}
