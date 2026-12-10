# Own V45 NoClobber adaptation; shared baseline SHA256 023AE3248618DA526D5E01E0D85F76E7A14223AF54C7BF2D6EB1024CB6EDAFC7
# Bounded own diagnostic logs only. No game memory, input, launch, or mutation.
# A fixed invocation permits a narrow durable terminal rule when selected.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1) { throw 'EVIDENCE_REQUIRES_ONE_EU5_PROCESS' }
$targetPid=$games[0].Id
$creation=$games[0].StartTime.ToFileTimeUtc()
$logDirectory=Join-Path $env:LOCALAPPDATA 'EU5Access'
$reportDirectory=Join-Path $projectDirectory 'build\reports'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')
Write-Output "OWN_EVIDENCE pid=$targetPid creation=$creation; no game call or account value"
foreach($kind in @('activation','menu-discovery')) {
    $source=Join-Path $logDirectory "$kind-$targetPid.txt"
    # Before the first action there need not be an activation log; discovery
    # is still useful and must remain independently readable.
    if(-not(Test-Path -LiteralPath $source)) { Write-Output "OWN_LOG_NOT_PRESENT_$kind"; continue }
    $metadata=Get-Item -LiteralPath $source
    if($metadata.Length -gt 16777216) { throw "OWN_LOG_TOO_LARGE_$kind" }
    $destination=Join-Path $reportDirectory "social-profile-$kind-$targetPid-$stamp.txt"
    [IO.File]::Copy($source,$destination,$false)
    Write-Output "OWN_LOG $destination"
    Get-Content -LiteralPath $destination -Tail 25
}
