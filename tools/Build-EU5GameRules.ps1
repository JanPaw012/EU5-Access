param([switch]$ChecksOnly,[string[]]$Checks=@('map_rules_binding_selftest','map_rules_view_selftest','map_rules_controller_selftest','map_workspace_selftest','map_controller_selftest','inprocess_navigation_selftest'))
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$allowed=@('map_rules_binding_selftest','map_rules_view_selftest','map_rules_controller_selftest','map_rules_activation_selftest','map_rules_read_scope_selftest','map_rules_panel_selftest','map_rules_panel_binding_selftest','map_rules_panel_state_selftest','map_rules_panel_activation_selftest','map_rules_panel_controller_selftest','map_rules_edit_controller_selftest','map_rules_edit_activation_selftest','map_rules_preset_binding_selftest','map_rules_preset_activation_selftest','map_workspace_selftest','map_controller_selftest','inprocess_navigation_selftest','tester_activation_selftest','map_binding_selftest','map_overview_activation_selftest')
$allowed+=@('map_rules_preset_controller_selftest','map_rules_preset_source_selftest')
foreach($check in $Checks) {if($check -notin $allowed) {throw 'Unknown game rules check'}}
Push-Location $projectDirectory
try {
    $zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
    $argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
    if(-not $ChecksOnly) {
        & $zig @argsBase '-shared' '-o' 'build\EU5AccessCore.dll' 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0) {throw 'RULES_CORE_BUILD_FAILED'}
    }
    foreach($check in $Checks) {
        $binary=Join-Path 'build' ($check+'.exe')
        & $zig @argsBase '-Wno-unused-function' '-o' $binary (Join-Path 'native' ($check+'.c')) '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0) {throw ('RULES_TEST_BUILD_FAILED_'+$check)}
        & (Join-Path $projectDirectory $binary) | Tee-Object -FilePath (Join-Path 'build\reports' ($check+'.20261014.txt'))
        if($LASTEXITCODE -ne 0) {throw ('RULES_TEST_FAILED_'+$check)}
    }
    'RULES_BUILD_OK; no game start, installation or native calls'
} finally {Pop-Location}
