# Fresh GUID/NoClobber current/progress and retired tooltip metadata reader.
# Read-cost metadata is a separate file/schema; it never extends the frozen
# 78/40-field records. No old-release fallback.
# One bounded read of our numeric tooltip log. No GUI, input, game call or text payload.
[CmdletBinding(PositionalBinding=$false)]
param([Parameter(Mandatory=$true)][int]$ExpectedProcessId,[Parameter(Mandatory=$true)][int64]$ExpectedCreation)
$ErrorActionPreference='Stop'
function WriteTooltipReportNoClobber([string]$path,[string[]]$reportLines) {
    $reportStream=[IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {
        $reportEncoding=[Text.UTF8Encoding]::new($false)
        foreach($reportLine in $reportLines) {
            $reportBytes=$reportEncoding.GetBytes($reportLine+[Environment]::NewLine)
            $reportStream.Write($reportBytes,0,$reportBytes.Length)
        }
    } finally {$reportStream.Dispose()}
}
$readCostSchema='^stage=read_cost serial=(?<serial>\d+) valid=(?<valid>[01]) full_proofs=(?<full_proofs>\d+) memo_hits=(?<memo_hits>\d+) final_us=(?<final_us>\d+) wait_samples=(?<wait_samples>\d+) wait_skipped=(?<wait_skipped>\d+) wait_result=(?<wait_result>\d+) wait_stage=(?<wait_stage>\d+) wait_reader_reason=(?<wait_reader_reason>\d+) pre_result=(?<pre_result>\d+) post_result=(?<post_result>\d+)(?: registration_schema=(?<registration_schema>1) registration_polls=(?<registration_polls>\d+) registration_skipped=(?<registration_skipped>\d+))?$'
function TestTooltipReadCostLine([string]$line) {
    if($line.Length -ge 2304 -or $line.Contains("`r") -or $line.Contains("`n")){return $false}
    $match=[regex]::Match($line,$readCostSchema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(-not $match.Success){return $false}
    $values=@{}
    foreach($field in @('serial','valid','full_proofs','memo_hits','final_us','wait_samples','wait_skipped',
        'wait_result','wait_stage','wait_reader_reason','pre_result','post_result')) {
        [uint64]$value=0
        if(-not [uint64]::TryParse($match.Groups[$field].Value,[ref]$value)){return $false}
        $values[$field]=$value
    }
    if(-not $values.serial){return $false}
    foreach($field in @('wait_result','pre_result','post_result')){if($values[$field] -gt 20){return $false}}
    if($values.wait_stage -gt 12 -or $values.wait_reader_reason -gt 12){return $false}
    if($match.Groups['registration_schema'].Success) {
        [uint32]$polls=0;[uint32]$skipped=0
        if(-not [uint32]::TryParse($match.Groups['registration_polls'].Value,[ref]$polls) -or
           -not [uint32]::TryParse($match.Groups['registration_skipped'].Value,[ref]$skipped) -or
           $skipped -gt $polls -or (-not $values.valid -and ($polls -or $skipped))){return $false}
    }
    if(-not $values.valid) {
        foreach($field in @('full_proofs','memo_hits','final_us','wait_samples','wait_skipped',
            'wait_result','wait_stage','wait_reader_reason','pre_result','post_result')) {
            if($values[$field]){return $false}
        }
    }
    return $true
}
$childPreparationSchema='^v=1 stage=child_prepare intent=(?<intent>\d+) planned_serial=(?<planned_serial>\d+) committed=(?<committed>[01]) samples=(?<samples>\d+) computed=(?<computed>\d+) result=(?<result>\d+) queued=(?<queued>[01]) key_age_ms=(?<key_age_ms>\d+) proofs=(?<proofs>\d+) unscoped=(?<unscoped>\d+) memo=(?<memo>\d+) scopes=(?<scopes>\d+) max_proofs=(?<max_proofs>\d+) read_us=(?<read_us>\d+) final_us=(?<final_us>\d+) total_us=(?<total_us>\d+) clause=(?<clause>\d+) detail=(?<detail>\d+) reason=(?<reason>\d+) native_calls=(?<native_calls>[01])$'
function TestTooltipChildPreparationLine([string]$line) {
    if($line.Length -ge 768 -or $line.Contains("`r") -or $line.Contains("`n")){return $false}
    $match=[regex]::Match($line,$childPreparationSchema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(-not $match.Success){return $false}
    $values=@{}
    foreach($name in ([regex]::new($childPreparationSchema)).GetGroupNames()) {
        if($name -eq '0'){continue}
        [uint64]$number=0
        if(-not [uint64]::TryParse($match.Groups[$name].Value,[ref]$number)){return $false}
        $values[$name]=$number
    }
    if(-not $values.intent -or $values.computed -gt 13 -or $values.result -gt 13 -or
       $values.clause -gt 22 -or $values.detail -gt [uint32]::MaxValue -or
       $values.reason -gt [uint32]::MaxValue -or $values.samples -gt [uint32]::MaxValue -or
       $values.key_age_ms -gt [uint32]::MaxValue -or $values.native_calls){return $false}
    if($values.committed -and $values.samples -ne 1){return $false}
    if(-not $values.samples -and $values.computed -ne 5){return $false}
    if($values.queued -and (-not $values.committed -or -not $values.planned_serial)){return $false}
    return $true
}
$panelKeySchema='^v=1 stage=panel_key intent=(?<intent>\d+) action=(?<action>\d+) committed=(?<committed>[01]) samples=(?<samples>\d+) computed=(?<computed>\d+) result=(?<result>\d+) job_state=(?<job_state>[012]) abandoned=(?<abandoned>[01]) invalidated=(?<invalidated>[01]) depth_before=(?<depth_before>\d+) depth_after=(?<depth_after>\d+) area_before=(?<area_before>[01]) area_after=(?<area_after>[01]) content_before=(?<content_before>\d+) content_after=(?<content_after>\d+) link_before=(?<link_before>\d+) link_after=(?<link_after>\d+) proofs=(?<proofs>\d+) unscoped=(?<unscoped>\d+) memo=(?<memo>\d+) scopes=(?<scopes>\d+) max_proofs=(?<max_proofs>\d+) read_us=(?<read_us>\d+) final_us=(?<final_us>\d+) total_us=(?<total_us>\d+) job_wait_ms=(?<job_wait_ms>\d+) clause=(?<clause>\d+) detail=(?<detail>\d+) reason=(?<reason>\d+) native_calls=(?<native_calls>[01])$'
function TestTooltipPanelKeyLine([string]$line) {
    if($line.Length -ge 1024 -or $line.Contains("`r") -or $line.Contains("`n")){return $false}
    $match=[regex]::Match($line,$panelKeySchema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(-not $match.Success){return $false}
    $values=@{}
    foreach($name in ([regex]::new($panelKeySchema)).GetGroupNames()) {
        if($name -eq '0'){continue}
        [uint64]$number=0
        if(-not [uint64]::TryParse($match.Groups[$name].Value,[ref]$number)){return $false}
        $values[$name]=$number
    }
    if(-not $values.intent -or $values.action -notin @(1,2,3,4,5,6,7,9) -or
       $values.computed -gt 13 -or $values.result -gt 13 -or $values.native_calls -or $values.clause -gt 22 -or
       $values.depth_before -gt 16 -or $values.depth_after -gt 16 -or
       $values.content_before -ge 512 -or $values.content_after -ge 512 -or
       $values.link_before -ge 128 -or $values.link_after -ge 128){return $false}
    foreach($field in @('samples','job_wait_ms','detail','reason')) {
        if($values[$field] -gt [uint32]::MaxValue){return $false}
    }
    if($values.committed -and $values.samples -ne 1){return $false}
    if(-not $values.samples -and $values.computed -ne 5){return $false}
    if(-not $values.depth_after -and ($values.area_after -or $values.content_after -or $values.link_after)){return $false}
    return $true
}
function TestTooltipPanelKeyLines([string[]]$lines) {
    if($lines.Count -gt 128){return $false}
    $intents=[Collections.Generic.HashSet[uint64]]::new()
    foreach($line in $lines) {
        if(-not(TestTooltipPanelKeyLine $line)){return $false}
        $match=[regex]::Match($line,$panelKeySchema)
        if(-not $intents.Add([uint64]$match.Groups['intent'].Value)){return $false}
    }
    return $true
}
function TestTooltipReadCostLines([string[]]$lines) {
    if($lines.Count -gt 64){return $false}
    $serials=[Collections.Generic.HashSet[uint64]]::new()
    foreach($line in $lines) {
        if(-not(TestTooltipReadCostLine $line)){return $false}
        $match=[regex]::Match($line,$readCostSchema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
        if(-not $serials.Add([uint64]$match.Groups['serial'].Value)){return $false}
    }
    return $true
}
$schema='^stage=[a-z_]+ serial=(?<serial>\d+) kind=\d+ transport=\d+ engine=\d+ engine_stage=(?<engine_stage>\d+) presentation=\d+ source=[0-9a-f]+ context=[0-9a-f]+ nodes=\d+ segments=\d+ length=\d+ depth=\d+ fragments=\d+ links=\d+ speech=[01] elapsed_ms=\d+ source_calls=(?<source_calls>\d+) source_us=(?<source_us>\d+) source_max_us=(?<source_max_us>\d+) actor_us=(?<actor_us>\d+) chain_us=(?<chain_us>\d+) expression_calls=(?<expression_calls>\d+) expression_us=(?<expression_us>\d+) expression_max_us=(?<expression_max_us>\d+) environment_reason=(?<environment_reason>\d+) source_failure=(?<source_failure>\d+) natural_phase=\d+ failure_phase=\d+ frame_reason=\d+ read_reason=\d+ ledger=\d+ ui_validation=\d+ validation_reason=\d+ validation_attempts=\d+ validation_busy=\d+ validation_ms=\d+ hwnd_calls=\d+ hwnd_ms=\d+ hwnd_state=\d+ hwnd_stage=\d+ hwnd_reason=\d+ ui_job_calls=\d+ ui_job_ms=\d+ ui_job_state=\d+ ui_job_result=\d+ ui_job_stage=\d+ boundary_calls=(?<boundary_calls>\d+) boundary_us=(?<boundary_us>\d+) boundary_max_us=(?<boundary_max_us>\d+) factory_calls=(?<factory_calls>\d+) factory_us=(?<factory_us>\d+) factory_max_us=(?<factory_max_us>\d+) witness_result=\d+ witness_stage=\d+ witness_reader_reason=\d+ witness_pre_thread=\d+ witness_post_thread=\d+ witness_prefab=[0-9a-f]+ witness_list_kind=[012] witness_list_reason=(?:[0-9]|[1-4][0-9]|5[0-6]) witness_list_mask=(?:[0-9]|[1-9][0-9]|1[0-9]{2}|2[0-4][0-9]|25[0-5]) profile_serial=(?<profile_serial>\d+) profile_valid=(?<profile_valid>[01]) engine_stage_valid=(?<engine_stage_valid>[01]) expression_profile_valid=(?<expression_profile_valid>[01]) boundary_profile_valid=(?<boundary_profile_valid>[01]) sync_state=(?<sync_state>(?:[0-9]|[1-5][0-9]|6[0-3])) sync_result=(?<sync_result>(?:[0-9]|1[0-9]|20)) sync_clause=(?<sync_clause>(?:[0-9]|1[0-9]|2[0-5])) sync_kind=(?<sync_kind>[012]) sync_reason=(?<sync_reason>(?:[0-9]|[1-4][0-9]|5[0-6])) sync_mask=(?<sync_mask>(?:[0-9]|[1-9][0-9]|1[0-9]{2}|2[0-4][0-9]|25[0-5])) progress_serial=(?<progress_serial>\d+) progress_valid=(?<progress_valid>[01]) progress_phase=(?<progress_phase>\d+) progress_actor_started=(?<progress_actor_started>[01]) progress_callbacks=(?<progress_callbacks>\d+)$'
$retiredSchema='^stage=retired serial=(?<serial>\d+) kind=(?<kind>[12]) source=(?<source>[0-9a-f]{1,16}) context=(?<context>[0-9a-f]{1,16}) transport=(?<transport>\d+) engine=(?<engine>\d+) ui_result_valid=(?<ui_result_valid>[01]) ui_result=(?<ui_result>\d+) elapsed_ms=(?<elapsed_ms>\d+) profile_serial=(?<profile_serial>\d+) profile_valid=(?<profile_valid>[01]) engine_stage=(?<engine_stage>\d+) engine_stage_valid=(?<engine_stage_valid>[01]) source_calls=(?<source_calls>\d+) source_us=(?<source_us>\d+) source_max_us=(?<source_max_us>\d+) actor_us=(?<actor_us>\d+) chain_us=(?<chain_us>\d+) environment_reason=(?<environment_reason>\d+) source_failure=(?<source_failure>\d+) boundary_profile_valid=(?<boundary_profile_valid>[01]) boundary_calls=(?<boundary_calls>\d+) boundary_us=(?<boundary_us>\d+) factory_calls=(?<factory_calls>\d+) factory_us=(?<factory_us>\d+) provider_valid=(?<provider_valid>[01]) natural_phase=(?<natural_phase>\d+) failure_phase=(?<failure_phase>\d+) witness_result=(?<witness_result>\d+) witness_stage=(?<witness_stage>\d+) witness_list_kind=(?<witness_list_kind>[012]) witness_list_reason=(?<witness_list_reason>(?:[0-9]|[1-4][0-9]|5[0-6])) witness_list_mask=(?<witness_list_mask>(?:[0-9]|[1-9][0-9]|1[0-9]{2}|2[0-4][0-9]|25[0-5])) sync_state=(?<sync_state>(?:[0-9]|[1-5][0-9]|6[0-3])) sync_result=(?<sync_result>(?:[0-9]|1[0-9]|20)) sync_clause=(?<sync_clause>(?:[0-9]|1[0-9]|2[0-5])) sync_kind=(?<sync_kind>[012]) sync_reason=(?<sync_reason>(?:[0-9]|[1-4][0-9]|5[0-6])) sync_mask=(?<sync_mask>(?:[0-9]|[1-9][0-9]|1[0-9]{2}|2[0-4][0-9]|25[0-5]))$'
function TestTooltipRetiredMetadataLine([string]$line) {
    if($line.Length -ge 2304 -or $line.Contains("`r") -or $line.Contains("`n")){return $false}
    $match=[regex]::Match($line,$retiredSchema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(-not $match.Success){return $false}
    $values=@{}
    $wide=@('serial','profile_serial','source_calls','source_us','source_max_us','actor_us','chain_us',
        'boundary_calls','boundary_us','factory_calls','factory_us')
    $retiredPattern=[regex]::new($retiredSchema)
    foreach($groupName in $retiredPattern.GetGroupNames()) {
        if($groupName -eq '0'){continue}
        [uint64]$number=0
        if($groupName -in @('source','context')) {
            if(-not [uint64]::TryParse($match.Groups[$groupName].Value,[Globalization.NumberStyles]::AllowHexSpecifier,
                [Globalization.CultureInfo]::InvariantCulture,[ref]$number)){return $false}
        } else {
            if(-not [uint64]::TryParse($match.Groups[$groupName].Value,[ref]$number)){return $false}
            if($groupName -notin $wide -and $number -gt [uint32]::MaxValue){return $false}
        }
        $values[$groupName]=$number
    }
    if(-not $values.serial -or ($values.ui_result_valid -eq 0 -and $values.ui_result)){return $false}
    if($values.profile_valid) {
        if($values.profile_serial -ne $values.serial){return $false}
    } else {
        foreach($field in @('profile_serial','engine_stage','engine_stage_valid','source_calls','source_us',
            'source_max_us','actor_us','chain_us','environment_reason','source_failure','boundary_profile_valid',
            'boundary_calls','boundary_us','factory_calls','factory_us')){if($values[$field]){return $false}}
    }
    if(($values.engine_stage_valid -and -not $values.engine_stage) -or
       (-not $values.engine_stage_valid -and $values.engine_stage)){return $false}
    if(-not $values.boundary_profile_valid) {
        foreach($field in @('boundary_calls','boundary_us','factory_calls','factory_us')){if($values[$field]){return $false}}
    }
    if($values.provider_valid) {
        if($values.natural_phase -notin @(14,15) -or $values.failure_phase -gt 16 -or
           $values.witness_result -gt 20 -or $values.witness_stage -gt 12){return $false}
    } else {
        foreach($field in @('natural_phase','failure_phase','witness_result','witness_stage','witness_list_kind',
            'witness_list_reason','witness_list_mask','sync_state','sync_result','sync_clause','sync_kind',
            'sync_reason','sync_mask')){if($values[$field]){return $false}}
    }
    if(($values.sync_state -band ($values.sync_state+1)) -ne 0){return $false}
    if(-not $values.sync_state) {
        foreach($field in @('sync_result','sync_clause','sync_kind','sync_reason','sync_mask')){if($values[$field]){return $false}}
    }
    return $true
}
function TestTooltipMetadataLine([string]$line) {
    if($line.Length -ge 2304 -or $line.Contains("`r") -or $line.Contains("`n")){return $false}
    if($line.StartsWith('stage=retired ',[StringComparison]::Ordinal)){return TestTooltipRetiredMetadataLine $line}
    $match=[regex]::Match($line,$schema,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(-not $match.Success){return $false}
    $values=@{}
    foreach($groupName in @('serial','profile_serial','engine_stage','source_calls','source_us','source_max_us','actor_us','chain_us','expression_calls','expression_us','expression_max_us','environment_reason','source_failure','boundary_calls','boundary_us','boundary_max_us','factory_calls','factory_us','factory_max_us','sync_state','sync_result','sync_clause','sync_kind','sync_reason','sync_mask','progress_serial','progress_phase','progress_actor_started','progress_callbacks')) {
        [uint64]$number=0
        if(-not [uint64]::TryParse($match.Groups[$groupName].Value,[ref]$number)){return $false}
        $values[$groupName]=$number
    }
    $profile=$match.Groups['profile_valid'].Value -eq '1'
    $engine=$match.Groups['engine_stage_valid'].Value -eq '1'
    $expression=$match.Groups['expression_profile_valid'].Value -eq '1'
    $boundary=$match.Groups['boundary_profile_valid'].Value -eq '1'
    if($profile) {
        if(-not $values.serial -or $values.profile_serial -ne $values.serial){return $false}
    } else {
        if($values.profile_serial -or $engine -or $expression -or $boundary){return $false}
        foreach($field in @('source_calls','source_us','source_max_us','actor_us','chain_us','environment_reason','source_failure')) {
            if($values[$field]){return $false}
        }
    }
    if(($engine -and -not $values.engine_stage) -or (-not $engine -and $values.engine_stage)){return $false}
    if(-not $expression) {
        foreach($field in @('expression_calls','expression_us','expression_max_us')) {if($values[$field]){return $false}}
    }
    if(-not $boundary) {
        foreach($field in @('boundary_calls','boundary_us','boundary_max_us','factory_calls','factory_us','factory_max_us')) {if($values[$field]){return $false}}
    }

    # Sync metadata belongs to the retired provider with the request serial.
    # It is independent of profile_valid; zeros also mean unavailable/no attempt.
    # Milestones are monotonic prefixes: attempt, accepted, seam, ready,
    # rearmed, later refusal. No later milestone can stand on its own.
    if(($values.sync_state -band ($values.sync_state+1)) -ne 0){return $false}
    if(-not $values.sync_state) {
        foreach($field in @('sync_result','sync_clause','sync_kind','sync_reason','sync_mask')) {
            if($values[$field]){return $false}
        }
    }
    if(-not $values.serial) {
        foreach($field in @('sync_state','sync_result','sync_clause','sync_kind','sync_reason','sync_mask')) {
            if($values[$field]){return $false}
        }
    }
    if($match.Groups['progress_valid'].Value -eq '1') {
        if(-not $values.serial -or $values.progress_serial -ne $values.serial -or
           $values.progress_phase -lt 1 -or $values.progress_phase -gt 4 -or
           $values.progress_callbacks -gt [int32]::MaxValue){return $false}
    } else {
        foreach($field in @('progress_serial','progress_phase','progress_actor_started','progress_callbacks')) {
            if($values[$field]){return $false}
        }
    }
    return $true
}

$projectDirectory=Split-Path -Parent $PSScriptRoot
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'TOOLTIP_EVIDENCE_REQUIRES_ONE_EU5'}
$targetPid=$games[0].Id
$creation=$games[0].StartTime.ToFileTimeUtc()
if($targetPid -ne $ExpectedProcessId -or $creation -ne $ExpectedCreation){throw 'TOOLTIP_RETIREMENT_INNER_SESSION_MISMATCH'}
$reportIdentity=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
if($games[0].MainModule.FileName -ne $expectedExe){throw 'TOOLTIP_EVIDENCE_EXE_PATH_MISMATCH'}
$expectedHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
if((Get-FileHash -LiteralPath $expectedExe -Algorithm SHA256).Hash -ne $expectedHash){throw 'TOOLTIP_EVIDENCE_EXE_HASH_MISMATCH'}
$tooltipCorePath=Join-Path (Split-Path -Parent $expectedExe) 'EU5AccessCore.dll'
$tooltipManifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
if($tooltipManifest.Mode -ne 'Active' -or $tooltipManifest.ExeHash -ne $expectedHash -or
 @($tooltipManifest.Files.PSObject.Properties).Count -ne 4){throw 'TOOLTIP_EVIDENCE_MANIFEST_MISMATCH'}
$tooltipModules=@($games[0].Modules | Where-Object {$_.FileName -eq $tooltipCorePath})
if($tooltipModules.Count -ne 1 -or
 (Get-FileHash -LiteralPath $tooltipCorePath -Algorithm SHA256).Hash -ne $tooltipManifest.Files.Core){throw 'TOOLTIP_EVIDENCE_LOADED_CORE_MISMATCH'}
$fixedFiles=@{
    Proxy=@('VERSION.dll','3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554')
    Controller=@('nvdaControllerClient.dll','598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866')
    License=@('EU5Access-NVDA-license.txt','36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89')
}
$manifestKeys=@($tooltipManifest.Files.PSObject.Properties.Name)
if(@($manifestKeys | Where-Object {$_ -cnotin @('Proxy','Core','Controller','License')}).Count -or $tooltipManifest.Files.Core -cnotmatch '^[0-9A-F]{64}$'){throw 'TOOLTIP_EVIDENCE_MANIFEST_KEYS_MISMATCH'}
foreach($fileKey in $fixedFiles.Keys) {
    if($tooltipManifest.Files.$fileKey -ne $fixedFiles[$fileKey][1] -or
       (Get-FileHash -LiteralPath (Join-Path (Split-Path -Parent $expectedExe) $fixedFiles[$fileKey][0]) -Algorithm SHA256).Hash -ne $fixedFiles[$fileKey][1]){throw 'TOOLTIP_EVIDENCE_FIXED_FILE_MISMATCH'}
}
Write-Output 'TOOLTIP_PROFILE_SCHEMA retirement_schema=1 read_cost_schema=1 provenance_required=1 sync_retired_provider_serial=1'

Write-Output ('TOOLTIP_LOADED_CORE sha256={0} exe_version={1}' -f $tooltipManifest.Files.Core,(Get-Item -LiteralPath $expectedExe).VersionInfo.FileVersion)
$source=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-$targetPid.txt"
Write-Output "TOOLTIP_EVIDENCE pid=$targetPid creation=$creation payloads=0 game_calls=0"
$readCostSource=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-read-cost-$targetPid.txt"
if(Test-Path -LiteralPath $readCostSource) {
    $readCostInfo=Get-Item -LiteralPath $readCostSource
    if($readCostInfo.Length -gt 65536){throw 'TOOLTIP_READ_COST_LOG_TOO_LARGE'}
    $readCostLines=@(Get-Content -LiteralPath $readCostSource)
    if(-not(TestTooltipReadCostLines $readCostLines)){throw 'TOOLTIP_READ_COST_LOG_SCHEMA_REFUSED'}
    $readCostCurrent=Get-Process -Id $targetPid -ErrorAction Stop
    if($readCostCurrent.StartTime.ToFileTimeUtc() -ne $creation){throw 'TOOLTIP_READ_COST_SESSION_CHANGED'}
    $readCostReport=Join-Path $projectDirectory "build\reports\tooltip-read-cost-metrics-$targetPid-$creation-$reportIdentity.txt"
    WriteTooltipReportNoClobber $readCostReport $readCostLines
    Write-Output "TOOLTIP_READ_COST_REPORT $readCostReport"
    Write-Output ('TOOLTIP_READ_COST_COUNTS lines={0} at_line_limit={1} bytes={2} byte_limit=65536' -f
        $readCostLines.Count,([int]($readCostLines.Count -eq 64)),$readCostInfo.Length)
    $readCostLines | Select-Object -Last 12
} else {Write-Output 'TOOLTIP_READ_COST_LOG_NOT_PRESENT'}
$prepareSource=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-preparation-$targetPid.txt"
$childPrepareSource=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-child-preparation-$targetPid.txt"
$panelKeySource=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-panel-key-$targetPid.txt"
if(Test-Path -LiteralPath $panelKeySource) {
    $panelKeyInfo=Get-Item -LiteralPath $panelKeySource
    if($panelKeyInfo.Length -gt 131072){throw 'TOOLTIP_PANEL_KEY_TOO_LARGE'}
    $panelKeyLines=@(Get-Content -LiteralPath $panelKeySource)
    if(-not(TestTooltipPanelKeyLines $panelKeyLines)){throw 'TOOLTIP_PANEL_KEY_SCHEMA'}
    $panelKeyReport=Join-Path $projectDirectory "build\reports\tooltip-panel-key-$targetPid-$creation-$reportIdentity.txt"
    WriteTooltipReportNoClobber $panelKeyReport $panelKeyLines
    Write-Output "TOOLTIP_PANEL_KEY_REPORT $panelKeyReport"
    Write-Output ('TOOLTIP_PANEL_KEY_COUNTS lines={0} at_line_limit={1} bytes={2}' -f
        $panelKeyLines.Count,([int]($panelKeyLines.Count -eq 128)),$panelKeyInfo.Length)
    $panelKeyLines | Write-Output
}
if(Test-Path -LiteralPath $childPrepareSource) {
    $childInfo=Get-Item -LiteralPath $childPrepareSource
    if($childInfo.Length -gt 65536){throw 'TOOLTIP_CHILD_PREPARATION_TOO_LARGE'}
    $childLines=@(Get-Content -LiteralPath $childPrepareSource)
    if($childLines.Count -gt 64){throw 'TOOLTIP_CHILD_PREPARATION_TOO_MANY_LINES'}
    $childIntents=[Collections.Generic.HashSet[uint64]]::new()
    foreach($childLine in $childLines){
        if(-not(TestTooltipChildPreparationLine $childLine)){throw 'TOOLTIP_CHILD_PREPARATION_SCHEMA'}
        $childMatch=[regex]::Match($childLine,$childPreparationSchema)
        if(-not $childIntents.Add([uint64]$childMatch.Groups['intent'].Value)){throw 'TOOLTIP_CHILD_PREPARATION_DUPLICATE_INTENT'}
    }
    $childReport=Join-Path $projectDirectory "build\reports\tooltip-child-preparation-$targetPid-$creation-$reportIdentity.txt"
    WriteTooltipReportNoClobber $childReport $childLines
    Write-Output "TOOLTIP_CHILD_PREPARATION_REPORT $childReport"
    $childLines | Select-Object -Last 8
}
if(Test-Path -LiteralPath $prepareSource) {
    if((Get-Item -LiteralPath $prepareSource).Length -gt 16384){throw 'TOOLTIP_PREPARATION_LOG_TOO_LARGE'}
    $prepareLines=@(Get-Content -LiteralPath $prepareSource)
    if($prepareLines.Count -gt 64){throw 'TOOLTIP_PREPARATION_TOO_MANY_LINES'}
    foreach($prepareLine in $prepareLines) {
        if($prepareLine -cnotmatch '^stage=\d+ age_ms=\d+ offer_ms=\d+ binding_ms=\d+ freeze_ms=\d+ status=\d+$'){
            throw 'TOOLTIP_PREPARATION_SCHEMA_MISMATCH'
        }
    }
    $prepareReport=Join-Path $projectDirectory "build\reports\tooltip-read-cost-preparation-$targetPid-$creation-$reportIdentity.txt"
    WriteTooltipReportNoClobber $prepareReport $prepareLines
    Write-Output "TOOLTIP_PREPARATION_REPORT $prepareReport"
    $prepareLines | Select-Object -Last 8
}
if(-not(Test-Path -LiteralPath $source)){Write-Output 'TOOLTIP_LOG_NOT_PRESENT'; return}
if((Get-Item -LiteralPath $source).Length -gt 65536){throw 'TOOLTIP_LOG_TOO_LARGE'}
$lines=@(Get-Content -LiteralPath $source)
if($lines.Count -gt 64){throw 'TOOLTIP_LOG_TOO_MANY_LINES'}
foreach($line in $lines){if(-not(TestTooltipMetadataLine $line)){throw 'TOOLTIP_LOG_UNRECOGNIZED_METADATA_SCHEMA'}}
$current=Get-Process -Id $targetPid -ErrorAction Stop
if($current.StartTime.ToFileTimeUtc() -ne $creation){throw 'TOOLTIP_EVIDENCE_SESSION_CHANGED'}
$destination=Join-Path $projectDirectory "build\reports\tooltip-read-cost-requests-$targetPid-$creation-$reportIdentity.txt"
WriteTooltipReportNoClobber $destination $lines
Write-Output "TOOLTIP_METADATA_REPORT $destination"
Write-Output ('TOOLTIP_LOG_COUNTS lines={0} at_line_limit={1} bytes={2} byte_limit=65536 retirement_schema=1' -f $lines.Count,([int]($lines.Count -eq 64)),(Get-Item -LiteralPath $source).Length)
$lines | Select-Object -Last 12
