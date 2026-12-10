param([switch]$ChecksOnly,[string[]]$Checks=@('map_picker_selftest','map_content_selftest','map_binding_selftest','map_popup_selftest','map_activation_selftest','map_controller_selftest','new_game_input_selftest','tester_activation_selftest'))
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$allowedChecks=@('map_picker_selftest','map_content_selftest','map_vars_selftest','map_binding_selftest','map_popup_selftest','map_activation_selftest','map_controller_selftest','map_country_content_selftest','map_country_geography_selftest','map_country_names_selftest','map_country_tree_selftest','map_country_ui_selftest','map_country_catalogue_selftest','new_game_input_selftest','new_game_transition_lobby_selftest','tester_activation_selftest','gui_root_discovery_test','inprocess_navigation_selftest','achievements_selftest')
$allowedChecks+=@('map_country_select_selftest')
$allowedChecks+=@('map_country_public_text_selftest','map_country_panel_selftest','map_country_tab_binding_selftest','map_start_binding_selftest','map_workspace_selftest','map_country_tab_activation_selftest')
$allowedChecks+=@('map_start_activation_selftest')
$allowedChecks+=@('map_overview_categories_selftest','map_overview_activation_selftest','map_content_category_binding_selftest','map_content_category_activation_selftest','map_workspace_content_selftest')
$allowedChecks+=@('menu_entry_route_selftest')
$allowedChecks+=@('map_country_panel_scope_selftest')
$allowedChecks+=@('map_country_flat_selftest','map_country_flat_ui_selftest','map_country_flat_scope_selftest')
$allowedChecks+=@('map_lobby_extra_binding_selftest','map_lobby_extra_controller_selftest','map_lobby_extra_activation_selftest')
$allowedChecks+=@('map_lobby_sort_binding_selftest','map_lobby_sort_activation_selftest','map_lobby_sort_controller_selftest')
$allowedChecks+=@('map_action_routing_selftest')
$allowedChecks+=@('map_country_filter_selftest','map_country_filter_ui_selftest')
$allowedChecks+=@('map_read_surface_selftest')
$allowedChecks+=@('map_list_close_selftest')
$allowedChecks+=@('map_list_close_source_selftest')
$allowedChecks+=@('map_lobby_sort_read_scope_selftest')
foreach($check in $Checks) {if($check -notin $allowedChecks) {throw 'Unknown map check'}}
Push-Location $projectDirectory
try {
 $zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
 $argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 if(-not $ChecksOnly) {
  & $zig @argsBase '-shared' '-o' 'build\EU5AccessCore.dll' 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0) {throw 'MAP_CORE_BUILD_FAILED'}
  & $zig @argsBase '-Wno-unused-function' '-o' 'build\EU5AccessMapProductionProbe.exe' 'native\map_production_probe.c' '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0) {throw 'MAP_PRODUCTION_PROBE_BUILD_FAILED'}
  if('gui_root_discovery_test' -in $Checks) {
   & $zig @argsBase '-Wno-unused-function' '-o' 'build\EU5AccessMapFrontendProbe.exe' 'native\map_frontend_probe.c' '-lkernel32' '-ladvapi32' '-luser32'
   if($LASTEXITCODE -ne 0) {throw 'MAP_FRONTEND_PROBE_BUILD_FAILED'}
  }
 }
 foreach($check in $Checks) {
  $binary=Join-Path 'build' ($check+'.exe')
  & $zig @argsBase '-Wno-unused-function' '-o' $binary (Join-Path 'native' ($check+'.c')) '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0) {throw ('MAP_TEST_BUILD_FAILED_'+$check)}
  & (Join-Path $projectDirectory $binary) | Tee-Object -FilePath (Join-Path 'build\reports' ($check+'.20261004.txt'))
  if($LASTEXITCODE -ne 0) {throw ('MAP_TEST_FAILED_'+$check)}
 }
 'MAP_TARGETED_BUILD_OK; no EU5 start, install or native calls'
} finally {Pop-Location}
