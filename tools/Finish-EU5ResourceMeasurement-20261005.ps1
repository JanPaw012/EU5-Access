# One bounded read-only continuation of the already running trial. No game start.
$ErrorActionPreference='Stop'
$resourceFinishRoot=Split-Path -Parent $PSScriptRoot
$resourcePrior=Get-Content -LiteralPath (Join-Path $resourceFinishRoot 'build\resource-trial-helper.json') -Raw | ConvertFrom-Json
$resourcePriorProcess=Get-Process -Id $resourcePrior.pid -ErrorAction SilentlyContinue
if($resourcePriorProcess -and $resourcePriorProcess.StartTime.ToFileTimeUtc() -eq $resourcePrior.creation) {throw 'PRIOR_COLLECTOR_STILL_RUNNING'}
$resourceFinishGames=@(Get-Process -Name eu5 -ErrorAction SilentlyContinue)
if($resourceFinishGames.Count -ne 1 -or $resourceFinishGames[0].Id -ne 37676 -or
 $resourceFinishGames[0].StartTime.ToFileTimeUtc() -ne 134356239718864295) {throw 'FINISH_TARGET_CHANGED'}
$resourceFinishUsed=Join-Path $resourceFinishRoot 'build\resource-finish-20261005.used'
$resourceFinishGuard=[IO.File]::Open($resourceFinishUsed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$resourceFinishGuard.Dispose()
$resourceFinishOut=Join-Path $resourceFinishRoot 'build\reports\resource-finish-20261005.out.txt'
$resourceFinishErr=Join-Path $resourceFinishRoot 'build\reports\resource-finish-20261005.err.txt'
$resourceFinishScript=Join-Path $PSScriptRoot 'Measure-EU5Resources.ps1'
$resourceFinishShell=(Get-Process -Id $PID).Path
$resourceFinishArgs=@('-NoProfile','-File',('"'+$resourceFinishScript+'"'),'-ExistingProcessId','37676','-ExistingCreation','134356239718864295','-DurationSeconds','60')
$resourceFinishProcess=Start-Process -FilePath $resourceFinishShell -ArgumentList $resourceFinishArgs -WorkingDirectory $resourceFinishRoot -WindowStyle Hidden -RedirectStandardOutput $resourceFinishOut -RedirectStandardError $resourceFinishErr -PassThru
[ordered]@{pid=$resourceFinishProcess.Id;creation=$resourceFinishProcess.StartTime.ToFileTimeUtc();max_duration_sec=60;stdout=$resourceFinishOut;stderr=$resourceFinishErr} | ConvertTo-Json -Compress | Set-Content -LiteralPath (Join-Path $resourceFinishRoot 'build\resource-finish-helper.json') -Encoding utf8
'RESOURCE_FINISH_STARTED helper={0}; same EU5 pid=37676; bounded 60sec' -f $resourceFinishProcess.Id
