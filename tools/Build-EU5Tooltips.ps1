param([string[]]$Checks=@('transport','engine','navigation'),[switch]$ChecksOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$sources=@{
    document='native\tooltip_document_selftest.c'
    controller='native\tooltip_controller_selftest.c'
    policy='native\tooltip_key_policy_selftest.c'
    bindings='native\tooltip_key_bindings_selftest.c'
    transport='native\tooltip_transport_selftest.c'
    engine='tools\tooltip_engine_selftest.c'
    natural_frame='tools\tooltip_natural_frame_selftest.c'
    natural_provider='tools\tooltip_natural_provider_selftest.c'
    root_absent='tools\tooltip_root_absent_selftest.c'
    hwnd_read='tools\tooltip_hwnd_read_selftest.c'
    hwnd_ui='tools\tooltip_hwnd_ui_selftest.c'
    canvas_state='tools\tooltip_canvas_state_selftest.c'
    thread_owner='tools\tooltip_thread_owner_selftest.c'
    lobby_thread_owner='tools\tooltip_lobby_thread_owner_selftest.c'
    navigation='native\inprocess_navigation_selftest.c'
    settings_source='native\tooltip_settings_source_selftest.c'
    dependency_scope='native\read_dependency_scope_selftest.c'
    map_layer='tools\tooltip_map_layer_selftest.c'
    map_read_boundary='native\tooltip_map_read_boundary_selftest.c'
    map_source_boundary='tools\tooltip_map_source_boundary_selftest.c'
}
foreach($check in $Checks) {if(-not $sources.ContainsKey($check)) {throw 'Unknown tooltip check'}}
Push-Location $projectDirectory
try {
    $zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
    $argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
    if(-not $ChecksOnly) {
        & $zig @argsBase '-shared' '-o' 'build\EU5AccessCore.dll' 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0) {throw 'TOOLTIP_CORE_BUILD_FAILED'}
    }
    foreach($check in $Checks) {
        $binary=Join-Path 'build' ('EU5AccessTooltip-'+$check+'-SelfTest.exe')
        & $zig @argsBase '-Wno-unused-function' '-o' $binary $sources[$check] '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0) {throw ('TOOLTIP_TEST_BUILD_FAILED_'+$check)}
        & (Join-Path $projectDirectory $binary) | Tee-Object -FilePath (Join-Path 'build\reports' ('tooltip-'+$check+'-selftest-20261008.txt'))
        if($LASTEXITCODE -ne 0) {throw ('TOOLTIP_TEST_FAILED_'+$check)}
    }
    'TOOLTIP_BUILD_OK; no game start or install'
} finally {Pop-Location}
