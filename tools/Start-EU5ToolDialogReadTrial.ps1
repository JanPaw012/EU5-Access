# One game start, only with a fresh terminal approval and no prefix rule.
# The installed DLLs remain untouched. Both diagnostic helpers end themselves.
param([switch]$Deep, [switch]$Trace, [switch]$State)
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
if (([int]$Deep.IsPresent + [int]$Trace.IsPresent + [int]$State.IsPresent) -gt 1) { throw 'CHOOSE_ONE_PROBE' }
$probeName = if ($State) { 'build\EU5AccessToolDialogStateProbe.exe' } elseif ($Trace) { 'build\EU5AccessToolDialogThreadTrace.exe' } elseif ($Deep) { 'build\EU5AccessToolDialogProbeDeep.exe' } else { 'build\EU5AccessToolDialogProbe.exe' }
$probe = Join-Path $projectDirectory $probeName
if (-not (Test-Path -LiteralPath $probe)) { throw 'READ_PROBE_MISSING' }
& (Join-Path $PSScriptRoot 'Start-EU5EarlyCoreRetryTrial.ps1')
$game = @(Get-Process eu5 -ErrorAction Stop)
if ($game.Count -ne 1) { throw 'GAME_PROCESS_AMBIGUOUS' }
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$report = Join-Path $projectDirectory ('build\reports\tool-dialog-read-' + $stamp + '.txt')
Write-Output ('READ_PROBE_REPORT={0}' -f $report)
& $probe $game[0].Id | Tee-Object -FilePath $report
if ($LASTEXITCODE -ne 0) { throw "READ_PROBE_FAILED_$LASTEXITCODE" }
