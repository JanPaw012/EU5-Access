# Synthetic current/progress/retired/read-cost schema and NoClobber checks. Never execute a reader's top level,
# inspect a process, read game memory, start EU5 or call native game code.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$readerPath=Join-Path $PSScriptRoot 'Read-EU5TooltipReadCostLog-20261020.ps1'
$wrapperPath=Join-Path $PSScriptRoot 'Read-EU5TooltipReadCostEvidence-20261020.ps1'
$readerHash=(Get-FileHash -LiteralPath $readerPath -Algorithm SHA256).Hash
$wrapperHash=(Get-FileHash -LiteralPath $wrapperPath -Algorithm SHA256).Hash
$testHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$tokens=$null;$parseErrors=$null
$readerAst=[Management.Automation.Language.Parser]::ParseFile($readerPath,[ref]$tokens,[ref]$parseErrors)
if($parseErrors.Count){throw 'TOOLTIP_RETIREMENT_READER_AST_INVALID'}
$null=[Management.Automation.Language.Parser]::ParseFile($wrapperPath,[ref]$tokens,[ref]$parseErrors)
if($parseErrors.Count){throw 'TOOLTIP_RETIREMENT_WRAPPER_AST_INVALID'}
$reader=Get-Content -LiteralPath $readerPath -Raw
$matches=[regex]::Matches($reader,'(?m)^\$schema=''([^'']+)''\r?$')
if($matches.Count -ne 1){throw 'TOOLTIP_RETIREMENT_SCHEMA_NOT_UNIQUE'}
$schema=$matches[0].Groups[1].Value
if(-not $schema.StartsWith('^') -or -not $schema.EndsWith('$')){throw 'TOOLTIP_RETIREMENT_SCHEMA_NOT_ANCHORED'}
$retiredMatches=[regex]::Matches($reader,'(?m)^\$retiredSchema=''([^'']+)''\r?$')
if($retiredMatches.Count -ne 1){throw 'TOOLTIP_RETIREMENT_RECORD_SCHEMA_NOT_UNIQUE'}
$retiredSchema=$retiredMatches[0].Groups[1].Value
if(-not $retiredSchema.StartsWith('^') -or -not $retiredSchema.EndsWith('$')){throw 'TOOLTIP_RETIREMENT_RECORD_NOT_ANCHORED'}
$costMatches=[regex]::Matches($reader,'(?m)^\$readCostSchema=''([^'']+)''\r?$')
if($costMatches.Count -ne 1){throw 'TOOLTIP_READ_COST_SCHEMA_NOT_UNIQUE'}
$readCostSchema=$costMatches[0].Groups[1].Value
if(-not $readCostSchema.StartsWith('^') -or -not $readCostSchema.EndsWith('$')){throw 'TOOLTIP_READ_COST_SCHEMA_NOT_ANCHORED'}
$childMatches=[regex]::Matches($reader,'(?m)^\$childPreparationSchema=''([^'']+)''\r?$')
if($childMatches.Count -ne 1){throw 'TOOLTIP_CHILD_PREPARATION_SCHEMA_NOT_UNIQUE'}
$childPreparationSchema=$childMatches[0].Groups[1].Value
$keyMatches=[regex]::Matches($reader,'(?m)^\$panelKeySchema=''([^'']+)''\r?$')
if($keyMatches.Count -ne 1){throw 'TOOLTIP_PANEL_KEY_SCHEMA_NOT_UNIQUE'}
$panelKeySchema=$keyMatches[0].Groups[1].Value
# Only these function definitions are evaluated. All real process and
# installation code remains unexecuted data in the parsed source file.
foreach($functionName in @('TestTooltipMetadataLine','TestTooltipRetiredMetadataLine','TestTooltipReadCostLine',
    'TestTooltipReadCostLines','TestTooltipChildPreparationLine','TestTooltipPanelKeyLine','TestTooltipPanelKeyLines','WriteTooltipReportNoClobber')) {
    $definitions=@($readerAst.FindAll({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq $functionName},$true))
    if($definitions.Count -ne 1){throw 'TOOLTIP_RETIREMENT_FUNCTION_NOT_UNIQUE'}
    . ([scriptblock]::Create($definitions[0].Extent.Text))
}
$base='stage=complete serial=10 kind=2 transport=1 engine=3 engine_stage=141 presentation=2 source=1 context=2 nodes=0 segments=0 length=0 depth=1 fragments=1 links=1 speech=1 elapsed_ms=1200 source_calls=13 source_us=1000 source_max_us=100 actor_us=1100 chain_us=1 expression_calls=1 expression_us=19 expression_max_us=19 environment_reason=0 source_failure=0 natural_phase=14 failure_phase=6 frame_reason=4 read_reason=0 ledger=191 ui_validation=3 validation_reason=0 validation_attempts=0 validation_busy=0 validation_ms=0 hwnd_calls=0 hwnd_ms=0 hwnd_state=0 hwnd_stage=0 hwnd_reason=0 ui_job_calls=0 ui_job_ms=0 ui_job_state=0 ui_job_result=0 ui_job_stage=0 boundary_calls=22 boundary_us=1000 boundary_max_us=100 factory_calls=1 factory_us=13 factory_max_us=13 witness_result=7 witness_stage=5 witness_reader_reason=0 witness_pre_thread=123 witness_post_thread=123 witness_prefab=1abc witness_list_kind=1 witness_list_reason=56 witness_list_mask=255'
$suffix=' profile_serial=10 profile_valid=1 engine_stage_valid=1 expression_profile_valid=1 boundary_profile_valid=1'
$syncSuffix=' sync_state=31 sync_result=0 sync_clause=0 sync_kind=0 sync_reason=0 sync_mask=0'
$progressSuffix=' progress_serial=0 progress_valid=0 progress_phase=0 progress_actor_started=0 progress_callbacks=0'
$full=$base+$suffix+$syncSuffix+$progressSuffix
$zero=$full
foreach($field in @('profile_serial','profile_valid','engine_stage_valid','expression_profile_valid','boundary_profile_valid','engine_stage','source_calls','source_us','source_max_us','actor_us','chain_us','expression_calls','expression_us','expression_max_us','environment_reason','source_failure','boundary_calls','boundary_us','boundary_max_us','factory_calls','factory_us','factory_max_us','sync_state','sync_result','sync_clause','sync_kind','sync_reason','sync_mask','progress_serial','progress_valid','progress_phase','progress_actor_started','progress_callbacks')) {
    $zero=[regex]::Replace($zero,'(?<=\b'+$field+'=)\d+','0')
}
$cases=[Collections.Generic.List[object]]::new()
function AddCase([string]$name,[string]$line,[bool]$accept) {
    $cases.Add([pscustomobject]@{Name=$name;Line=$line;Accept=$accept})
}
AddCase 'current_profile' $full $true
AddCase 'unavailable_profile' $zero $true
AddCase 'navigation_without_request' ($zero.Replace('serial=10 ','serial=0 ')) $true
AddCase 'legacy_default_refused' $base $false
AddCase 'old76DA_schema_refused' ($base+$suffix) $false
AddCase 'wrong_serial' ($full.Replace('profile_serial=10','profile_serial=11')) $false
AddCase 'zero_profile_serial' ($full.Replace('profile_serial=10','profile_serial=0')) $false
AddCase 'zero_request_serial' ($full.Replace(' serial=10 ',' serial=0 ')) $false
AddCase 'missing_provenance' ($full.Replace($suffix,'')) $false
AddCase 'duplicate_provenance' ($full+$suffix) $false
AddCase 'wrong_order' ($full.Replace('profile_valid=1 engine_stage_valid=1','engine_stage_valid=1 profile_valid=1')) $false
AddCase 'private_payload' ($full+' payload=private') $false
AddCase 'unknown_field' ($full+' extra=1') $false
AddCase 'newline' ($full+"`n") $false
AddCase 'negative' ($full.Replace('profile_serial=10','profile_serial=-1')) $false
AddCase 'overflow' ($full.Replace('profile_serial=10','profile_serial=18446744073709551616')) $false
AddCase 'unavailable_nonzero_stage' ($zero.Replace('engine_stage=0 ','engine_stage=141 ')) $false
AddCase 'valid_stage_zero' ($full.Replace('engine_stage=141 ','engine_stage=0 ')) $false
foreach($flag in @('profile_valid','engine_stage_valid','expression_profile_valid','boundary_profile_valid')) {
    AddCase ('bad_bool_'+$flag) ($full.Replace($flag+'=1',$flag+'=2')) $false
    AddCase ('missing_bool_'+$flag) ($full.Replace(' '+$flag+'=1','')) $false
    if($flag -ne 'profile_valid'){AddCase ('unavailable_flag_'+$flag) ($zero.Replace($flag+'=0',$flag+'=1')) $false}
}
foreach($field in @('source_calls','source_us','source_max_us','actor_us','chain_us','environment_reason','source_failure','expression_calls','expression_us','expression_max_us','boundary_calls','boundary_us','boundary_max_us','factory_calls','factory_us','factory_max_us')) {
    AddCase ('unavailable_value_'+$field) ([regex]::Replace($zero,'(?<=\b'+$field+'=)0\b','1')) $false
}
AddCase 'expression_false_with_data' ($full.Replace('expression_profile_valid=1','expression_profile_valid=0')) $false
AddCase 'boundary_false_with_data' ($full.Replace('boundary_profile_valid=1','boundary_profile_valid=0')) $false
AddCase 'list_kind_bounds' ($full.Replace('witness_list_kind=1','witness_list_kind=3')) $false
AddCase 'list_reason_bounds' ($full.Replace('witness_list_reason=56','witness_list_reason=57')) $false
AddCase 'list_mask_bounds' ($full.Replace('witness_list_mask=255','witness_list_mask=256')) $false
$preEngine=$zero.Replace('profile_serial=0','profile_serial=10').Replace('profile_valid=0 engine_stage_valid=0','profile_valid=1 engine_stage_valid=0').Replace('source_calls=0 ','source_calls=1 ').Replace('source_failure=0 ','source_failure=2 ')
AddCase 'pre_engine_source_refusal' $preEngine $true
# Provider diagnostics are independent of transport profile availability.
AddCase 'sync_with_unavailable_profile' ($zero.Replace('sync_state=0 ','sync_state=31 ')) $true
AddCase 'no_sync_attempt' ($full.Replace('sync_state=31 ','sync_state=0 ')) $true
AddCase 'all_sync_bounds' ($full.Replace('sync_state=31','sync_state=63').Replace('sync_result=0','sync_result=20').Replace('sync_clause=0','sync_clause=25').Replace('sync_kind=0','sync_kind=2').Replace('sync_reason=0','sync_reason=56').Replace('sync_mask=0','sync_mask=255')) $true
AddCase 'sync_without_request_serial' ($zero.Replace('serial=10 ','serial=0 ').Replace('sync_state=0 ','sync_state=1 ')) $false
AddCase 'missing_sync_suffix' ($base+$suffix) $false
AddCase 'old_AFAF_current_refused' ($base+$suffix+$syncSuffix) $false
AddCase 'duplicate_sync_suffix' ($full+$syncSuffix) $false
AddCase 'wrong_sync_order' ($full.Replace('sync_result=0 sync_clause=0','sync_clause=0 sync_result=0')) $false
AddCase 'private_sync_payload' ($full+' sync_payload=private') $false
AddCase 'orphan_sync_milestone' ($full.Replace('sync_state=31 ','sync_state=2 ')) $false
AddCase 'missing_sync_ancestor' ($full.Replace('sync_state=31 ','sync_state=29 ')) $false
foreach($field in @('sync_result','sync_clause','sync_kind','sync_reason','sync_mask')) {
    AddCase ('unavailable_'+$field) ([regex]::Replace($zero,'(?<=\b'+$field+'=)0\b','1')) $false
}
foreach($field in @('sync_state','sync_result','sync_clause','sync_kind','sync_reason','sync_mask')) {
    AddCase ('missing_'+$field) ([regex]::Replace($full,' '+$field+'=\d+','')) $false
    AddCase ('negative_'+$field) ([regex]::Replace($full,'(?<=\b'+$field+'=)\d+','-1')) $false
    AddCase ('overflow_'+$field) ([regex]::Replace($full,'(?<=\b'+$field+'=)\d+','18446744073709551616')) $false
}
foreach($entry in @(@('sync_state',64),@('sync_result',21),@('sync_clause',26),@('sync_kind',3),@('sync_reason',57),@('sync_mask',256))) {
    AddCase ('range_'+$entry[0]) ([regex]::Replace($full,'(?<=\b'+$entry[0]+'=)\d+',[string]$entry[1])) $false
}
function SetMetadataValue([string]$line,[string]$field,[string]$value) {
    [regex]::Replace($line,'(?<=\b'+$field+'=)[^ ]+',$value)
}
$progress=SetMetadataValue $zero 'progress_serial' '10'
$progress=SetMetadataValue $progress 'progress_valid' '1'
$progress=SetMetadataValue $progress 'progress_phase' '4'
$progress=SetMetadataValue $progress 'progress_actor_started' '1'
$progress=SetMetadataValue $progress 'progress_callbacks' '2147483647'
AddCase 'progress_independent_of_profile' $progress $true
foreach($phase in 1..4){AddCase ('progress_phase_'+$phase) (SetMetadataValue $progress 'progress_phase' ([string]$phase)) $true}
foreach($change in @(@('progress_serial','11'),@('progress_phase','0'),@('progress_phase','5'),
    @('progress_actor_started','2'),@('progress_callbacks','2147483648'),@('progress_callbacks','-1'))){
    AddCase ('progress_invalid_'+$change[0]+'_'+$change[1]) (SetMetadataValue $progress $change[0] $change[1]) $false
}
foreach($field in @('progress_serial','progress_phase','progress_actor_started','progress_callbacks')) {
    AddCase ('progress_unavailable_'+$field) (SetMetadataValue $zero $field '1') $false
}
foreach($field in @('progress_serial','progress_valid','progress_phase','progress_actor_started','progress_callbacks')) {
    AddCase ('progress_missing_'+$field) ([regex]::Replace($full,' '+$field+'=\d+','')) $false
    AddCase ('progress_overflow_'+$field) (SetMetadataValue $full $field '18446744073709551616') $false
}
$retired='stage=retired serial=10 kind=2 source=1abc context=2def transport=3 engine=3 ui_result_valid=1 ui_result=12 elapsed_ms=2200 profile_serial=10 profile_valid=1 engine_stage=282 engine_stage_valid=1 source_calls=52 source_us=597275 source_max_us=15331 actor_us=1135095 chain_us=0 environment_reason=0 source_failure=0 boundary_profile_valid=1 boundary_calls=7 boundary_us=1000 factory_calls=1 factory_us=12 provider_valid=1 natural_phase=14 failure_phase=6 witness_result=7 witness_stage=5 witness_list_kind=1 witness_list_reason=56 witness_list_mask=136 sync_state=1 sync_result=7 sync_clause=17 sync_kind=2 sync_reason=56 sync_mask=4'
if(([regex]::Matches($retired,'(?:^| )[a-z_]+=')).Count -ne 40){throw 'RETIRED_FIXTURE_FIELD_COUNT'}
AddCase 'retired_actual_shape' $retired $true
AddCase 'retired_quarantine' (SetMetadataValue $retired 'natural_phase' '15') $true
$retiredZero=$retired
$profileFields=@('profile_serial','profile_valid','engine_stage','engine_stage_valid','source_calls','source_us',
    'source_max_us','actor_us','chain_us','environment_reason','source_failure','boundary_profile_valid',
    'boundary_calls','boundary_us','factory_calls','factory_us')
