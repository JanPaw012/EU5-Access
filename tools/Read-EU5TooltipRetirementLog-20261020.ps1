# Fresh GUID/NoClobber current/progress and retired tooltip metadata reader.
# Required exact current or retired schema; no old-release fallback.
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
Write-Output 'TOOLTIP_PROFILE_SCHEMA retirement_schema=1 provenance_required=1 sync_retired_provider_serial=1'

Write-Output ('TOOLTIP_LOADED_CORE sha256={0} exe_version={1}' -f $tooltipManifest.Files.Core,(Get-Item -LiteralPath $expectedExe).VersionInfo.FileVersion)
$source=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-$targetPid.txt"
Write-Output "TOOLTIP_EVIDENCE pid=$targetPid creation=$creation payloads=0 game_calls=0"
$prepareSource=Join-Path $env:LOCALAPPDATA "EU5Access\tooltip-preparation-$targetPid.txt"
if(Test-Path -LiteralPath $prepareSource) {
    if((Get-Item -LiteralPath $prepareSource).Length -gt 16384){throw 'TOOLTIP_PREPARATION_LOG_TOO_LARGE'}
    $prepareLines=@(Get-Content -LiteralPath $prepareSource)
    if($prepareLines.Count -gt 64){throw 'TOOLTIP_PREPARATION_TOO_MANY_LINES'}
    foreach($prepareLine in $prepareLines) {
        if($prepareLine -cnotmatch '^stage=\d+ age_ms=\d+ offer_ms=\d+ binding_ms=\d+ freeze_ms=\d+ status=\d+$'){
            throw 'TOOLTIP_PREPARATION_SCHEMA_MISMATCH'
        }
    }
    $prepareReport=Join-Path $projectDirectory "build\reports\tooltip-retirement-preparation-$targetPid-$creation-$reportIdentity.txt"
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
$destination=Join-Path $projectDirectory "build\reports\tooltip-retirement-requests-$targetPid-$creation-$reportIdentity.txt"
WriteTooltipReportNoClobber $destination $lines
Write-Output "TOOLTIP_METADATA_REPORT $destination"
Write-Output ('TOOLTIP_LOG_COUNTS lines={0} at_line_limit={1} bytes={2} byte_limit=65536 retirement_schema=1' -f $lines.Count,([int]($lines.Count -eq 64)),(Get-Item -LiteralPath $source).Length)
$lines | Select-Object -Last 12
