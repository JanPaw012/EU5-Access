# Only owned fixed-message startup logs for the failed, already ended trial.
# No process memory, game input, game launch, account values or mutation.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedCore='E64C84E9BEF94D3858F01C32691E61289808DA32A39221400CFBE2CC4F2DD444'
$manifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
if($manifest.Mode -ne 'Active' -or $manifest.Files.Core -ne $expectedCore){throw 'FAILED_START_CORE_CHANGED'}
$logDirectory=Join-Path $env:LOCALAPPDATA 'EU5Access'
foreach($name in @('inprocess-core.txt','startup-16244.txt','menu-discovery-16244.txt')) {
    $source=Join-Path $logDirectory $name
    if(-not(Test-Path -LiteralPath $source)){throw 'FAILED_START_LOG_MISSING'}
    $file=Get-Item -LiteralPath $source
    if($file.Length -gt 32768){throw 'FAILED_START_LOG_TOO_LARGE'}
    "FAILED_START_LOG name=$name bytes=$($file.Length) utc=$($file.LastWriteTimeUtc.ToString('o'))"
    Get-Content -LiteralPath $source
    Copy-Item -LiteralPath $source -Destination (Join-Path $projectDirectory ('build\reports\failed-start-29-'+$name))
}
