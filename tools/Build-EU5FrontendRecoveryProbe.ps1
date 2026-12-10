# One read-only diagnostic binary; no EU5 start or installed-file changes.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    $zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
    & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessFrontendRecoveryProbe.exe' 'native\frontend_recovery_probe.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0) {throw 'FRONTEND_RECOVERY_PROBE_BUILD_FAILED'}
    'FRONTEND_RECOVERY_PROBE_BUILD_OK; no game start or install'
} finally {Pop-Location}
