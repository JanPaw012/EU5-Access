# Compile only the own PDB-free native header metadata helper. No game run.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessCountryHeaderMetadataProbe-20261018.exe' 'native\country_header_metadata_probe_20261018.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'COUNTRY_HEADER_METADATA_BUILD_FAILED'}
    'COUNTRY_HEADER_METADATA_BUILD_OK; pdb=0; own_layout=0; no game run or install'
} finally {Pop-Location}
