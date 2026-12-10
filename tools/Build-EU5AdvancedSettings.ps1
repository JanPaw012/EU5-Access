# One focused pass for the expanded Settings controls. This neither launches
# EU5 nor installs DLLs; tests use only own synthetic data/message windows.
param(
    [ValidateSet('settings_selftest','settings_navigation_selftest','settings_binding_selftest',
        'settings_description_selftest','settings_preset_selftest','settings_input_selftest',
        'settings_input_capture_selftest','settings_input_activation_selftest',
        'settings_input_controller_selftest','settings_input_quarantine_selftest','tester_activation_selftest')]
    [string[]]$Checks=@('settings_selftest','settings_navigation_selftest','settings_binding_selftest',
        'settings_description_selftest','settings_preset_selftest','settings_input_selftest',
        'settings_input_capture_selftest','settings_input_activation_selftest',
        'settings_input_controller_selftest','tester_activation_selftest')
)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
Push-Location $projectDirectory
try {
    & $compiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -shared -o build\EU5AccessCore.dll native\eu5access_inprocess.c -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0) {throw 'ADVANCED_SETTINGS_CORE_BUILD_FAILED'}
    foreach($check in $Checks) {
        $source=Join-Path 'native' ($check+'.c')
        $binary=Join-Path 'build' ($check+'.exe')
        $report=Join-Path 'build\reports' ($check+'.advanced-20261003.txt')
        & $compiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $binary $source -lkernel32 -ladvapi32 -luser32
        if($LASTEXITCODE -ne 0) {throw ('ADVANCED_SETTINGS_TEST_BUILD_FAILED: '+$check)}
        & (Join-Path $projectDirectory $binary) | Tee-Object -FilePath $report
        if($LASTEXITCODE -ne 0) {throw ('ADVANCED_SETTINGS_TEST_FAILED: '+$check)}
    }
    'ADVANCED_SETTINGS_FOCUSED_PASS_OK; no EU5 start, install or native game calls'
} finally {Pop-Location}
