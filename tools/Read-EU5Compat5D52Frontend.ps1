[CmdletBinding()]param([switch]$CurrentSession,[switch]$CreditsAction,[switch]$BuildOnly,[switch]$SurfaceSurvey,[switch]$CreditsRoute,[switch]$ContentSurvey,[switch]$ContentRead,[switch]$SettingsControls,[switch]$FrontendControls,[switch]$SettingsPoint)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$surveyMode=$SurfaceSurvey -or $ContentSurvey -or $ContentRead -or $SettingsControls -or $FrontendControls -or $SettingsPoint
if(($surveyMode -or $CreditsRoute) -and (!$BuildOnly -and !$CurrentSession)){throw 'PROBE_REQUIRES_CURRENT_SESSION'}
if(@($CreditsAction,$SurfaceSurvey,$CreditsRoute,$ContentSurvey,$ContentRead,$SettingsControls,$FrontendControls,$SettingsPoint|Where-Object {$_}).Count -gt 1){throw 'CHOOSE_ONE_PROBE_MODE'}
if(!$BuildOnly -and $CurrentSession){
 $exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
 if((Get-FileHash -LiteralPath $exe).Hash -cne $expected){throw 'EXE_HASH_MISMATCH'}
 $processes=@(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
 if($processes.Count -eq 0){'EU5_CLOSED';return}
 if($processes.Count -ne 1 -or $processes[0].Path -ine $exe){throw 'SESSION_IDENTITY'}
 $session=@{ProcessId=$processes[0].Id;Creation=$processes[0].StartTime.ToFileTimeUtc()}
}elseif(!$BuildOnly){
 $session=Get-Content -LiteralPath (Join-Path $root 'build/reports/compat-5d52-start-20261202-01.json') -Raw|ConvertFrom-Json
 if($session.Kind -cne 'EU55D52ReadOnlyTrialStart' -or $session.ExeHash -cne $expected -or $session.GameStartRequests -ne 1){throw 'SESSION_IDENTITY'}
}
$source=Join-Path $root 'native/compat_5d52_reader_probe.c'
$compiler=Join-Path $root 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$attempt=Join-Path $root ('build/compat-5d52-reader/'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
$cache=Join-Path $root 'build/compat-probe-cache'
foreach($folder in @($attempt,(Join-Path $cache 'global'),(Join-Path $cache 'local'))){
 [void][IO.Directory]::CreateDirectory($folder)
}
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
$env:TEMP=$attempt
$env:TMP=$attempt
$closure=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$pending=[Collections.Generic.Queue[string]]::new()
$pending.Enqueue($source)
while($pending.Count){
 $path=[IO.Path]::GetFullPath($pending.Dequeue())
 if(-not $path.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'SOURCE_OUTSIDE_PROJECT'}
 if(-not $closure.Add($path)){continue}
 foreach($m in [regex]::Matches([IO.File]::ReadAllText($path),'(?m)^\s*#\s*include\s*"([^"]+)"')){
  $pending.Enqueue((Join-Path (Split-Path -Parent $path) $m.Groups[1].Value))
 }
}
[void]$closure.Add($PSCommandPath)
$sources=@($closure|Sort-Object|ForEach-Object{[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$probe=Join-Path $attempt 'reader.exe'
$featureFlags=if($SettingsControls){@('-DEU5ACCESS_5D52_SETTINGS_EDIT','-DEU5ACCESS_5D52_UNIFIED_FRONTEND')}else{@()}
& $compiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function @featureFlags -o $probe $source -lkernel32 -ladvapi32 -luser32
if($LASTEXITCODE){throw 'READ_PROBE_BUILD_FAILED'}
foreach($item in $sources){if((Get-FileHash -LiteralPath $item.Path).Hash -cne $item.Hash){throw 'READ_PROBE_SOURCE_CHANGED'}}
if($BuildOnly){
 'PROBE_BUILD_PASS='+$probe
 return
}
$probeArgs=@([string]$session.ProcessId,[string]$session.Creation)
if($CreditsAction){$probeArgs+='credits-action'}
if($SurfaceSurvey){$probeArgs+='surface-survey'}
if($ContentSurvey){$probeArgs+='content-survey'}
if($ContentRead){$probeArgs+='content-read'}
if($SettingsControls){$probeArgs+='settings-controls'}
if($FrontendControls){$probeArgs+='frontend-controls'}
if($SettingsPoint){$probeArgs+='settings-point'}
if($CreditsRoute){$probeArgs+='credits-route'}
$output=@(& $probe @probeArgs)
$exitCode=$LASTEXITCODE
$json=$output -join [Environment]::NewLine
$value=$json|ConvertFrom-Json
$expectedKind=if($surveyMode){'EU55D52FrontendSurfaceSurvey'}else{'EU55D52FrontendReaderProbe'}
if($value.kind -cne $expectedKind -or $value.pid -ne $session.ProcessId -or
   [string]$value.creation -cne [string]$session.Creation -or $value.game_calls -ne 0 -or
   $value.private_payload_reads -ne 0 -or $value.text_logged -ne $false -or $value.action_ready -ne $false){
 throw 'READ_PROBE_OUTPUT'
}
$report=$attempt+'.json'
$testerOutcome='unobserved'
if($CurrentSession -and !$surveyMode){
 $statusPath=Join-Path $env:LOCALAPPDATA 'EU5Access/inprocess-core.txt'
 $status=Get-Item -LiteralPath $statusPath -ErrorAction SilentlyContinue
 if($status -and $status.LastWriteTimeUtc.ToFileTimeUtc() -ge $session.Creation -and $status.Length -le 400){
  $entry=[IO.File]::ReadAllText($status.FullName)
  if($entry -cmatch '^5d52_tester_close_(ack|refused)( phase=\d+ called=[01] returned=[01] fault=[01] terminal=[1-4])?$'){
   $testerOutcome=$Matches[1]
  }
 }
}
$result=[ordered]@{BuildWerror=$true;ProbeHash=(Get-FileHash -LiteralPath $probe).Hash
 ExpectedExe=$expected;Sources=$sources;ExitCode=$exitCode;TesterOutcome=$testerOutcome;Result=$value}
$result|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $report -Encoding utf8
'REPORT='+$report
if($surveyMode){
 [pscustomobject]@{Identity=$value.identity;Reason=$value.reason;Roots=$value.roots;Rows=@($value.surfaces).Count
  Candidates=@($value.surfaces|Where-Object state -ceq 'candidate').Count;Prioritized=$value.priority_covered
  ButtonCandidates=$value.button_attempts;PublicTabs=$value.public_tabs_verified;ContentKind=$value.content_kind
  ContentNodes=@($value.content).Count;ContentStable=$value.content_stable;ContentLimited=$value.content_limited
  PublicLines=$value.public_lines;VerifiedLines=$value.verified_lines;VerifiedFooter=$value.verified_footer
  VerifiedDetails=$value.verified_details;SettingsControls=@($value.settings_controls).Count
  SettingsStable=$value.settings_controls_stable;ActiveSettingsPage=$value.active_settings_page
  BoundTabs=$value.settings_tabs_bound;CleanCloseBound=$value.settings_clean_close_bound
  ClosePreflight=$value.settings_close_preflight;TabPreflight=$value.settings_tab_preflight
  CloseGuards=$value.settings_close_guards;TabGuards=$value.settings_tab_guards
  PointStage=$value.settings_point_stage;PointType=$value.settings_point_type
  PointMethod=$value.settings_point_method;PointPlain=$value.settings_point_plain}|ConvertTo-Json -Compress
 if($exitCode){exit $exitCode}
 return
}
'TESTER_OUTCOME='+$testerOutcome
$json
if($exitCode){exit $exitCode}