$providerFields=@('provider_valid','natural_phase','failure_phase','witness_result','witness_stage',
    'witness_list_kind','witness_list_reason','witness_list_mask','sync_state','sync_result','sync_clause',
    'sync_kind','sync_reason','sync_mask')
foreach($field in $profileFields+$providerFields+@('ui_result_valid','ui_result')) {
    $retiredZero=SetMetadataValue $retiredZero $field '0'
}
AddCase 'retired_unavailable_all' $retiredZero $true
AddCase 'retired_unknown_ui' (SetMetadataValue (SetMetadataValue $retired 'ui_result_valid' '0') 'ui_result' '0') $true
AddCase 'retired_root_kind' (SetMetadataValue $retired 'kind' '1') $true
$retiredNoProfile=$retired
foreach($field in $profileFields){$retiredNoProfile=SetMetadataValue $retiredNoProfile $field '0'}
AddCase 'retired_provider_independent' $retiredNoProfile $true
foreach($change in @(@('serial','0'),@('kind','0'),@('kind','3'),@('profile_serial','11'),
    @('ui_result_valid','0'),@('natural_phase','6'),@('failure_phase','17'),@('witness_result','21'),
    @('witness_stage','13'),@('witness_list_kind','3'),@('witness_list_reason','57'),@('witness_list_mask','256'),
    @('sync_state','2'),@('sync_state','64'),@('sync_result','21'),@('sync_clause','26'),
    @('sync_kind','3'),@('sync_reason','57'),@('sync_mask','256'))){
    AddCase ('retired_bad_'+$change[0]) (SetMetadataValue $retired $change[0] $change[1]) $false
}
foreach($field in $profileFields) {
    if($field -eq 'profile_valid'){continue}
    AddCase ('retired_unavailable_profile_'+$field) (SetMetadataValue $retiredZero $field '1') $false
}
foreach($field in $providerFields) {
    if($field -eq 'provider_valid'){continue}
    AddCase ('retired_unavailable_provider_'+$field) (SetMetadataValue $retiredZero $field '1') $false
}
$retiredNames=@([regex]::Matches($retired,'(?:^| )(?<name>[a-z_]+)=') | ForEach-Object {$_.Groups['name'].Value})
foreach($field in $retiredNames) {
    AddCase ('retired_missing_'+$field) ([regex]::Replace($retired,'(?:^| )'+$field+'=[^ ]+','')) $false
    AddCase ('retired_duplicate_'+$field) ($retired+' '+$field+'=0') $false
    AddCase ('retired_nonnumeric_'+$field) (SetMetadataValue $retired $field 'private') $false
    if($field -eq 'stage'){continue}
    $overflow=if($field -in @('source','context')){'10000000000000000'}else{'18446744073709551616'}
    AddCase ('retired_overflow_'+$field) (SetMetadataValue $retired $field $overflow) $false
}
foreach($field in @('ui_result_valid','profile_valid','engine_stage_valid','boundary_profile_valid','provider_valid')) {
    AddCase ('retired_bad_bool_'+$field) (SetMetadataValue $retired $field '2') $false
}
AddCase 'retired_CR' ($retired+"`r") $false
AddCase 'retired_LF' ($retired+"`n") $false
AddCase 'retired_extra_private' ($retired+' payload=private') $false
AddCase 'retired_with_progress' ($retired+$progressSuffix) $false
AddCase 'retired_current_hybrid' ($full.Replace('stage=complete ','stage=retired ')) $false
AddCase 'retired_wrong_order' ($retired.Replace('ui_result_valid=1 ui_result=12','ui_result=12 ui_result_valid=1')) $false
$checks=0;$accepted=0;$rejected=0
foreach($case in $cases) {
    $actual=TestTooltipMetadataLine $case.Line
    if($actual -ne $case.Accept){throw ('TOOLTIP_RETIREMENT_SCHEMA_FAILED: '+$case.Name)}
    ++$checks;if($actual){++$accepted}else{++$rejected}
}
$readCostChecks=0
$readCost='stage=read_cost serial=10 valid=1 full_proofs=4 memo_hits=8 final_us=200 wait_samples=3 wait_skipped=6 wait_result=1 wait_stage=7 wait_reader_reason=2 pre_result=4 post_result=0'
$costZero=$readCost
$costMetrics=@('full_proofs','memo_hits','final_us','wait_samples','wait_skipped',
    'wait_result','wait_stage','wait_reader_reason','pre_result','post_result')
