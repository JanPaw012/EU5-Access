# Run only after the user's ordinary closure confirmation. No game start.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$oldCore='ECFF4659A123E818AC15B2B9A395FAF7B0EA67C2BC611192F4EA9D8FD2DD678F'
$newCore='08F80255AD9C343DC9B573AA521CBBCB999CA7E6F8544F7F1C49D0FB91DE798D'
$core=Join-Path $projectDirectory 'build\EU5AccessCore.nested-boundary-08F80255AD9C.dll'
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'TOOLTIP_NESTED_BOUNDARY_INSTALL_GAME_RUNNING'}
$metadata=Get-Item -LiteralPath $exe
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe){throw 'TOOLTIP_NESTED_BOUNDARY_INSTALL_EXE_MISMATCH'}
if((Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne $newCore){throw 'TOOLTIP_NESTED_BOUNDARY_INSTALL_ARTIFACT_MISMATCH'}
$manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExe -or $manifest.Files.Core -ne $oldCore){throw 'TOOLTIP_NESTED_BOUNDARY_INSTALL_ORIGIN_MISMATCH'}
'TOOLTIP_NESTED_BOUNDARY_INSTALL_PRE closed=1 exe='+$metadata.FullName+' version='+$metadata.VersionInfo.FileVersion+' hash='+$expectedExe
# Independently checks exact four owned files, closure again before copying,
# saves old Core/manifest and rolls back if copy or manifest verification fails.
& (Join-Path $projectDirectory 'Update-InProcessCore.ps1') -CorePath $core
$updated=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$installedCore=Join-Path $metadata.DirectoryName 'EU5AccessCore.dll'
if($updated.Files.Core -ne $newCore -or (Get-FileHash -LiteralPath $installedCore -Algorithm SHA256).Hash -ne $newCore){throw 'TOOLTIP_NESTED_BOUNDARY_INSTALL_POST_MISMATCH'}
'TOOLTIP_NESTED_BOUNDARY_INSTALL_POST core='+$newCore+'; no game start'
