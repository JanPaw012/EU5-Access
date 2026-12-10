[CmdletBinding()]param(
 [string]$TesterEvidence,[string]$TesterGhidraReceipt,
 [string]$TesterGeometryReceipt,[string]$TesterOutcome,[string]$MenuEvidence,[switch]$PublicNavigation,
 [switch]$CreditsActions,[string]$CreditsBlockedReceipt,[switch]$OverlayNavigation,[switch]$FrontendContent,[switch]$SettingsKeys,[switch]$SettingsKeysFix,[switch]$SettingsPointFix,[switch]$SettingsEdit,[switch]$UnifiedFrontend,[switch]$MenuRepair,[switch]$SettingsRepair,[switch]$AdaptiveRead,[switch]$EnglishRead
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$source=Join-Path $root 'native/core_5d52_read_stage.c'
$testSource=Join-Path $root 'native/core_5d52_read_stage_selftest.c'
$menuTestSource=Join-Path $root 'native/db67_menu_extras_selftest.c'
$tester=!!$TesterEvidence
if($tester -ne !!$TesterGhidraReceipt){throw 'TESTER_EVIDENCE_INCOMPLETE'}
$rectFix=!!$TesterGeometryReceipt
$menuValues=!!$MenuEvidence
if($rectFix -ne !!$TesterOutcome -or ($rectFix -and !$tester)){throw 'TESTER_GEOMETRY_EVIDENCE_INCOMPLETE'}
if($menuValues -and !$rectFix){throw 'MENU_REQUIRES_TESTER_FIX'}
if($PublicNavigation -and !$menuValues){throw 'PUBLIC_NAVIGATION_REQUIRES_MENU'}
if($CreditsActions -ne !!$CreditsBlockedReceipt -or ($CreditsActions -and !$PublicNavigation)){throw 'CREDITS_REQUIRES_PUBLIC_NAVIGATION_AND_STATIC_PROOF'}
if($OverlayNavigation -and !$CreditsActions){throw 'OVERLAY_REQUIRES_VERIFIED_FRONTEND'}
if($FrontendContent -and !$OverlayNavigation){throw 'CONTENT_REQUIRES_OVERLAY_NAVIGATION'}
if($SettingsKeys -and !$FrontendContent){throw 'SETTINGS_KEYS_REQUIRES_FRONTEND_CONTENT'}
if($SettingsKeysFix -and !$SettingsKeys){throw 'SETTINGS_FIX_REQUIRES_SETTINGS_KEYS'}
if($SettingsPointFix -and !$SettingsKeysFix){throw 'SETTINGS_POINT_REQUIRES_KEYS_FIX'}
if($SettingsEdit -and !$SettingsPointFix){throw 'SETTINGS_EDIT_REQUIRES_POINT_FIX'}
if($UnifiedFrontend -and !$SettingsEdit){throw 'UNIFIED_FRONTEND_REQUIRES_SETTINGS_EDIT'}
if($MenuRepair -and !$UnifiedFrontend){throw 'MENU_REPAIR_REQUIRES_UNIFIED_FRONTEND'}
if($SettingsRepair -and !$MenuRepair){throw 'SETTINGS_REPAIR_REQUIRES_MENU_REPAIR'}
if($AdaptiveRead -and !$SettingsRepair){throw 'ADAPTIVE_READER_REQUIRES_CURRENT_FRONTEND'}
if($EnglishRead -and !$AdaptiveRead){throw 'ENGLISH_READER_REQUIRES_ADAPTIVE_FRONTEND'}
$buildName=if($UnifiedFrontend){'core-5d52-unified-frontend'}elseif($SettingsEdit){'core-5d52-settings-edit'}elseif($SettingsPointFix){'core-5d52-settings-point'}elseif($SettingsKeysFix){'core-5d52-settings-keys-fix'}elseif($SettingsKeys){'core-5d52-settings-keys'}elseif($FrontendContent){'core-5d52-frontend-content'}elseif($OverlayNavigation){'core-5d52-overlay-navigation'}elseif($CreditsActions){'core-5d52-credits-keys'}elseif($PublicNavigation){'core-5d52-public-navigation'}elseif($menuValues){'core-5d52-menu-values'}elseif($rectFix){'core-5d52-tester-rect'}elseif($tester){'core-5d52-tester'}else{'core-5d52-read'}
$buildDate=if($CreditsActions){'20261209'}elseif($PublicNavigation){'20261208'}else{'20261202'}
if($MenuRepair){$buildName='core-5d52-menu-repair'}
if($SettingsRepair){$buildName='core-5d52-settings-repair'}
if($AdaptiveRead){$buildName='core-adaptive-read';$buildDate='20261210'}
if($EnglishRead){$buildName='core-adaptive-english-dialog'}
$canonical=Join-Path $root ('build/reports/'+$buildName+'-build-'+$buildDate+'.json')
if(Test-Path -LiteralPath $canonical){throw 'CORE_BUILD_RECEIPT_EXISTS'}
$evidence=@(
 (Join-Path $root 'build/compat-5d52-reader/20261202-192453-2167003.json'),
 (Join-Path $root 'build/reports/compat-5d52-reader-open-menu-20261202.json'),
 (Join-Path $root 'build/reports/compat-5d52-reader-credits-open-20261202-192639-1952443.json'),
 (Join-Path $root 'build/reports/compat-5d52-reader-returned-menu-20261202-192723-7796350.json')
)
$measure=@($evidence|ForEach-Object{
 $p=Get-Content -LiteralPath $_ -Raw|ConvertFrom-Json
 if($p.Result){
  if($p.BuildWerror -ne $true -or $p.ExpectedExe -cne $expected){throw 'WRONG_READER_BUILD'}
  $p.Result
 }else{$p}
})
foreach($p in $measure){
 if($p.kind -cne 'EU55D52FrontendReaderProbe' -or $p.pid -ne $measure[0].pid -or
    [string]$p.creation -cne [string]$measure[0].creation -or $p.identity -ne $true -or
    $p.private_payload_reads -ne 0 -or $p.text_logged -ne $false -or $p.game_calls -ne 0){throw 'UNCONFIRMED_READER_SCOPE'}
}
if(!$measure[0].tester_read -or !$measure[1].menu_read -or $measure[1].public_menu_count -ne 9 -or
   !$measure[2].credits_read -or $measure[2].credits_lines -le 0 -or
   $measure[3].credits_read -or !$measure[3].menu_read -or $measure[3].credits_view_state -ne 1 -or
   $measure[3].credits_document_state -ne 1){throw 'INCOMPLETE_LIVE_READ_EVIDENCE'}
if($tester){
 $reportRoot=Join-Path $root 'build'
 $TesterEvidence=[IO.Path]::GetFullPath($TesterEvidence,$root)
 $TesterGhidraReceipt=[IO.Path]::GetFullPath($TesterGhidraReceipt,$root)
 foreach($path in @($TesterEvidence,$TesterGhidraReceipt)){
  if(!$path.StartsWith($reportRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'TESTER_PROOF_OUTSIDE_BUILD'}
 }
 $bindingReport=Get-Content -LiteralPath $TesterEvidence -Raw|ConvertFrom-Json
 $binding=$bindingReport.Result
 $ghidra=Get-Content -LiteralPath $TesterGhidraReceipt -Raw|ConvertFrom-Json
 if($bindingReport.BuildWerror -ne $true -or $bindingReport.ExpectedExe -cne $expected -or
    !$binding.identity -or !$binding.tester_read -or !$binding.tester_ok_binding -or
    !$binding.tester_input_ready -or !$binding.tester_button_ready -or !$binding.tester_material_ready -or
    $binding.private_payload_reads -ne 0 -or $binding.game_calls -ne 0 -or $binding.action_ready -ne $false -or
    $ghidra.exe_sha256 -cne $expected -or $ghidra.autoanalysis -ne $false -or $ghidra.game_calls -ne 0 -or
    '9F1D180:30:ToolDialogOkCallback' -cnotin $ghidra.targets -or '9109DF0:1BE:NativePick' -cnotin $ghidra.targets){
  throw 'INCOMPLETE_TESTER_PROOF'
 }
 $evidence+=@($TesterEvidence,$TesterGhidraReceipt)
 if($rectFix){
  $TesterGeometryReceipt=[IO.Path]::GetFullPath($TesterGeometryReceipt,$root)
  $TesterOutcome=[IO.Path]::GetFullPath($TesterOutcome,$root)
  foreach($path in @($TesterGeometryReceipt,$TesterOutcome)){
   if(!$path.StartsWith($reportRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'TESTER_GEOMETRY_PROOF_OUTSIDE_BUILD'}
  }
  $geometry=Get-Content -LiteralPath $TesterGeometryReceipt -Raw|ConvertFrom-Json
  $outcome=Get-Content -LiteralPath $TesterOutcome -Raw|ConvertFrom-Json
  if($geometry.exe_sha256 -cne $expected -or $geometry.autoanalysis -ne $false -or
     $geometry.game_calls -ne 0 -or '9105EF0:B9:TesterLocalRectToScreen' -cnotin $geometry.targets -or
     '9105FB0:D5:TesterScreenRectToLocal' -cnotin $geometry.targets -or
     $outcome.kind -cne 'EU55D52TesterOutcome' -or
     $outcome.core_sha256 -cne 'A142AC6E074A3A5212287395AD201395CD6BCFD575A695FCDF0ADF965BD9E0C0' -or
     $outcome.metadata.outcome.phase -ne 3 -or $outcome.metadata.outcome.called -ne 0 -or
     $outcome.metadata.outcome.fault -ne 0 -or $outcome.metadata.outcome.terminal -ne 4 -or
     $outcome.pid -ne $binding.pid -or [Convert]::ToUInt64($outcome.creation,16) -ne $binding.creation -or
     $binding.tester_forward_bounds -ne $true -or $binding.tester_inverse_rejected -ne $true -or
     $binding.tester_picker_paths -ne 3){throw 'INCOMPLETE_TESTER_GEOMETRY_PROOF'}
  $evidence+=@($TesterGeometryReceipt,$TesterOutcome)
 }
}
if($menuValues){
 $MenuEvidence=[IO.Path]::GetFullPath($MenuEvidence,$root)
 if(!$MenuEvidence.StartsWith((Join-Path $root 'build')+'\',[StringComparison]::OrdinalIgnoreCase)){
  throw 'MENU_PROOF_OUTSIDE_BUILD'
 }
 $menuReport=Get-Content -LiteralPath $MenuEvidence -Raw|ConvertFrom-Json
 $menu=$menuReport.Result
 if($menuReport.ExpectedExe -cne $expected -or $menuReport.BuildWerror -ne $true -or
    $menuReport.TesterOutcome -cne 'ack' -or $menu.kind -cne 'EU55D52FrontendReaderProbe' -or
    $menu.identity -ne $true -or $menu.menu_read -ne $true -or $menu.public_menu_count -ne 9 -or
    $menu.tester_read -ne $false -or $menu.menu_metadata -ne $true -or $menu.continue_visible -ne $true -or
    $menu.mods_visible -ne $true -or $menu.account_visible -ne $true -or $menu.version_checksum_read -ne $true -or
    $menu.private_payload_reads -ne 0 -or $menu.text_logged -ne $false -or $menu.game_calls -ne 0){
  throw 'INCOMPLETE_MENU_VALUES_PROOF'
 }
 $evidence+=@($MenuEvidence)
}
if($CreditsActions){
 $blockedPath=[IO.Path]::GetFullPath($CreditsBlockedReceipt,$root)
 $routePath=Join-Path $root 'build/reports/credits-route-5d52-20261209.json'
 if(!$blockedPath.StartsWith((Join-Path $root 'build/reports')+'\',[StringComparison]::OrdinalIgnoreCase)){
  throw 'CREDITS_PROOF_OUTSIDE_REPORTS'
 }
 $blocked=Get-Content -LiteralPath $blockedPath -Raw|ConvertFrom-Json
 $route=Get-Content -LiteralPath $routePath -Raw|ConvertFrom-Json
 if($blocked.exe_sha256 -cne $expected -or $blocked.autoanalysis -ne $false -or $blocked.game_calls -ne 0 -or
    'A0FB660:260:ButtonEventBlockedCandidate' -cnotin $blocked.targets -or
    $route.Kind -cne 'EU55D52CreditsRouteMeasurement' -or $route.States.Count -ne 3 -or
    !$route.States[0].menu_read -or !$route.States[1].credits_read -or !$route.States[1].credits_composite_match -or
    !$route.States[2].menu_read -or $route.States[2].credits_read){throw 'INCOMPLETE_CREDITS_ROUTE_PROOF'}
 foreach($sourceEntry in $route.Sources){
  $routeSource=[IO.Path]::GetFullPath($sourceEntry.Path,$root)
  if(!$routeSource.StartsWith((Join-Path $root 'build/reports')+'\',[StringComparison]::OrdinalIgnoreCase) -or
     (Get-FileHash -LiteralPath $routeSource).Hash -cne $sourceEntry.Hash){throw 'CREDITS_ROUTE_SOURCE_CHANGED'}
  $evidence+=$routeSource
 }
 $evidence+=@($blockedPath,$routePath)
}
if($OverlayNavigation){
 $settingsPath=Join-Path $root 'build/compat-5d52-reader/20261208-234848-7401304.json'
 $achievementsPath=Join-Path $root 'build/compat-5d52-reader/20261208-234558-4998656.json'
 $startPath=Join-Path $root 'build/reports/core-5d52-credits-keys-start-20261209.json'
 $baseline=Get-Content -LiteralPath $startPath -Raw|ConvertFrom-Json
 $overlayReports=@($settingsPath,$achievementsPath|ForEach-Object{Get-Content -LiteralPath $_ -Raw|ConvertFrom-Json})
 foreach($report in $overlayReports){
  $p=$report.Result
  if($report.ExpectedExe -cne $expected -or $report.BuildWerror -ne $true -or
     $p.kind -cne 'EU55D52FrontendSurfaceSurvey' -or !$p.identity -or $p.pid -ne $baseline.ProcessId -or
     $p.creation -ne $baseline.Creation -or $p.menu_anchors -ne 1 -or $p.private_payload_reads -ne 0 -or
     $p.text_logged -ne $false -or $p.game_calls -ne 0 -or $p.action_ready -ne $false){
   throw 'INCOMPLETE_OVERLAY_SCOPE_PROOF'
  }
 }
 if($baseline.ExeHash -cne $expected -or
    $overlayReports[0].Result.chrome_overlay -cne 'bb0e37611c77a76c' -or $overlayReports[0].Result.public_tabs_verified -ne 7 -or
    $overlayReports[1].Result.chrome_overlay -cne '820d4bd34e28dfa6' -or !$overlayReports[1].Result.chrome.Count){
  throw 'INCOMPLETE_OVERLAY_CHROME_PROOF'
 }
 $evidence+=@($settingsPath,$achievementsPath,$startPath)
}
if($FrontendContent){
 $startPath=Join-Path $root 'build/reports/core-5d52-content-measure-start-20261209.json'
 $baseline=Get-Content -LiteralPath $startPath -Raw|ConvertFrom-Json
 if($baseline.Kind -cne 'EU55D52ContentMeasureTrial' -or $baseline.ExeHash -cne $expected -or
    !$baseline.CoreMapped -or !$baseline.ControllerMapped -or $baseline.GameStartRequests -ne 1){
  throw 'CONTENT_MEASURE_SESSION'
 }
 $measurements=@(
  @{Path='build/compat-5d52-reader/20261209-001656-3177415.json';Kind=1;Min=5;Footer=2;Details=1},
  @{Path='build/reports/frontend-content-read-audio-values-20261209.json';Kind=1;Min=5;Footer=2;Details=1},
  @{Path='build/reports/frontend-content-read-achievements-20261209.json';Kind=2;Min=6;Footer=0;Details=0},
  @{Path='build/reports/frontend-content-read-achievements-filtered-20261209.json';Kind=2;Min=3;Footer=0;Details=0},
  @{Path='build/reports/frontend-content-read-load-20261209.json';Kind=3;Min=3;Footer=0;Details=0},
  @{Path='build/compat-5d52-reader/20261209-001412-4373862.json';Kind=4;Min=8;Footer=0;Details=0}
 )
 foreach($m in $measurements){
  $path=Join-Path $root $m.Path
  $report=Get-Content -LiteralPath $path -Raw|ConvertFrom-Json
  $p=$report.Result
  if($report.ExpectedExe -cne $expected -or $report.BuildWerror -ne $true -or
     $p.kind -cne 'EU55D52FrontendSurfaceSurvey' -or !$p.identity -or $p.pid -ne $baseline.ProcessId -or
     $p.creation -ne $baseline.Creation -or $p.content_kind -ne $m.Kind -or !$p.content_stable -or
     $p.public_lines -lt $m.Min -or $p.verified_lines -lt 3 -or $p.verified_footer -ne $m.Footer -or
     [int]$p.verified_details -lt $m.Details -or $p.private_payload_reads -ne 0 -or
     $p.text_logged -ne $false -or $p.game_calls -ne 0 -or $p.action_ready -ne $false){
   throw ('INCOMPLETE_CONTENT_PROOF '+$m.Path)
  }
  $evidence+=$path
 }
 $evidence+=$startPath
}
if($SettingsKeys){
 $startPath=Join-Path $root 'build/reports/core-5d52-frontend-content-start-20261209.json'
 $stage=Get-Content -LiteralPath $startPath -Raw|ConvertFrom-Json
 $sourcesForSettings=@(
  (Join-Path $root 'build/compat-5d52-reader/20261209-004423-7511663.json'),
  (Join-Path $root 'build/compat-5d52-reader/20261209-004701-7332981.json')
 )
 $settings=@($sourcesForSettings|ForEach-Object{Get-Content -LiteralPath $_ -Raw|ConvertFrom-Json})
 foreach($m in $settings){
  $p=$m.Result
  if($stage.CoreHash -cne '712B7A406D3DFEF949661A13190717F2792C9938C14EAAC1D0BDF9289141B378' -or
     $m.ExpectedExe -cne $expected -or $m.BuildWerror -ne $true -or !$p.identity -or
     $p.pid -ne $stage.ProcessId -or $p.creation -ne $stage.Creation -or !$p.settings_controls_stable -or
     $p.private_payload_reads -ne 0 -or $p.text_logged -ne $false -or $p.game_calls -ne 0 -or $p.action_ready -ne $false){
    throw 'SETTINGS_KEYS_SESSION_PROOF'
  }
 }
 $graphics=$settings[0].Result
 $audio=$settings[1].Result
 $boxes=@($graphics.settings_controls|Where-Object {$_.kind -eq 4 -and $_.valid})
 if($graphics.active_settings_page -ne 1 -or $audio.active_settings_page -ne 7 -or
    !$audio.settings_clean_close_bound -or $audio.settings_tabs_bound -ne 6 -or
    '0' -cnotin $boxes.state -or '1' -cnotin $boxes.state){throw 'SETTINGS_KEYS_STATE_PROOF'}
 $evidence+=@($startPath)+$sourcesForSettings
}
if($SettingsKeysFix){
 $trialPath=Join-Path $root 'build/reports/core-5d52-settings-keys-start-20261209.json'
 $fixPath=Join-Path $root 'build/compat-5d52-reader/20261209-005606-7173503.json'
 $trial=Get-Content -LiteralPath $trialPath -Raw|ConvertFrom-Json
 $fix=Get-Content -LiteralPath $fixPath -Raw|ConvertFrom-Json
 $p=$fix.Result
 if($trial.Kind -cne 'EU55D52SettingsKeysTrial' -or
    $trial.CoreHash -cne '44519ABC08565354CB020C996E92F82AA78B2BB38E148B0A188635917330E707' -or
    $fix.ExpectedExe -cne $expected -or $fix.BuildWerror -ne $true -or !$p.identity -or
    $p.pid -ne $trial.ProcessId -or $p.creation -ne $trial.Creation -or
    !$p.settings_clean_close_bound -or $p.settings_tabs_bound -ne 6 -or
    $p.settings_close_preflight -ne 0 -or $p.settings_tab_preflight -ne 0 -or
    $p.settings_close_guards -ne 835 -or $p.settings_tab_guards -ne 579 -or
    $p.settings_close_observer -cne 'ce4b228' -or $p.settings_close_observer_entry -cne '84d08e0' -or
    $p.settings_tab_material -cne 'cd37928' -or $p.settings_tab_contains -cne 'a479270' -or
    $p.private_payload_reads -ne 0 -or $p.game_calls -ne 0 -or $p.text_logged -ne $false){
  throw 'SETTINGS_FIX_PREFLIGHT_PROOF'
 }
 $evidence+=@($trialPath,$fixPath)
}
if($SettingsPointFix){
 $trialPath=Join-Path $root 'build/reports/core-5d52-settings-keys-fix-start-20261209.json'
 $pointPaths=@(
  (Join-Path $root 'build/compat-5d52-reader/20261209-010119-6458408.json'),
  (Join-Path $root 'build/compat-5d52-reader/20261209-010151-4317620.json')
 )
 $trial=Get-Content -LiteralPath $trialPath -Raw|ConvertFrom-Json
 $point=@($pointPaths|ForEach-Object{Get-Content -LiteralPath $_ -Raw|ConvertFrom-Json})
 foreach($m in $point){
  $p=$m.Result
  if($trial.Kind -cne 'EU55D52SettingsKeysFixTrial' -or
     $trial.CoreHash -cne '80E33D0F4187EDDE68CF313E637BE10C8DCC41178DDD26E4F27267B20D0E72DF' -or
     $m.ExpectedExe -cne $expected -or $m.BuildWerror -ne $true -or !$p.identity -or
     $p.pid -ne $trial.ProcessId -or $p.creation -ne $trial.Creation -or
     $p.private_payload_reads -ne 0 -or $p.game_calls -ne 0 -or $p.text_logged -ne $false){
   throw 'SETTINGS_POINT_SESSION_PROOF'
  }
 }
 if($point[0].Result.settings_controls_stable -ne $false -or
    $point[0].Result.settings_point_type -cne 'cb05d08' -or $point[0].Result.settings_point_method -cne '9109880' -or
    $point[1].Result.settings_controls_stable -ne $true -or $point[1].Result.settings_point_stage -ne 6){
  throw 'SETTINGS_POINT_PATH_PROOF'
 }
 $evidence+=@($trialPath)+$pointPaths
}
if($SettingsEdit){
 $settingsProof=@(
  'compat-ghidra-compat-5d52-20261209-011329-27ed2c1530124b9782dbb06af9c534d8.json',
  'compat-ghidra-compat-5d52-20261209-011653-935bec5d42ba47959782b1e7e3908749.json',
  'compat-ghidra-compat-5d52-20261209-012242-5947016650414462b96b05fed7ccdb0c.json'
 )
 foreach($name in $settingsProof){
  $path=Join-Path $root "build/reports/$name"
  $proofReceipt=Get-Content -LiteralPath $path -Raw|ConvertFrom-Json
  if($proofReceipt.exe_sha256 -cne $expected -or $proofReceipt.game_started -ne $false -or
     $proofReceipt.game_calls -ne 0 -or $proofReceipt.process_reads -ne 0 -or $proofReceipt.bodies_in_workspace -ne 0){
   throw 'SETTINGS_EDIT_STATIC_PROOF'
  }
  $evidence+=$path
 }
}
if($UnifiedFrontend){
 foreach($name in 'compat-ghidra-compat-5d52-20261209-014341-690bd738a85e4262970ff177343a9aca.json',
                 'compat-ghidra-compat-5d52-20261209-020317-58f580f3aab54b88bd8ebf1a3814782b.json'){
  $path=Join-Path $root "build/reports/$name"
  $proofReceipt=Get-Content -LiteralPath $path -Raw|ConvertFrom-Json
  if($proofReceipt.exe_sha256 -cne $expected -or $proofReceipt.game_started -ne $false -or
     $proofReceipt.game_calls -ne 0 -or $proofReceipt.process_reads -ne 0 -or $proofReceipt.bodies_in_workspace -ne 0){
   throw 'UNIFIED_FRONTEND_STATIC_PROOF'
  }
  $evidence+=$path
 }
}
$all=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$pending=[Collections.Generic.Queue[string]]::new()
$pending.Enqueue($source)
$pending.Enqueue($testSource)
if($menuValues){$pending.Enqueue($menuTestSource)}
while($pending.Count){
 $p=[IO.Path]::GetFullPath($pending.Dequeue())
 if(-not $p.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'SOURCE_OUTSIDE_PROJECT'}
 if(-not $all.Add($p)){continue}
 foreach($m in [regex]::Matches([IO.File]::ReadAllText($p),'(?m)^\s*#\s*include\s*"([^"]+)"')){
  $pending.Enqueue((Join-Path (Split-Path -Parent $p) $m.Groups[1].Value))
 }
}
[void]$all.Add($PSCommandPath)
$sources=@($all|Sort-Object|ForEach-Object{[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$proof=@($evidence|ForEach-Object{[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$compiler=Join-Path $root 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$attempt=Join-Path $root ('build/'+$buildName+'/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
$cache=Join-Path $root 'build/compat-probe-cache'
foreach($folder in @($attempt,(Join-Path $cache 'global'),(Join-Path $cache 'local'))){
 [void][IO.Directory]::CreateDirectory($folder)
}
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
$env:TEMP=$attempt
$env:TMP=$attempt
$flags=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
if($tester){$flags+='-DEU5ACCESS_5D52_TESTER_ACTIONS'}
if($menuValues){$flags+='-DEU5ACCESS_5D52_MENU_VALUES'}
if($PublicNavigation){$flags+='-DEU5ACCESS_5D52_PUBLIC_NAVIGATION'}
if($CreditsActions){$flags+='-DEU5ACCESS_5D52_CREDITS_ACTIONS'}
if($OverlayNavigation){$flags+='-DEU5ACCESS_5D52_OVERLAY_NAVIGATION'}
if($FrontendContent){$flags+='-DEU5ACCESS_5D52_FRONTEND_CONTENT'}
if($SettingsKeys){$flags+=@('-DEU5ACCESS_5D52_SETTINGS_CLOSE','-DEU5ACCESS_5D52_CONTROL_STATES')}
$libraries=@('-lkernel32','-ladvapi32','-luser32')
if($SettingsEdit){
 $flags+='-DEU5ACCESS_5D52_SETTINGS_EDIT'
 $libraries+='-lshell32'
}
if($UnifiedFrontend){$flags+='-DEU5ACCESS_5D52_UNIFIED_FRONTEND'}
if($MenuRepair){$flags+='-DEU5ACCESS_5D52_MENU_REPAIR'}
if($AdaptiveRead){
 $flags+='-DEU5ACCESS_5D52_ADAPTIVE_READ'
 $adaptiveFixture='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
 $adaptiveFixtureHash='54277FB590B96577C3E9DF92F9B9EDD5BA308583518464850008F003E7059B73'
 if((Get-FileHash -LiteralPath $adaptiveFixture).Hash -cne $adaptiveFixtureHash){throw 'ADAPTIVE_FIXTURE_IMAGE_MISMATCH'}
 $env:EU5_ADAPTIVE_FIXTURE_EXE=$adaptiveFixture
}
$test=Join-Path $attempt 'fixture.exe'
$ir=Join-Path $attempt 'read-stage.ll'
$dll=Join-Path $attempt 'EU5AccessCore.dll'
& $compiler @flags -o $test $testSource @libraries
if($LASTEXITCODE){throw 'CORE_FIXTURE_BUILD_FAILED'}
$result=@(& $test)
if($LASTEXITCODE -or ($result -join ' ') -notmatch '^PASS core_5d52_read_stage checks=\d+ game_calls=0'){throw 'CORE_FIXTURE_FAILED'}
if($AdaptiveRead -and (Get-FileHash -LiteralPath $adaptiveFixture).Hash -cne $adaptiveFixtureHash){throw 'ADAPTIVE_FIXTURE_IMAGE_CHANGED'}
if($menuValues){
 $menuTest=Join-Path $attempt 'menu-fixture.exe'
 & $compiler @flags -o $menuTest $menuTestSource @libraries
 if($LASTEXITCODE){throw 'MENU_FIXTURE_BUILD_FAILED'}
 $menuTestResult=@(& $menuTest)
 if($LASTEXITCODE -or ($menuTestResult -join ' ') -notmatch '^PASS db67_menu_extras checks=\d+ private_payload_leaks=0 game_calls=0'){
  throw 'MENU_FIXTURE_FAILED'
 }
 $result+=$menuTestResult
}
& $compiler @flags -S -emit-llvm -o $ir $source
if($LASTEXITCODE){throw 'CORE_IR_BUILD_FAILED'}
$irHash=(Get-FileHash -LiteralPath $ir).Hash
$definitions=@([regex]::Matches([IO.File]::ReadAllText($ir),'(?m)^define\b[^\r\n@]*@([A-Za-z_$][A-Za-z0-9_.$-]*)\s*\(')|ForEach-Object{$_.Groups[1].Value})
foreach($symbol in @('EU5AccessAutoRun','s67_input_thread','s67_keyboard_proc')){
 if($symbol -cnotin $definitions){throw ('MISSING_CORE_SYMBOL '+$symbol)}
}
$forbidden='^(db_start|post_activation|activation_message_proc|request_menu_activation|request_credits_back|keyboard_proc|input_thread|dm_step|mp_step|lg_step|ca_step|sp_step|ng_step|ld_step|st_step)'
if(!$CreditsActions){$forbidden+='|^(s67_actor|s67r_target)'}
if(!$tester){$forbidden+='|^s67t_(post|native|binding|message_proc)'}
if(@($definitions|Where-Object{$_ -match $forbidden}).Count -or
   ($tester -and 's67t_message_proc' -cnotin $definitions) -or
   ($CreditsActions -and 's67_actor_message_proc' -cnotin $definitions)){
 throw 'ACTOR_SCOPE_MISMATCH'
}
& $compiler cc -target x86_64-windows-gnu -shared -o $dll $ir @libraries
if($LASTEXITCODE -or (Get-FileHash -LiteralPath $ir).Hash -cne $irHash){throw 'CORE_LINK_OR_IR_CHANGED'}
foreach($entry in $sources+$proof){if((Get-FileHash -LiteralPath $entry.Path).Hash -cne $entry.Hash){throw 'CORE_SOURCE_OR_PROOF_CHANGED'}}
$tag=if($UnifiedFrontend){'5D52-unified-frontend-20261209'}elseif($SettingsEdit){'5D52-settings-edit-20261209'}elseif($SettingsPointFix){'5D52-settings-point-20261209'}elseif($SettingsKeysFix){'5D52-settings-keys-fix-20261209'}elseif($SettingsKeys){'5D52-settings-keys-20261209'}elseif($FrontendContent){'5D52-frontend-content-20261209'}elseif($OverlayNavigation){'5D52-overlay-navigation-20261209'}elseif($CreditsActions){'5D52-credits-keys-20261209'}elseif($PublicNavigation){'5D52-public-navigation-20261208'}elseif($menuValues){'5D52-menu-values-20261202'}elseif($rectFix){'5D52-tester-rect-20261202'}elseif($tester){'5D52-tester-ok-20261202'}else{'5D52-frontend-read-20261202'}
$kind=if($SettingsKeys){'EU55D52SettingsKeysCoreBuild'}elseif($FrontendContent){'EU55D52FrontendContentCoreBuild'}elseif($OverlayNavigation){'EU55D52OverlayNavigationCoreBuild'}elseif($CreditsActions){'EU55D52CreditsKeysCoreBuild'}elseif($PublicNavigation){'EU55D52PublicNavigationCoreBuild'}elseif($menuValues){'EU55D52MenuValuesCoreBuild'}elseif($tester){'EU55D52TesterCoreBuild'}else{'EU55D52PublicReadCoreBuild'}
if($MenuRepair){$tag='5D52-menu-repair-20261209';$kind='EU55D52MenuRepairCoreBuild'}
if($SettingsRepair){$tag='5D52-settings-repair-20261209';$kind='EU55D52SettingsRepairCoreBuild'}
if($AdaptiveRead){$tag='adaptive-read-20261210';$kind='EU5AdaptiveReadCoreBuild'}
if($EnglishRead){$tag='adaptive-english-dialog-20261210';$kind='EU5AdaptiveEnglishCoreBuild'}
$scope=if($UnifiedFrontend){'Unified public widget traversal, standard value edits, settings footer, collapsible groups, save-list navigation and scenario selection. Candidate without a runtime trial.'}
       elseif($SettingsEdit){'Settings checkboxes, Restore and Save, Achievements filters and close, Load Game and Recommended Countries Back. Candidate without a runtime trial.'}
       elseif($SettingsKeys){'Settings tabs, close when clean, and checkbox readback, with existing public frontend navigation.'}
       elseif($FrontendContent){'Public navigation and content in Settings, Achievements, Load Game and Recommended Countries. Includes verified Tester and Credits actions.'}
       elseif($OverlayNavigation){'Public header and tab navigation in Settings and Achievements. Includes verified Tester and Credits actions.'}
       elseif($CreditsActions){'Physical Open Credits and Back on 5D52 with paired HWND events and fresh GUI acknowledgement. Hardware Tester and public menu navigation included.'}
       elseif($PublicNavigation){'Public button navigation trial on Hardware Tester and main menu. Enter uses the selected tester OK with the verified tester actor.'}
       elseif($menuValues){'Tester OK and read-only menu values from the actual GUI, with private speech for visible account and Continue captions.'}
       elseif($tester){'Public front end with physical Enter/Escape only on the confirmed tester. No menu actor, bridge, account or save values.'}
       else{'Read-only hardware tester, nine public menu captions and full Credits. No activation, bridge, account or save values.'}
if($MenuRepair){$scope='Restored Credits and public menu read continuity. Menu opens Settings, Achievements and Load Game, with the unified frontend.'}
if($SettingsRepair){$scope='Public Button captions, clean Settings close, paired CheckButton callbacks, closed dropdown hit proof and standard enum receiver classes.'}
if($AdaptiveRead){$scope='In-process adaptive GUI reads from verified RTTI and registry candidates. Exact 5D52 admission remains required for native actions.'}
if($EnglishRead){$scope='Adaptive public frontend reading in English and Polish. The game language is recognized from validated public captions.'}
$record=[ordered]@{Kind=$kind;Schema=1;ExpectedExeHash=$expected;CoreTag=$tag
 Core=$dll;CoreHash=(Get-FileHash -LiteralPath $dll).Hash;LinkedIR=$ir;LinkedIRHash=$irHash
 Werror=$true;SelfTest=$result;Definitions=$definitions;Sources=$sources;RuntimeReaderProof=$proof
 Scope=$scope;DllRuntimeTrial=$false;ActionsEnabled=$tester;Installed=$false}
$record|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $canonical -Encoding utf8
$result
'RECEIPT='+$canonical
'CORE_HASH='+$record.CoreHash
