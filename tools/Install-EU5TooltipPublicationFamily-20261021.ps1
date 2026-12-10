# Guarded update after ordinary user closure. Changes only own Core/manifest;
# never starts the game. Both rollback copies are verified before mutation.
[CmdletBinding(PositionalBinding=$false)]param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='F27D8DA2BE8056E85E0279207A78FA9DEE63DC7B9D457FF4A6499B840CE8FDD2'
$newCore='1E68A466235BC9A3CD8DB6C001E0BE2B953330D9F9E5C45F8FB02CEE40215A8C'
$archive=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-stabilization-1E68A466235B.dll'
$artifactMetadataPath=Join-Path $projectDirectory 'build\reports\lobby-stabilization-artifact-1E68A466235B-20261020.json'
$artifactMetadataHash='B4BFBF6EFAEE9BDF4CA7E4CC7C84A9271EF5955E5D2E0DF85D9C2D7C4C4FEFB3'
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
$filenames=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
$fixed=@{
 Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
 Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
 License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
function FileHash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function ReplaceOwnedFile([string]$staged,[string]$destination,[string]$displaced,[string]$newHash,[string]$oldHash) {
 if([string]::IsNullOrEmpty($displaced) -or (Test-Path -LiteralPath $displaced) -or
    (FileHash $staged) -ne $newHash -or (FileHash $destination) -ne $oldHash){throw 'LOBBY_STABILIZATION_REPLACE_UNRECOGNIZED_STATE'}
 [IO.File]::Replace($staged,$destination,$displaced)
 if((FileHash $destination) -ne $newHash -or (FileHash $displaced) -ne $oldHash){throw 'LOBBY_STABILIZATION_REPLACE_POST_MISMATCH'}
}
function AssertClosed {
 if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'LOBBY_STABILIZATION_INSTALL_GAME_RUNNING'}
}
function AssertState([string]$diskCore,[string]$manifestCore,[string]$manifestHash,[bool]$checkArchive=$true) {
 AssertClosed
 $metadata=Get-Item -LiteralPath $exe
 if($metadata.VersionInfo.FileMajorPart -ne 1 -or $metadata.VersionInfo.FileMinorPart -ne 0 -or
    (FileHash $exe) -ne $expectedExe){throw 'LOBBY_STABILIZATION_INSTALL_EXE_MISMATCH'}
 if((FileHash $manifestPath) -ne $manifestHash){throw 'LOBBY_STABILIZATION_INSTALL_MANIFEST_CHANGED'}
 $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
 $keys=@($manifest.Files.PSObject.Properties.Name)
 if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $keys.Count -ne 4 -or
    @($keys | Where-Object {-not $filenames.ContainsKey($_)}).Count){throw 'LOBBY_STABILIZATION_INSTALL_MANIFEST_MISMATCH'}
 foreach($name in $filenames.Keys) {
  $expectedManifest=if($name -eq 'Core'){$manifestCore}else{$fixed[$name]}
  $expectedDisk=if($name -eq 'Core'){$diskCore}else{$fixed[$name]}
  if($manifest.Files.$name -ne $expectedManifest -or
     (FileHash (Join-Path $bin $filenames[$name])) -ne $expectedDisk){throw ('LOBBY_STABILIZATION_INSTALL_FILE_MISMATCH_'+$name)}
 }
 if($checkArchive -and ((FileHash $archive) -ne $newCore -or
    (FileHash $artifactMetadataPath) -ne $artifactMetadataHash)){throw 'LOBBY_STABILIZATION_INSTALL_ARTIFACT_MISMATCH'}
 if((FileHash $manifestPath) -ne $manifestHash){throw 'LOBBY_STABILIZATION_INSTALL_MANIFEST_CHANGED'}
 AssertClosed
}
$oldManifestHash=FileHash $manifestPath
AssertState $oldCore $oldCore $oldManifestHash
$exeVersion=(Get-Item -LiteralPath $exe).VersionInfo.FileVersion
if($CheckOnly){'LOBBY_STABILIZATION_INSTALL_GUARDS_OK; no copies, installation changes or start';return}
$backup=Join-Path $projectDirectory ('build\inprocess-backups\'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-tooltip-publication-family-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $backup -ErrorAction Stop | Out-Null
$backupCore=Join-Path $backup 'EU5AccessCore.dll'
$backupManifest=Join-Path $backup 'inprocess-install.json'
$installedCore=Join-Path $bin $filenames.Core
[IO.File]::Copy($installedCore,$backupCore,$false)
[IO.File]::Copy($manifestPath,$backupManifest,$false)
function AssertBackup {
 if((FileHash $backupCore) -ne $oldCore -or (FileHash $backupManifest) -ne $oldManifestHash){throw 'LOBBY_STABILIZATION_INSTALL_BACKUP_MISMATCH'}
}
AssertBackup
# Stage only inside our new workspace backup directory. Atomic replacement
# preserves the original archive and leaves each destination recognizably old/new.
$stagedCore=Join-Path $backup 'new-Core.staged'
$stagedManifest=Join-Path $backup 'new-manifest.staged'
$displacedCore=Join-Path $backup 'install-Core.displaced'
$displacedManifest=Join-Path $backup 'install-manifest.displaced'
[IO.File]::Copy($archive,$stagedCore,$false)
if((FileHash $stagedCore) -ne $newCore){throw 'LOBBY_STABILIZATION_INSTALL_STAGED_CORE_MISMATCH'}
$updated=Get-Content -LiteralPath $backupManifest -Raw | ConvertFrom-Json
$updated.Files.Core=$newCore
$manifestBytes=[Text.UTF8Encoding]::new($false).GetBytes(($updated | ConvertTo-Json -Depth 4))
$manifestStream=[IO.File]::Open($stagedManifest,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$manifestStream.Write($manifestBytes,0,$manifestBytes.Length)}finally{$manifestStream.Dispose()}
$newManifestHash=FileHash $stagedManifest
function AssertRollbackOwned {
 AssertClosed
 if((FileHash $exe) -ne $expectedExe){throw 'ROLLBACK_EXE_MISMATCH'}
 foreach($name in $fixed.Keys) {
  if((FileHash (Join-Path $bin $filenames[$name])) -ne $fixed[$name]){throw ('ROLLBACK_FOREIGN_FILE_'+$name)}
 }
 if((FileHash $installedCore) -notin @($oldCore,$newCore) -or
    (FileHash $manifestPath) -notin @($oldManifestHash,$newManifestHash)){throw 'ROLLBACK_FOREIGN_CORE_OR_MANIFEST'}
 AssertBackup
 AssertClosed
}
$mutationAttempted=$false
try {
 AssertBackup
 AssertState $oldCore $oldCore $oldManifestHash
 if((FileHash $stagedCore) -ne $newCore -or (FileHash $stagedManifest) -ne $newManifestHash){throw 'LOBBY_STABILIZATION_INSTALL_STAGING_CHANGED'}
 $mutationAttempted=$true
 ReplaceOwnedFile $stagedCore $installedCore $displacedCore $newCore $oldCore
 # Recheck the complete transitional state immediately before manifest replacement.
 AssertState $newCore $oldCore $oldManifestHash
 if((FileHash $stagedManifest) -ne $newManifestHash){throw 'LOBBY_STABILIZATION_INSTALL_STAGING_CHANGED'}
 ReplaceOwnedFile $stagedManifest $manifestPath $displacedManifest $newManifestHash $oldManifestHash
 AssertState $newCore $newCore $newManifestHash
} catch {
 $installFailure=$_.Exception.Message
 if($mutationAttempted) {
  try {
   AssertRollbackOwned
   if((FileHash $installedCore) -ne $oldCore) {
    $rollbackCore=Join-Path $backup 'rollback-Core.staged'
    [IO.File]::Copy($backupCore,$rollbackCore,$false)
    if((FileHash $rollbackCore) -ne $oldCore){throw 'ROLLBACK_STAGING_MISMATCH'}
    AssertRollbackOwned
    ReplaceOwnedFile $rollbackCore $installedCore (Join-Path $backup 'rollback-Core.displaced') $oldCore $newCore
   }
   if((FileHash $manifestPath) -ne $oldManifestHash) {
    $rollbackManifest=Join-Path $backup 'rollback-manifest.staged'
    [IO.File]::Copy($backupManifest,$rollbackManifest,$false)
    if((FileHash $rollbackManifest) -ne $oldManifestHash){throw 'ROLLBACK_STAGING_MISMATCH'}
    AssertRollbackOwned
    ReplaceOwnedFile $rollbackManifest $manifestPath (Join-Path $backup 'rollback-manifest.displaced') $oldManifestHash $newManifestHash
   }
   AssertState $oldCore $oldCore $oldManifestHash $false
  } catch {throw ('LOBBY_STABILIZATION_INSTALL_FAILED; rollback refused/failed; backup='+$backup+'; install='+$installFailure+'; rollback='+$_.Exception.Message)}
 }
 throw ('LOBBY_STABILIZATION_INSTALL_FAILED; original owned state retained/restored; backup='+$backup+'; reason='+$installFailure)
}
'LOBBY_STABILIZATION_INSTALL_POST closed=1 exe='+$exe+' version='+$exeVersion+' exe_hash='+$expectedExe+' core='+$newCore+' files=4 backup='+$backup+'; no game start'

