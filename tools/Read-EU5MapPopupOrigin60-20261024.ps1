# One pinned, bounded read-only process probe. No input, writes, start/install.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$taskRoot=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$taskBin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$taskExe=Join-Path $taskBin 'eu5.exe'
$taskExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$taskExpectedPid=33068
$taskCreation=[int64]134372727812195154
$taskManifest=Join-Path $taskRoot 'build\inprocess-install.json'
$taskFiles=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
$taskPins=@{
 Core='542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B'
 Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
 Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
 License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$taskArtifact=Join-Path $taskRoot 'build\reports\lobby-stabilization-artifact-542F33BEA950-20261020.json'
$taskArtifactHash='FA40A47F9C8DFBBD5B238DB8160B9FE00F5541B800AE60053A4F60D7B64C5E48'
$taskBuild=Join-Path $taskRoot 'build\reports\map-popup-origin60-build-20261024.json'
$taskBuildHash='422888160946E89ABC1F2D0D7BA4CB35EB5EA187865DED8EE5F757C03A150373'
$taskSource=Join-Path $taskRoot 'native\map_popup_origin60_probe_20261024.c'
$taskSourceHash='AA09C202907B849BDA3665C4F55C6DCF49996CBFE3905BBBA1295AF7AF8AB1EA'
$taskProbe=Join-Path $taskRoot 'build\EU5AccessMapPopupOrigin60Probe-20261024.exe'
$taskProbeHash='4EBDF0D6AFFB627C463C8375DBB58920383D0779BC8D183549199B38AC6F7650'
$taskReport=Join-Path $taskRoot 'build\reports\map-popup-origin60-33068-134372727812195154-542F-20261024.txt'
function TaskHash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
$taskSelfHash=TaskHash $PSCommandPath
function AssertTaskProbe {
 if((TaskHash $taskBuild) -cne $taskBuildHash -or (TaskHash $taskProbe) -cne $taskProbeHash -or
    (TaskHash $taskSource) -cne $taskSourceHash -or (TaskHash $taskArtifact) -cne $taskArtifactHash -or
    (TaskHash $PSCommandPath) -cne $taskSelfHash){throw 'MPO60_REVIEWED_INPUT_DRIFT'}
 $receipt=Get-Content -LiteralPath $taskBuild -Raw | ConvertFrom-Json
 if($receipt.Result -cne 'PASS' -or -not $receipt.InputsUnchanged -or -not $receipt.Werror -or
    $receipt.BinaryHash -cne $taskProbeHash -or $receipt.SourceHash -cne $taskSourceHash -or
    $receipt.ArtifactHash -cne $taskArtifactHash -or $receipt.ProcessRead -or $receipt.NativeCalls -or
    $receipt.Input -or $receipt.GameStart -or $receipt.Installation){throw 'MPO60_BUILD_RECEIPT_INVALID'}
}
function ConfirmTaskSession {
 $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
 if($games.Count -ne 1 -or $games[0].Id -ne $taskExpectedPid -or
    $games[0].StartTime.ToFileTimeUtc() -ne $taskCreation){throw 'MPO60_SESSION_MISMATCH'}
 $game=$games[0]
 if($game.MainModule.FileName -cne $taskExe -or $game.MainModule.BaseAddress.ToInt64() -ne 140698559512576 -or
    $game.MainModule.ModuleMemorySize -ne 144310272 -or (TaskHash $taskExe) -cne $taskExeHash -or
    (Get-Item -LiteralPath $taskExe).VersionInfo.FileVersion -cne '1.0'){throw 'MPO60_EXE_MISMATCH'}
 $manifest=Get-Content -LiteralPath $taskManifest -Raw | ConvertFrom-Json
 $keys=@($manifest.Files.PSObject.Properties.Name)
 if($manifest.Mode -cne 'Active' -or $manifest.ExeHash -cne $taskExeHash -or $keys.Count -ne 4 -or
    @($keys | Where-Object {-not $taskFiles.ContainsKey($_)}).Count){throw 'MPO60_MANIFEST_MISMATCH'}
 foreach($key in $keys){
  if($manifest.Files.$key -cne $taskPins[$key] -or
     (TaskHash (Join-Path $taskBin $taskFiles[$key])) -cne $taskPins[$key]){throw ('MPO60_INSTALLED_FILE_MISMATCH '+$key)}
 }
 $core=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
 if($core.Count -ne 1 -or $core[0].FileName -cne (Join-Path $taskBin $taskFiles.Core) -or
    $core[0].BaseAddress.ToInt64() -ne 140713117024256 -or
    $core[0].ModuleMemorySize -ne 9895936){throw 'MPO60_LOADED_CORE_MISMATCH'}
}
AssertTaskProbe
ConfirmTaskSession
$taskManifestHash=TaskHash $taskManifest
$taskStream=[IO.File]::Open($taskReport,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$taskStream.Dispose()
function AddTaskReport([string[]]$lines){
 [IO.File]::AppendAllText($taskReport,(($lines -join [Environment]::NewLine)+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
}
AddTaskReport @(('MPO60_WRAPPER_PRE pid={0} creation={1} exe_hash={2} core_hash={3} manifest4=1 installed4=1 loaded_core=1 probe_hash={4} source_hash={5} build_hash={6} utc={7}' -f
 $taskExpectedPid,$taskCreation,$taskExeHash,$taskPins.Core,$taskProbeHash,$taskSourceHash,$taskBuildHash,[DateTime]::UtcNow.ToString('o')))
$taskCode=$null
try {
 & $taskProbe $taskExpectedPid $taskCreation --popup-origin-60 | Tee-Object -FilePath $taskReport -Append
 $taskCode=$LASTEXITCODE
} finally {
 AssertTaskProbe
 ConfirmTaskSession
 if((TaskHash $taskManifest) -cne $taskManifestHash){throw 'MPO60_MANIFEST_DRIFT'}
 AddTaskReport @('MPO60_WRAPPER_POST session=1 exe=1 manifest4=1 installed4=1 loaded_core=1 inputs_unchanged=1 native_calls=0 target_writes=0 input=0')
}
if($taskCode -ne 0){throw ('MPO60_PROBE_REFUSED '+$taskCode+' report='+$taskReport)}
'MPO60_EVIDENCE_REPORT '+$taskReport
