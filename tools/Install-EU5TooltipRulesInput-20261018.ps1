# Run after the user's ordinary closure confirmation. No game start.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='ECFF4659A123E818AC15B2B9A395FAF7B0EA67C2BC611192F4EA9D8FD2DD678F'
$newCore='E1361F223F820681FBE09382FAFB1CBE038F0B09A1FB023D21A8EC500C7DB833'
$core=Join-Path $projectDirectory 'build\EU5AccessCore.tooltip-boundary-rules-input-E1361F223F82.dll'
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'TOOLTIP_RULES_INPUT_INSTALL_GAME_RUNNING'}
$metadata=Get-Item -LiteralPath $exe
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'TOOLTIP_RULES_INPUT_INSTALL_EXE_MISMATCH'}
if((Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne $newCore){throw 'TOOLTIP_RULES_INPUT_INSTALL_ARTIFACT_MISMATCH'}
$manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $manifest.Files.Core -ne $oldCore){throw 'TOOLTIP_RULES_INPUT_INSTALL_ORIGIN_MISMATCH'}
'TOOLTIP_RULES_INPUT_INSTALL_PRE closed=1 exe='+$metadata.FullName+' version='+$metadata.VersionInfo.FileVersion+' hash='+$expectedExe
# Common updater independently proves the exact four owned files, rechecks
# closure, saves old Core/manifest and rolls back a failed copy/verification.
& (Join-Path $projectDirectory 'Update-InProcessCore.ps1') -CorePath $core
$updated=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$installedCore=Join-Path $metadata.DirectoryName 'EU5AccessCore.dll'
if($updated.Files.Core -ne $newCore -or (Get-FileHash -LiteralPath $installedCore -Algorithm SHA256).Hash -ne $newCore){throw 'TOOLTIP_RULES_INPUT_INSTALL_POST_MISMATCH'}
'TOOLTIP_RULES_INPUT_INSTALL_POST core='+$newCore+'; no game start'
