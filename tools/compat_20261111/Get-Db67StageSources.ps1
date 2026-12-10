function Get-Db67StageSources {
 param([Parameter(Mandatory)][string]$Workspace,[ValidateSet('All','Worker','Reader','NativePreflight','Picker','Actor','Animation')][string]$Fixture='All')
 $root=[IO.Path]::GetFullPath($Workspace)
 $queue=[Collections.Generic.Queue[string]]::new()
 $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 $entries=@('native/db67_menu_extras_selftest.c','native/db67_credits_content_selftest.c','native/db67_tester_reader_selftest.c','native/db67_tester_dispatch_selftest.c','native/db67_stage_core.c','native/db67_stage_reader_selftest.c','native/db67_stage_actor_selftest.c',
  'native/db67_stage_worker_selftest.c','native/db67_mode_selftest.c','native/db67_input_readiness_selftest.c','native/db67_native_preflight_selftest.c','native/db67_propagation_metadata_selftest.c','native/db67_animation_contract_growth_selftest.c','native/db67_stage_picker_point_selftest.c')
 if($Fixture -eq 'Worker'){$entries=@('native/db67_stage_worker_selftest.c')}
 if($Fixture -eq 'Reader'){$entries=@('native/db67_stage_reader_selftest.c')}
 if($Fixture -eq 'NativePreflight'){$entries=@('native/db67_native_preflight_selftest.c')}
 if($Fixture -eq 'Picker'){$entries=@('native/db67_stage_picker_point_selftest.c')}
 if($Fixture -eq 'Actor'){$entries=@('native/db67_stage_actor_selftest.c')}
 if($Fixture -eq 'Animation'){$entries=@('native/db67_animation_contract_growth_selftest.c')}
 foreach($file in $entries){
  $queue.Enqueue((Join-Path $root $file))
 }
 while($queue.Count){
  $path=[IO.Path]::GetFullPath($queue.Dequeue())
  if(-not $path.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'STAGE_INCLUDE_OUTSIDE_PROJECT'}
  if(-not $seen.Add($path)){continue}
  $text=[IO.File]::ReadAllText($path)
  foreach($match in [regex]::Matches($text,'(?m)^\s*#\s*include\s*"([^"]+)"')){
   $queue.Enqueue((Join-Path (Split-Path -Parent $path) $match.Groups[1].Value))
  }
 }
 foreach($file in @('tools/compat_20261111/Get-Db67StageSources.ps1','tools/Build-EU5Db67Stage.ps1')){[void]$seen.Add((Join-Path $root $file))}
 @($seen | Sort-Object | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
}
