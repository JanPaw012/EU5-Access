# User confirmed ordinary closure. Exact own Core only; the shared updater
# independently rechecks closed EU5, EXE and all four files, then backs up.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='AEFF853F24E0225D15AABA4E89C20D7D063520C5B7FA94A73961CC9FBDC8DC5B'
$newCore='6ABACDC0FE886A602565C5F2D3A5B9B930ACFF34112D5BDE25A666DCEFEC6063'
$core=Join-Path $projectDirectory 'build\EU5AccessCore.lobby-list-exit-6ABACDC0FE88.dll'
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'LOBBY_LIST_EXIT_INSTALL_GAME_RUNNING'}
$metadata=Get-Item -LiteralPath $exe
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'LOBBY_LIST_EXIT_INSTALL_EXE_MISMATCH'}
if((Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne $newCore){throw 'LOBBY_LIST_EXIT_INSTALL_ARTIFACT_MISMATCH'}
$manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $manifest.Files.Core -ne $oldCore){throw 'LOBBY_LIST_EXIT_INSTALL_ORIGIN_MISMATCH'}
'LOBBY_LIST_EXIT_INSTALL_PRE closed=1 exe='+$metadata.FullName+' version='+$metadata.VersionInfo.FileVersion+' hash='+$expectedExe
& (Join-Path $projectDirectory 'Update-InProcessCore.ps1') -CorePath $core
$updated=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$installedCore=Join-Path $metadata.DirectoryName 'EU5AccessCore.dll'
if($updated.Files.Core -ne $newCore -or (Get-FileHash -LiteralPath $installedCore -Algorithm SHA256).Hash -ne $newCore){throw 'LOBBY_LIST_EXIT_INSTALL_POST_MISMATCH'}
'LOBBY_LIST_EXIT_INSTALL_POST core='+$newCore+'; no game start'
