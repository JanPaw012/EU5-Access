# One targeted build/check stage. Own code only: no EU5 start, installation,
# external memory access, native game calls, input or settings changes.
[CmdletBinding(PositionalBinding=$false)]
param([switch]$Resume)
$ErrorActionPreference='Stop'
$mapChecks=@(
    'map_list_close_selftest','map_action_routing_selftest','map_read_surface_selftest',
    'map_country_ui_selftest','map_country_flat_ui_selftest','map_workspace_selftest',
    'map_controller_selftest','inprocess_navigation_selftest','tester_activation_selftest',
    'map_country_public_text_selftest','map_country_panel_selftest'
)
if($Resume){$mapChecks=@($mapChecks | Where-Object {$_ -notin @('map_list_close_selftest','map_action_routing_selftest')})}
& (Join-Path $PSScriptRoot 'Build-EU5Map.ps1') -Checks $mapChecks
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_MAP_CHECK_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5GameRules.ps1') -ChecksOnly -Checks @(
    'map_rules_edit_controller_selftest','map_rules_panel_controller_selftest'
)
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_RULES_CHECK_FAILED'}
& (Join-Path $PSScriptRoot 'Build-EU5CountryHeaderMetadataProbe-20261018.ps1')
if($LASTEXITCODE -ne 0){throw 'LOBBY_LIST_EXIT_HEADER_PROBE_BUILD_FAILED'}
'LOBBY_LIST_EXIT_TARGETED_CHECKS_OK; no game start or installation'
