# Compile only MLS READ/strict metadata proof V2. Never runs or installs.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLobbySortRequestProofProbeV2-20261018.exe' 'native\lobby_sort_request_proof_probe_v2_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'LOBBY_SORT_REQUEST_PROOF_V2_BUILD_FAILED'}
    'LOBBY_SORT_REQUEST_PROOF_V2_BUILD_OK; no run or install'
} finally {Pop-Location}
