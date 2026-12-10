# Own V45 NoClobber adaptation; shared baseline SHA256 B267818D0215BD9045D0656D31D01CDCECA802541A7956EE0620CEA49E8EB117
# One bounded read of our numeric tooltip log. No GUI, input, game call or text payload.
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
$projectDirectory=Split-Path -Parent $PSScriptRoot
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'TOOLTIP_EVIDENCE_REQUIRES_ONE_EU5'}
$targetPid=$games[0].Id
$creation=$games[0].StartTime.ToFileTimeUtc()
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
    $prepareReport=Join-Path $projectDirectory "build\reports\tooltip-preparation-$targetPid-$creation.txt"
    WriteTooltipReportNoClobber $prepareReport $prepareLines
    Write-Output "TOOLTIP_PREPARATION_REPORT $prepareReport"
    $prepareLines | Select-Object -Last 8
}
if(-not(Test-Path -LiteralPath $source)){Write-Output 'TOOLTIP_LOG_NOT_PRESENT'; return}
if((Get-Item -LiteralPath $source).Length -gt 65536){throw 'TOOLTIP_LOG_TOO_LARGE'}
$lines=@(Get-Content -LiteralPath $source)
if($lines.Count -gt 64){throw 'TOOLTIP_LOG_TOO_MANY_LINES'}
$schema='^stage=[a-z_]+ serial=\d+ kind=\d+ transport=\d+ engine=\d+( engine_stage=\d+)? presentation=\d+ source=[0-9a-f]+ context=[0-9a-f]+ nodes=\d+ segments=\d+ length=\d+ depth=\d+ fragments=\d+ links=\d+ speech=[01] elapsed_ms=\d+( source_calls=\d+ source_us=\d+ source_max_us=\d+ actor_us=\d+ chain_us=\d+ expression_calls=\d+ expression_us=\d+ expression_max_us=\d+( environment_reason=\d+ source_failure=\d+)?)?( natural_phase=\d+ failure_phase=\d+ frame_reason=\d+ read_reason=\d+ ledger=\d+)?( ui_validation=\d+ validation_reason=\d+ validation_attempts=\d+ validation_busy=\d+ validation_ms=\d+)?( hwnd_calls=\d+ hwnd_ms=\d+ hwnd_state=\d+ hwnd_stage=\d+ hwnd_reason=\d+)?( ui_job_calls=\d+ ui_job_ms=\d+ ui_job_state=\d+ ui_job_result=\d+ ui_job_stage=\d+)?( boundary_calls=\d+ boundary_us=\d+ boundary_max_us=\d+ factory_calls=\d+ factory_us=\d+ factory_max_us=\d+)?( witness_result=\d+ witness_stage=\d+ witness_reader_reason=\d+ witness_pre_thread=\d+ witness_post_thread=\d+ witness_prefab=[0-9a-f]+)?$'
foreach($line in $lines){if($line -cnotmatch $schema){throw 'TOOLTIP_LOG_UNRECOGNIZED_METADATA_SCHEMA'}}
$current=Get-Process -Id $targetPid -ErrorAction Stop
if($current.StartTime.ToFileTimeUtc() -ne $creation){throw 'TOOLTIP_EVIDENCE_SESSION_CHANGED'}
$destination=Join-Path $projectDirectory "build\reports\tooltip-runtime-requests-$targetPid-$creation.txt"
WriteTooltipReportNoClobber $destination $lines
Write-Output "TOOLTIP_METADATA_REPORT $destination"
$lines | Select-Object -Last 12


