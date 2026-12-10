param([Parameter(Mandatory=$true)][ValidateSet('menu','credits-open','credits-closed')][string]$Mode,[switch]$Candidate)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expected='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'ONE_GAME_REQUIRED'}
$game=$games[0]
if($game.MainModule.FileName -ne $exe -or (Get-FileHash -LiteralPath $exe).Hash -ne $expected){throw 'EXE_MISMATCH'}
$manifest=Get-Content (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$files=@{Proxy='VERSION.dll';Core='EU5AccessCore.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expected -or @($manifest.Files.PSObject.Properties).Count -ne 4){throw 'MANIFEST_MISMATCH'}
foreach($key in $files.Keys){if((Get-FileHash (Join-Path $bin $files[$key])).Hash -ne $manifest.Files.$key){throw 'OWN_FILE_MISMATCH'}}
$loaded=@($game.Modules | Where-Object {$_.FileName -eq (Join-Path $bin $files.Core)})
if($loaded.Count -ne 1){throw 'LOADED_CORE_MISMATCH'}
$probeName=if($Candidate){'build\EU5AccessPublicCaptionCandidateProbe.exe'}else{'build\EU5AccessPublicCaptionProbe.exe'}
$receiptName=if($Candidate){'build\reports\public-caption-candidate-probe-build-20261024.json'}else{'build\reports\public-caption-probe-build-20261024.json'}
$probe=Join-Path $projectDirectory $probeName
$receipt=Get-Content (Join-Path $projectDirectory $receiptName) -Raw | ConvertFrom-Json
if((Get-FileHash $probe).Hash -ne $receipt.BinarySha256){throw 'PROBE_MISMATCH'}
$creation=$game.StartTime.ToFileTimeUtc()
$kind=if($Candidate){'candidate-'+$Mode}else{$Mode}
$report=Join-Path $projectDirectory ('build\reports\public-caption-{0}-{1}-{2}-20261024.txt' -f $kind,$game.Id,$creation)
if(Test-Path -LiteralPath $report){throw 'REPORT_ALREADY_EXISTS'}
& $probe $game.Id $creation $Mode | Tee-Object -FilePath $report
$code=$LASTEXITCODE
if($code -ne 0){throw ('PUBLIC_CAPTION_REFUSED code='+$code+' report='+$report)}
if((Get-Process -Id $game.Id).StartTime.ToFileTimeUtc() -ne $creation){throw 'SESSION_CHANGED'}
'PUBLIC_CAPTION_REPORT '+$report