foreach($field in @('valid')+$costMetrics){$costZero=SetMetadataValue $costZero $field '0'}
$costCases=[Collections.Generic.List[object]]::new()
function AddCostCase([string]$name,[string]$line,[bool]$accept) {
    $costCases.Add([pscustomobject]@{Name=$name;Line=$line;Accept=$accept})
}
AddCostCase 'terminal_valid' $readCost $true
AddCostCase 'unavailable' $costZero $true
AddCostCase 'valid_without_measurements' (SetMetadataValue $costZero 'valid' '1') $true
AddCostCase 'old_current' $full $false
AddCostCase 'old_retired' $retired $false
AddCostCase 'zero_serial' (SetMetadataValue $costZero 'serial' '0') $false
AddCostCase 'wrong_order' ($readCost.Replace('valid=1 full_proofs=4','full_proofs=4 valid=1')) $false
AddCostCase 'unknown_private' ($readCost+' payload=private') $false
AddCostCase 'CR' ($readCost+"`r") $false
AddCostCase 'LF' ($readCost+"`n") $false
AddCostCase 'leading_space' (' '+$readCost) $false
AddCostCase 'trailing_space' ($readCost+' ') $false
AddCostCase 'bad_bool' (SetMetadataValue $readCost 'valid' '2') $false
$registrationCost=$readCost+' registration_schema=1 registration_polls=101 registration_skipped=100'
AddCostCase 'registration_v1' $registrationCost $true
AddCostCase 'registration_zero' ($costZero+' registration_schema=1 registration_polls=0 registration_skipped=0') $true
AddCostCase 'registration_unavailable' ($costZero+' registration_schema=1 registration_polls=1 registration_skipped=0') $false
AddCostCase 'registration_missing_polls' ($readCost+' registration_schema=1 registration_skipped=0') $false
AddCostCase 'registration_missing_skipped' ($readCost+' registration_schema=1 registration_polls=1') $false
AddCostCase 'registration_unknown_version' ($registrationCost.Replace('registration_schema=1','registration_schema=2')) $false
AddCostCase 'registration_excess_skips' ($registrationCost.Replace('registration_skipped=100','registration_skipped=102')) $false
AddCostCase 'registration_nonnumeric' ($registrationCost.Replace('registration_polls=101','registration_polls=private')) $false
AddCostCase 'registration_overflow' ($registrationCost.Replace('registration_polls=101','registration_polls=4294967296')) $false
AddCostCase 'registration_negative' ($registrationCost.Replace('registration_skipped=100','registration_skipped=-1')) $false
AddCostCase 'registration_duplicate' ($registrationCost+' registration_polls=0') $false
AddCostCase 'registration_unknown_private' ($registrationCost+' payload=private') $false
$costNames=@('stage','serial','valid')+$costMetrics
foreach($field in $costNames) {
    AddCostCase ('missing_'+$field) ([regex]::Replace($readCost,'(?:^| )'+$field+'=[^ ]+','')) $false
    AddCostCase ('duplicate_'+$field) ($readCost+' '+$field+'=0') $false
    AddCostCase ('nonnumeric_'+$field) (SetMetadataValue $readCost $field 'private') $false
    if($field -eq 'stage'){continue}
    AddCostCase ('negative_'+$field) (SetMetadataValue $readCost $field '-1') $false
    AddCostCase ('overflow_'+$field) (SetMetadataValue $readCost $field '18446744073709551616') $false
}
foreach($field in $costMetrics) {
    AddCostCase ('unavailable_nonzero_'+$field) (SetMetadataValue $costZero $field '1') $false
}
foreach($field in @('serial','full_proofs','memo_hits','final_us','wait_samples','wait_skipped')) {
    AddCostCase ('u64_max_'+$field) (SetMetadataValue $readCost $field '18446744073709551615') $true
}
foreach($field in @('wait_result','pre_result','post_result')) {
    AddCostCase ('result_max_'+$field) (SetMetadataValue $readCost $field '20') $true
    AddCostCase ('result_outside_'+$field) (SetMetadataValue $readCost $field '21') $false
}
foreach($field in @('wait_stage','wait_reader_reason')) {
    AddCostCase ('stage_reason_max_'+$field) (SetMetadataValue $readCost $field '12') $true
    AddCostCase ('stage_reason_outside_'+$field) (SetMetadataValue $readCost $field '13') $false
}
foreach($case in $costCases) {
    $actual=TestTooltipReadCostLine $case.Line
    if($actual -ne $case.Accept){throw ('TOOLTIP_READ_COST_SCHEMA_FAILED: '+$case.Name)}
    ++$checks;++$readCostChecks;if($actual){++$accepted}else{++$rejected}
}
$cost64=@(1..64 | ForEach-Object {SetMetadataValue $costZero 'serial' ([string]$_)})
$costFileCases=@(
    @{Lines=@();Accept=$true},
    @{Lines=@($readCost);Accept=$true},
    @{Lines=@($readCost,(SetMetadataValue $readCost 'serial' '11'));Accept=$true},
    @{Lines=@($readCost,$readCost);Accept=$false},
    @{Lines=@($readCost,$full);Accept=$false},
    @{Lines=@($retired);Accept=$false},
    @{Lines=$cost64;Accept=$true},
    @{Lines=($cost64+@(SetMetadataValue $costZero 'serial' '65'));Accept=$false}
)
foreach($case in $costFileCases) {
    $actual=TestTooltipReadCostLines $case.Lines
    if($actual -ne $case.Accept){throw 'TOOLTIP_READ_COST_FILE_SCHEMA_FAILED'}
    ++$checks;++$readCostChecks;if($actual){++$accepted}else{++$rejected}
}
# The outer wrapper reads BFA0's existing MRW pick tuples as raw numeric
# metadata. Exercise its actual regex, never its process-reading top level.
$releaseText=Get-Content -LiteralPath $wrapperPath -Raw
$activationMatches=[regex]::Matches($releaseText,'(?m)^\s*\$schema=''([^'']+)''\r?$')
if($activationMatches.Count -ne 1){throw 'LOBBY_ACTIVATION_SCHEMA_NOT_UNIQUE'}
$activationSchema=$activationMatches[0].Groups[1].Value
$activationBase='2026-10-20T00:00:00.000Z menu_validation entered=15 native_rejection=5 token=20 result=3'
$pick=' pick_screen=3F800000,00000000,40000000,00000000 pick_point=3F800000,40000000 pick_local=00000000,3F800000'
$activationCases=@(
    @{Line=$activationBase;Accept=$true},
    @{Line=$activationBase+$pick;Accept=$true},
    @{Line=$activationBase+$pick+' target=1abcdef';Accept=$true},
    @{Line=$activationBase+' pick_screen=00000000,00000000';Accept=$false},
    @{Line=$activationBase+' pick_screen=00000000,00000000,00000000,0000000';Accept=$false},
    @{Line=$activationBase+' pick_point=00000000,00000000,00000000';Accept=$false},
    @{Line=$activationBase+' pick_local=0000000G,00000000';Accept=$false},
    @{Line=$activationBase+' pick_point=0';Accept=$false},
    @{Line=$activationBase+' other_tuple=00000000,00000000';Accept=$false},
    @{Line=$activationBase+' payload=private';Accept=$false},
    @{Line='2026-10-20T00:00:00.000Z map_popup_diagnostic clause=48 node=3';Accept=$true},
    @{Line='2026-10-20T00:00:00.000Z map_popup_diagnostic clause=49 node=3';Accept=$true},
    @{Line='2026-10-20T00:00:00.000Z map_popup_diagnostic clause=50 node=3';Accept=$true},
    @{Line='2026-10-20T00:00:00.000Z map_popup_diagnostic clause=48 popup_name=private';Accept=$false}
)
foreach($case in $activationCases){
    if(($case.Line -cmatch $activationSchema) -ne $case.Accept){throw 'LOBBY_ACTIVATION_SCHEMA_FAILED'}
    ++$checks;if($case.Accept){++$accepted}else{++$rejected}
}
$childBase='v=1 stage=child_prepare intent=42 planned_serial=12 committed=1 samples=1 computed=10 result=10 queued=1 key_age_ms=80 proofs=1 unscoped=0 memo=17 scopes=1 max_proofs=1 read_us=50000 final_us=10000 total_us=60000 clause=0 detail=0 reason=0 native_calls=0'
$childFailed=$childBase.Replace('planned_serial=12','planned_serial=0').Replace('committed=1','committed=0').Replace('queued=1','queued=0').Replace('result=10','result=13').Replace('clause=0','clause=5')
$childEmpty=$childFailed.Replace('samples=1','samples=0').Replace('computed=10','computed=5')
$childCases=@(
 @{Line=$childBase;Accept=$true},@{Line=$childFailed;Accept=$true},@{Line=$childEmpty;Accept=$true},
 @{Line=$childBase.Replace('max_proofs=1','max_proofs=2');Accept=$true},
 @{Line=$childBase.Replace('intent=42','intent=0');Accept=$false},
 @{Line=$childBase.Replace('intent=42','intent=18446744073709551616');Accept=$false},
 @{Line=$childBase.Replace('committed=1','committed=0');Accept=$false},
 @{Line=$childBase.Replace('planned_serial=12','planned_serial=0');Accept=$false},
 @{Line=$childBase.Replace('samples=1','samples=2');Accept=$false},
 @{Line=$childEmpty.Replace('computed=5','computed=0');Accept=$false},
 @{Line=$childFailed.Replace('computed=10','computed=14');Accept=$false},
 @{Line=$childFailed.Replace('result=13','result=14');Accept=$false},
 @{Line=$childBase.Replace('native_calls=0','native_calls=1');Accept=$false},
 @{Line=$childBase.Replace('clause=0','clause=23');Accept=$false},
 @{Line=$childBase+' body=private';Accept=$false},@{Line=$childBase+"`n";Accept=$false},
 @{Line=$childBase.Replace(' scopes=1','');Accept=$false}
)
foreach($case in $childCases){
 if((TestTooltipChildPreparationLine $case.Line) -ne $case.Accept){throw 'TOOLTIP_CHILD_PREPARATION_FIXTURE_FAILED'}
 ++$checks;if($case.Accept){++$accepted}else{++$rejected}
}
$keyBase='v=1 stage=panel_key intent=42 action=5 committed=1 samples=1 computed=0 result=0 job_state=0 abandoned=0 invalidated=0 depth_before=1 depth_after=1 area_before=0 area_after=1 content_before=1 content_after=1 link_before=0 link_after=0 proofs=1 unscoped=4 memo=19 scopes=1 max_proofs=1 read_us=50000 final_us=10000 total_us=60000 job_wait_ms=94 clause=0 detail=0 reason=0 native_calls=0'
$keyEmpty=$keyBase.Replace('committed=1','committed=0').Replace('samples=1','samples=0').Replace('computed=0','computed=5').Replace('result=0','result=12').Replace('job_state=0','job_state=1').Replace('abandoned=0','abandoned=1')
$keyCases=@(
 @{Line=$keyBase;Accept=$true},@{Line=$keyEmpty;Accept=$true},
 @{Line=$keyBase.Replace('max_proofs=1','max_proofs=2').Replace('proofs=1 ','proofs=2 ');Accept=$true},
 @{Line=$keyBase.Replace('intent=42','intent=0');Accept=$false},
 @{Line=$keyBase.Replace('intent=42','intent=18446744073709551616');Accept=$false},
 @{Line=$keyBase.Replace('samples=1','samples=2');Accept=$false},
 @{Line=$keyEmpty.Replace('computed=5','computed=0');Accept=$false},
 @{Line=$keyBase.Replace('result=0','result=14');Accept=$false},
 @{Line=$keyBase.Replace('job_state=0','job_state=3');Accept=$false},
 @{Line=$keyBase.Replace('content_after=1','content_after=512');Accept=$false},
 @{Line=$keyBase.Replace('link_after=0','link_after=128');Accept=$false},
 @{Line=$keyBase.Replace('depth_after=1','depth_after=17');Accept=$false},
 @{Line=$keyBase.Replace('depth_after=1','depth_after=0');Accept=$false},
 @{Line=$keyBase.Replace('v=1','v=2');Accept=$false},
 @{Line=$keyBase.Replace('clause=0','clause=23');Accept=$false},
 @{Line=$keyBase.Replace('native_calls=0','native_calls=1');Accept=$false},
 @{Line=$keyBase.Replace('job_wait_ms=94','job_wait_ms=4294967296');Accept=$false},
 @{Line=$keyBase+' text=private';Accept=$false},@{Line=$keyBase+"`n";Accept=$false},
 @{Line=$keyBase.Replace(' scopes=1','');Accept=$false}
)
foreach($case in $keyCases) {
 if((TestTooltipPanelKeyLine $case.Line) -ne $case.Accept){throw 'TOOLTIP_PANEL_KEY_FIXTURE_FAILED'}
 ++$checks;if($case.Accept){++$accepted}else{++$rejected}
}
foreach($keyAction in 0..10) {
 if((TestTooltipPanelKeyLine $keyBase.Replace('action=5',('action='+$keyAction))) -ne ($keyAction -in @(1,2,3,4,5,6,7,9))){throw 'TOOLTIP_PANEL_KEY_ACTION_FAILED'}
 ++$checks
}
if(-not(TestTooltipPanelKeyLines @($keyBase,$keyEmpty.Replace('intent=42','intent=43'))) -or
   (TestTooltipPanelKeyLines @($keyBase,$keyEmpty)) -or
   (TestTooltipPanelKeyLines (@(1..129 | ForEach-Object {$keyBase.Replace('intent=42',('intent='+$_))})))){
 throw 'TOOLTIP_PANEL_KEY_PROVENANCE_FAILED'
}
$checks+=3
# Actual CreateNew is exercised on two new own files. A second write to the
# same name must refuse and preserve the first bytes; another GUID succeeds.
$fixtureDirectory=Join-Path $projectDirectory ('build\reports\tooltip-read-cost-schema-own-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $fixtureDirectory
$first=Join-Path $fixtureDirectory 'first.txt';$second=Join-Path $fixtureDirectory 'second.txt'
try {
    WriteTooltipReportNoClobber $first @('synthetic-one')
    $firstHash=(Get-FileHash -LiteralPath $first -Algorithm SHA256).Hash
    $refused=$false
    try{WriteTooltipReportNoClobber $first @('synthetic-overwrite')}catch {
        if($_.Exception -is [IO.IOException] -or $_.Exception.InnerException -is [IO.IOException]){$refused=$true}else{throw}
    }
    if(-not $refused -or (Get-FileHash -LiteralPath $first -Algorithm SHA256).Hash -ne $firstHash){throw 'TOOLTIP_RETIREMENT_NOCLOBBER_FAILED'}
    ++$checks
    WriteTooltipReportNoClobber $second @('synthetic-two')
    if((Get-Content -LiteralPath $second -Raw).Trim() -ne 'synthetic-two'){throw 'TOOLTIP_RETIREMENT_NEW_OUTPUT_FAILED'}
    ++$checks
} finally {
    foreach($path in @($first,$second)){if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}}
    if(Test-Path -LiteralPath $fixtureDirectory){Remove-Item -LiteralPath $fixtureDirectory}
}
if((Get-FileHash -LiteralPath $readerPath -Algorithm SHA256).Hash -ne $readerHash -or
   (Get-FileHash -LiteralPath $wrapperPath -Algorithm SHA256).Hash -ne $wrapperHash -or
   (Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $testHash){throw 'TOOLTIP_RETIREMENT_SCHEMA_SOURCE_CHANGED'}
$result=[ordered]@{CompletedUtc=[DateTime]::UtcNow.ToString('o');Checks=$checks;ReadCostChecks=$readCostChecks;Failures=0;Accepted=$accepted;Rejected=$rejected;ReaderHash=$readerHash;WrapperHash=$wrapperHash;TestHash=$testHash;ActualReaderFunctions=$true;ReaderTopLevelExecuted=$false;AstFiles=2;NoClobber=$true;GameRead=$false;GameStart=$false;NativeGameCalls=$false;Input=$false}
$report=Join-Path $projectDirectory ('build\reports\tooltip-read-cost-schema-20261020-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[guid]::NewGuid().ToString('N')+'.json')
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($result | ConvertTo-Json -Depth 4))
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
& (Join-Path $PSScriptRoot 'Test-EU5TooltipDetailSchema.ps1')
'TOOLTIP_READ_COST_SCHEMA_PASS checks='+$checks+' read_cost='+$readCostChecks+' accepted='+$accepted+' rejected='+$rejected
'TOOLTIP_READ_COST_SCHEMA_REPORT '+$report
