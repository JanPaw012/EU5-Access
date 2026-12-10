# Compile only four-control numeric RPM probe; no run/start/install.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessRulesPanelBindingProbe-20261018.exe' 'native\rules_panel_binding_probe_20261018.c' -lkernel32 -ladvapi32 -luser32 -ldbghelp
    if($LASTEXITCODE -ne 0){throw 'D0C4_RULES_PANEL_BINDING_PROBE_BUILD_FAILED'}
    'D0C4_RULES_PANEL_BINDING_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
