# Run only after the user's ordinary closure confirmation. No game start.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='6ABACDC0FE886A602565C5F2D3A5B9B930ACFF34112D5BDE25A666DCEFEC6063'
$newCore='ECFF4659A123E818AC15B2B9A395FAF7B0EA67C2BC611192F4EA9D8FD2DD678F'
$core=Join-Path $projectDirectory 'build\EU5AccessCore.list-closed-ack-ECFF4659A123.dll'
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'LIST_CLOSED_ACK_INSTALL_GAME_RUNNING'}
$metadata=Get-Item -LiteralPath $exe
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'LIST_CLOSED_ACK_INSTALL_EXE_MISMATCH'}
if((Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne $newCore){throw 'LIST_CLOSED_ACK_INSTALL_ARTIFACT_MISMATCH'}
$manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $manifest.Files.Core -ne $oldCore){throw 'LIST_CLOSED_ACK_INSTALL_ORIGIN_MISMATCH'}
'LIST_CLOSED_ACK_INSTALL_PRE closed=1 exe='+$metadata.FullName+' version='+$metadata.VersionInfo.FileVersion+' hash='+$expectedExe
# Independently checks exact four owned files, closure again before copying,
# saves old Core/manifest and rolls back if copy or manifest verification fails.
& (Join-Path $projectDirectory 'Update-InProcessCore.ps1') -CorePath $core
$updated=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$installedCore=Join-Path $metadata.DirectoryName 'EU5AccessCore.dll'
if($updated.Files.Core -ne $newCore -or (Get-FileHash -LiteralPath $installedCore -Algorithm SHA256).Hash -ne $newCore){throw 'LIST_CLOSED_ACK_INSTALL_POST_MISMATCH'}
'LIST_CLOSED_ACK_INSTALL_POST core='+$newCore+'; no game start'
