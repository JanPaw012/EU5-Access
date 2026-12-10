# Schema-only fixtures for the optional numeric witness-list suffix.
# Read the real regex as data. Never execute the reader's top-level code.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$readerPath=Join-Path $PSScriptRoot 'Read-EU5TooltipEvidence.ps1'
$readerHash=(Get-FileHash -LiteralPath $readerPath -Algorithm SHA256).Hash
$testHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$reader=Get-Content -LiteralPath $readerPath -Raw
$schemaLiterals=[regex]::Matches($reader,'(?m)^\$schema=''([^'']+)''\r?$')
if($schemaLiterals.Count -ne 1){throw 'LIST_WITNESS_SCHEMA_LITERAL_NOT_UNIQUE'}
$schema=$schemaLiterals[0].Groups[1].Value
if(-not $schema.StartsWith('^') -or -not $schema.EndsWith('$')){throw 'LIST_WITNESS_SCHEMA_NOT_ANCHORED'}
$cases=[System.Collections.Generic.List[object]]::new()
function AddSchemaCase([string]$name,[string]$line,[bool]$accept) {
    $cases.Add([pscustomobject]@{Name=$name;Line=$line;Accept=$accept})
}
$base='stage=complete serial=1 kind=2 transport=1 engine=3 presentation=2 source=1 context=2 nodes=0 segments=0 length=0 depth=1 fragments=1 links=1 speech=1 elapsed_ms=1200'
$withStage=$base.Replace(' engine=3 ',' engine=3 engine_stage=141 ')
$profile=$withStage+' source_calls=13 source_us=1000 source_max_us=100 actor_us=1100 chain_us=1 expression_calls=0 expression_us=0 expression_max_us=0 environment_reason=0 source_failure=0 natural_phase=14 failure_phase=6 frame_reason=4 read_reason=0 ledger=191 ui_validation=3 validation_reason=0 validation_attempts=0 validation_busy=0 validation_ms=0 hwnd_calls=0 hwnd_ms=0 hwnd_state=0 hwnd_stage=0 hwnd_reason=0 ui_job_calls=0 ui_job_ms=0 ui_job_state=0 ui_job_result=0 ui_job_stage=0 boundary_calls=22 boundary_us=1000 boundary_max_us=100 factory_calls=1 factory_us=13 factory_max_us=13'
$legacy=@($base,$withStage,$profile)
$witnessParts=@(' witness_result=7',' witness_stage=5',' witness_reader_reason=0',' witness_pre_thread=123',' witness_post_thread=123',' witness_prefab=1abc')
$witness=$witnessParts -join ''
$listParts=@(' witness_list_kind=1',' witness_list_reason=56',' witness_list_mask=255')
$list=$listParts -join ''
for($i=0;$i -lt $legacy.Count;++$i) {
    AddSchemaCase ('legacy_'+$i) $legacy[$i] $true
    AddSchemaCase ('witness91C9_'+$i) ($legacy[$i]+$witness) $true
    AddSchemaCase ('list_none_'+$i) ($legacy[$i]+$witness+' witness_list_kind=0 witness_list_reason=0 witness_list_mask=0') $true
    AddSchemaCase ('list_pre_'+$i) ($legacy[$i]+$witness+$list) $true
    AddSchemaCase ('list_post_'+$i) ($legacy[$i]+$witness+' witness_list_kind=2 witness_list_reason=10 witness_list_mask=128') $true
    AddSchemaCase ('list_without_witness_'+$i) ($legacy[$i]+$list) $false
}
foreach($reason in @(0,9,10,49,50,56)) {
    AddSchemaCase ('reason_boundary_'+$reason) ($profile+$witness+' witness_list_kind=1 witness_list_reason='+$reason+' witness_list_mask=255') $true
}
foreach($mask in @(0,9,10,99,100,199,200,249,250,255)) {
    AddSchemaCase ('mask_boundary_'+$mask) ($profile+$witness+' witness_list_kind=2 witness_list_reason=56 witness_list_mask='+$mask) $true
}
$full=$profile+$witness+$list
for($i=0;$i -lt $witnessParts.Count;++$i) {
    AddSchemaCase ('missing_old_field_'+$i) ($full.Replace($witnessParts[$i],'')) $false
}
for($i=0;$i -lt $listParts.Count;++$i) {
    AddSchemaCase ('missing_list_field_'+$i) ($full.Replace($listParts[$i],'')) $false
    AddSchemaCase ('only_list_field_'+$i) ($profile+$witness+$listParts[$i]) $false
}
AddSchemaCase 'reordered_list' ($profile+$witness+' witness_list_reason=56 witness_list_kind=1 witness_list_mask=255') $false
AddSchemaCase 'list_before_witness' ($profile+$list+$witness) $false
AddSchemaCase 'duplicate_list' ($full+$list) $false
AddSchemaCase 'duplicate_old_witness' ($profile+$witness+$witness+$list) $false
AddSchemaCase 'kind_out_of_range' ($full.Replace('witness_list_kind=1','witness_list_kind=3')) $false
AddSchemaCase 'kind_negative' ($full.Replace('witness_list_kind=1','witness_list_kind=-1')) $false
AddSchemaCase 'kind_non_numeric' ($full.Replace('witness_list_kind=1','witness_list_kind=private')) $false
AddSchemaCase 'reason_out_of_range' ($full.Replace('witness_list_reason=56','witness_list_reason=57')) $false
AddSchemaCase 'reason_negative' ($full.Replace('witness_list_reason=56','witness_list_reason=-1')) $false
AddSchemaCase 'reason_non_numeric' ($full.Replace('witness_list_reason=56','witness_list_reason=private')) $false
AddSchemaCase 'mask_out_of_range' ($full.Replace('witness_list_mask=255','witness_list_mask=256')) $false
AddSchemaCase 'mask_negative' ($full.Replace('witness_list_mask=255','witness_list_mask=-1')) $false
AddSchemaCase 'mask_non_numeric' ($full.Replace('witness_list_mask=255','witness_list_mask=private')) $false
AddSchemaCase 'mask_hex' ($full.Replace('witness_list_mask=255','witness_list_mask=ff')) $false
AddSchemaCase 'old_thread_non_numeric' ($full.Replace('witness_pre_thread=123','witness_pre_thread=private')) $false
AddSchemaCase 'old_prefab_non_hex' ($full.Replace('witness_prefab=1abc','witness_prefab=private')) $false
AddSchemaCase 'unknown_suffix' ($full+' witness_list_other=1') $false
AddSchemaCase 'text_payload_suffix' ($full+' payload=private') $false
if($cases.Count -ne 64){throw 'LIST_WITNESS_FIXTURE_COUNT_MISMATCH'}
$checks=0;$accepted=0;$rejected=0
foreach($case in $cases) {
    if($case.Line.Length -gt 2048){throw 'LIST_WITNESS_FIXTURE_TOO_LONG'}
    $actual=$case.Line -cmatch $schema
    if($actual -ne $case.Accept){throw ('LIST_WITNESS_SCHEMA_CASE_FAILED: '+$case.Name)}
    ++$checks
    if($case.Accept){++$accepted}else{++$rejected}
}
if((Get-FileHash -LiteralPath $readerPath -Algorithm SHA256).Hash -ne $readerHash -or
   (Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $testHash){throw 'LIST_WITNESS_SCHEMA_SOURCE_CHANGED'}
$result=[ordered]@{
    CompletedUtc=[DateTime]::UtcNow.ToString('o');Checks=$checks;Failures=0;Accepted=$accepted;Rejected=$rejected
    Reader=$readerPath;ReaderHash=$readerHash;TestHash=$testHash;SchemaFromActualReader=$true
    OldWitnessOptional=$true;NewSuffixRequiresOldWitness=$true;ListKindMaximum=2;ListReasonMaximum=56;ListMaskMaximum=255
    ReaderTopLevelExecuted=$false;Compile=$false;GameRead=$false;Installation=$false;GameStart=$false;NativeGameCalls=$false;Input=$false
}
$report=Join-Path $projectDirectory ('build\reports\tooltip-witness-list-schema-20261019-'+[DateTime]::UtcNow.ToString('HHmmss-fffffff')+'-'+[guid]::NewGuid().ToString('N')+'.json')
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($result | ConvertTo-Json -Depth 4))
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
'LIST_WITNESS_SCHEMA_PASS checks='+$checks+' accepted='+$accepted+' rejected='+$rejected
'LIST_WITNESS_SCHEMA_REPORT '+$report
