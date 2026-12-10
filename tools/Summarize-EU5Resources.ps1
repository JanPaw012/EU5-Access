param(
 [Parameter(Mandatory)][string]$ReportPath,
 [string]$Phase,
 [DateTimeOffset]$FromUtc=[DateTimeOffset]::MinValue,
 [DateTimeOffset]$ToUtc=[DateTimeOffset]::MaxValue
)
$ErrorActionPreference='Stop'
$summaryPath=(Resolve-Path -LiteralPath $ReportPath).Path
if((Get-Item -LiteralPath $summaryPath).Length -gt 8388608) {throw 'RESOURCE_REPORT_TOO_LARGE'}
$summaryStream=[IO.File]::Open($summaryPath,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
$summaryReader=[IO.StreamReader]::new($summaryStream)
try {$summaryText=$summaryReader.ReadToEnd()} finally {$summaryReader.Dispose()}
$summaryRows=[Collections.Generic.List[object]]::new()
$summaryPartial=0
foreach($summaryLine in ($summaryText -split '\r?\n')) {
 if(-not $summaryLine.Trim()) {continue}
 try {$summaryValue=$summaryLine | ConvertFrom-Json} catch {++$summaryPartial;continue}
 if($summaryValue.record -ne 'sample') {continue}
 # Newer PowerShell converts ISO JSON dates to DateTime. Preserve its kind;
 # re-parsing a localized DateTime string can swap month and day.
 $summaryTime=if($summaryValue.utc -is [DateTime]) {[DateTimeOffset]::new($summaryValue.utc)} else {[DateTimeOffset]::Parse($summaryValue.utc,[Globalization.CultureInfo]::InvariantCulture)}
 if($summaryTime -lt $FromUtc -or $summaryTime -gt $ToUtc) {continue}
 if($Phase -and $summaryValue.phase -ne $Phase) {continue}
 $summaryRows.Add($summaryValue)
}
if(-not $summaryRows.Count) {throw 'NO_RESOURCE_SAMPLES_IN_RANGE'}
function Resource-Stats([object[]]$Rows,[string]$Field) {
 $values=@($Rows | ForEach-Object {if($null -ne $_.$Field) {[double]$_.$Field}})
 if(-not $values.Count) {return [ordered]@{valid=0;mean=$null;min=$null;max=$null}}
 $stats=$values | Measure-Object -Average -Minimum -Maximum
 return [ordered]@{valid=$values.Count;mean=$stats.Average;min=$stats.Minimum;max=$stats.Maximum}
}
$summaryOutput=[ordered]@{report=$summaryPath;samples=$summaryRows.Count;partial_lines_skipped=$summaryPartial;from_utc=$summaryRows[0].utc;to_utc=$summaryRows[$summaryRows.Count-1].utc;phases=@($summaryRows.phase|Sort-Object -Unique);metrics=[ordered]@{}}
foreach($summaryField in @('system_cpu_pct','eu5_cpu_system_pct','proxy_worker_cpu_one_core_pct','core_start_cpu_one_core_pct','window_thread_cpu_one_core_pct','ram_available_bytes','eu5_working_set_bytes','eu5_private_bytes','commit_bytes','commit_limit_bytes','gpu_system_3D_busiest_engine_pct','gpu_eu5_3D_busiest_engine_pct','gpu_system_Copy_busiest_engine_pct','gpu_eu5_Copy_busiest_engine_pct','gpu_shared_eu5_bytes','gpu_dedicated_eu5_bytes','page_inputs_sec','page_outputs_sec','disk_read_bytes_sec','disk_write_bytes_sec','disk_queue','disk_transfer_ms','collector_cpu_system_pct','collector_sample_ms','proxy_worker_count','core_start_count','unknown_thread_roles')) {
 $summaryOutput.metrics[$summaryField]=Resource-Stats $summaryRows.ToArray() $summaryField
}
$summaryOutput.metrics['eu5_foreground']=Resource-Stats $summaryRows.ToArray() 'eu5_foreground'
$summaryOutput | ConvertTo-Json -Depth 6
