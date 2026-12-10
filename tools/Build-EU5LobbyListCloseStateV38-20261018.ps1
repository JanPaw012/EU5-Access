# Compile only our PDB-free Start38 read-only metadata helper; never run it.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLobbyListCloseStateProbeV38-20261018.exe' 'native\lobby_list_close_state_probe_v38_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_CLOSE_STATE_V38_BUILD_FAILED'}
    'LOBBY_LIST_CLOSE_STATE_V38_BUILD_OK; pdb=0; own_layout=0; no run or install'
} finally {Pop-Location}
