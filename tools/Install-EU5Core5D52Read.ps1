# The installation approval is separate from any permission to start EU5.
[CmdletBinding(SupportsShouldProcess=$false)]param([switch]$Install,[switch]$Tester,[switch]$TesterRect,[switch]$MenuValues,[switch]$PublicNavigation,[switch]$CreditsKeys,[switch]$OverlayNavigation,[switch]$FrontendContent,[switch]$SettingsKeys,[switch]$SettingsKeysFix,[switch]$SettingsPointFix,[switch]$UnifiedFrontend,[switch]$MenuRepair,[switch]$SettingsRepair,[switch]$AdaptiveRead,[switch]$EnglishRead)
$ErrorActionPreference='Stop'
$actions=[bool]($Tester -or $TesterRect -or $MenuValues -or $PublicNavigation -or $CreditsKeys -or $OverlayNavigation -or $FrontendContent -or $SettingsKeys -or $SettingsKeysFix -or $SettingsPointFix -or $UnifiedFrontend -or $MenuRepair -or $SettingsRepair)
if(@($Tester,$TesterRect,$MenuValues,$PublicNavigation,$CreditsKeys,$OverlayNavigation,$FrontendContent,$SettingsKeys,$SettingsKeysFix,$SettingsPointFix,$UnifiedFrontend,$MenuRepair,$SettingsRepair,$AdaptiveRead,$EnglishRead|Where-Object {$_}).Count -gt 1){throw 'CHOOSE_ONE_STAGE'}
$root=Split-Path -Parent $PSScriptRoot
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$expected='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
$buildExpected=$expected
$previousExe='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
$previousCore='2307941AC9EDD68DFE9CA16DF6A475BC2DA9FBD7A7AFF03B1CABDAE4BD303790'
$tag='5D52-frontend-read-20261202'
$buildName='core-5d52-read'
$buildKind='EU55D52PublicReadCoreBuild'
$installKind='EU55D52PublicReadCoreInstall'
if($actions){
 $previousExe=$expected
 $previousCore='CCDC9393CD183799002644478A3E053BF2765A6DFAF5491AE2E9128569B0DD74'
 $tag='5D52-tester-ok-20261202'
 $buildName='core-5d52-tester'
 $buildKind='EU55D52TesterCoreBuild'
 $installKind='EU55D52TesterCoreInstall'
}
if($TesterRect){
 $previousCore='A142AC6E074A3A5212287395AD201395CD6BCFD575A695FCDF0ADF965BD9E0C0'
 $tag='5D52-tester-rect-20261202'
 $buildName='core-5d52-tester-rect'
}
if($MenuValues){
 $previousCore='4EA3520FFE299781E13F20DB638A1A2C1165DE3BA053480F5D702F33E1959878'
 $tag='5D52-menu-values-20261202'
 $buildName='core-5d52-menu-values'
 $buildKind='EU55D52MenuValuesCoreBuild'
 $installKind='EU55D52MenuValuesCoreInstall'
}
if($PublicNavigation){
 $previousCore='AFFA0CD98658F828AC5DD298B62830B84BCD8E0ED45AA8734D40063CDD8E1858'
 $tag='5D52-public-navigation-20261208'
 $buildName='core-5d52-public-navigation'
 $buildKind='EU55D52PublicNavigationCoreBuild'
 $installKind='EU55D52PublicNavigationCoreInstall'
}
if($CreditsKeys){
 $previousCore='CDD70D9128052ABAC0E50FFA74098BD57D95D4A9FF205A98DFAAF0B32DA04D03'
 $tag='5D52-credits-keys-20261209'
 $buildName='core-5d52-credits-keys'
 $buildKind='EU55D52CreditsKeysCoreBuild'
 $installKind='EU55D52CreditsKeysCoreInstall'
}
if($OverlayNavigation){
 $previousCore='FF9014C091C45F6DD5AEB7BB26898A9F362C4CBD1A26D8C3FF866DCE347384AC'
 $tag='5D52-overlay-navigation-20261209'
 $buildName='core-5d52-overlay-navigation'
 $buildKind='EU55D52OverlayNavigationCoreBuild'
 $installKind='EU55D52OverlayNavigationCoreInstall'
}
if($FrontendContent){
 $previousCore='27069669E4795A0B825479AD96488F16BB3F82306DE23FB995E59AB6D5FD250B'
 $tag='5D52-frontend-content-20261209'
 $buildName='core-5d52-frontend-content'
 $buildKind='EU55D52FrontendContentCoreBuild'
 $installKind='EU55D52FrontendContentCoreInstall'
}
if($SettingsKeys -or $SettingsKeysFix -or $SettingsPointFix){
 $previousCore=if($SettingsKeysFix){'44519ABC08565354CB020C996E92F82AA78B2BB38E148B0A188635917330E707'}else{'712B7A406D3DFEF949661A13190717F2792C9938C14EAAC1D0BDF9289141B378'}
 $tag=if($SettingsKeysFix){'5D52-settings-keys-fix-20261209'}else{'5D52-settings-keys-20261209'}
 $buildName=if($SettingsKeysFix){'core-5d52-settings-keys-fix'}else{'core-5d52-settings-keys'}
 $buildKind='EU55D52SettingsKeysCoreBuild'
 $installKind='EU55D52SettingsKeysCoreInstall'
}
if($SettingsPointFix){
 $previousCore='80E33D0F4187EDDE68CF313E637BE10C8DCC41178DDD26E4F27267B20D0E72DF'
 $tag='5D52-settings-point-20261209'
 $buildName='core-5d52-settings-point'
}
if($UnifiedFrontend){
 $previousCore='2776739DCF77B8951A463BD7AB6148F95DF0E92937A1E5C4C102385888047736'
 $tag='5D52-unified-frontend-20261209'
 $buildName='core-5d52-unified-frontend'
 $buildKind='EU55D52SettingsKeysCoreBuild'
 $installKind='EU55D52UnifiedFrontendCoreInstall'
}
if($MenuRepair){
 $previousCore='ECD7B186EDA47F62DF94F9A024566A94C8A489918A2C4F308A8B9241DF1E4DF5'
 $tag='5D52-menu-repair-20261209'
 $buildName='core-5d52-menu-repair'
 $buildKind='EU55D52MenuRepairCoreBuild'
 $installKind='EU55D52MenuRepairCoreInstall'
}
if($SettingsRepair){
 $previousCore='0A1C6CCB9EFDAC7C0D2ACD75923032A44DC354D1DC56797BCFD98BF1A496D045'
 $tag='5D52-settings-repair-20261209'
 $buildName='core-5d52-settings-repair'
 $buildKind='EU55D52SettingsRepairCoreBuild'
 $installKind='EU55D52SettingsRepairCoreInstall'
}
$buildDate=if($CreditsKeys -or $OverlayNavigation -or $FrontendContent -or $SettingsKeys -or $SettingsKeysFix -or $SettingsPointFix -or $UnifiedFrontend -or $MenuRepair -or $SettingsRepair){'20261209'}elseif($PublicNavigation){'20261208'}else{'20261202'}
if($AdaptiveRead){
 $previousExe=$buildExpected
 $expected='54277FB590B96577C3E9DF92F9B9EDD5BA308583518464850008F003E7059B73'
 $previousCore='0AA6D8F939D3709ABB2481938ED3179F865258430987A66FB3A4A1411A8F2BCB'
 $tag='adaptive-read-20261210'
 $buildName='core-adaptive-read'
 $buildDate='20261210'
 $buildKind='EU5AdaptiveReadCoreBuild'
 $installKind='EU5AdaptiveReadCoreInstall'
}
if($EnglishRead){
 $expected='54277FB590B96577C3E9DF92F9B9EDD5BA308583518464850008F003E7059B73'
 $previousExe=$expected
 $previousCore='7E7EFC6BCFA74101AA4804524918F1CECA2D8917FFE158B20A520B53C6ECD8F1'
 $tag='adaptive-english-dialog-20261210'
 $buildName='core-adaptive-english-dialog'
 $buildDate='20261210'
 $buildKind='EU5AdaptiveEnglishCoreBuild'
 $installKind='EU5AdaptiveEnglishCoreInstall'
}
$manifestPath=Join-Path $root 'build/inprocess-install.json'
$buildPath=Join-Path $root ('build/reports/'+$buildName+'-build-'+$buildDate+'.json')
$receiptPath=Join-Path $root ('build/reports/'+$buildName+'-install-'+$buildDate+'.json')
$files=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function AssertClosed {
 if(@(Get-CimInstance Win32_Process -Filter "Name='eu5.exe'" -ErrorAction Stop).Count -or
    (Get-Process eu5 -ErrorAction SilentlyContinue)){throw 'EU5_RUNNING_CLOSE_NORMALLY'}
}
function AssertOrdinaryPath([string]$path){
 $item=Get-Item -LiteralPath $path -Force
 while($item){
  if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'REPARSE_PATH'}
  $parent=[IO.Path]::GetDirectoryName($item.FullName)
  $item=if($parent){Get-Item -LiteralPath $parent -Force}else{$null}
 }
}
function AssertGameFiles($manifest,[string]$coreHash){
 if((Hash (Join-Path $bin 'eu5.exe')) -cne $expected){throw 'EXE_HASH_MISMATCH'}
 foreach($key in $files.Keys){
  $path=Join-Path $bin $files[$key]
  AssertOrdinaryPath $path
  $wanted=if($key -eq 'Core'){$coreHash}else{$manifest.Files.$key}
  if((Hash $path) -cne $wanted){throw ('OWN_FILE_MISMATCH '+$key)}
 }
}
if(Test-Path -LiteralPath $receiptPath){throw 'INSTALL_RECEIPT_EXISTS'}
AssertClosed
AssertOrdinaryPath (Join-Path $bin 'eu5.exe')
$manifestBefore=Hash $manifestPath
$manifest=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
$keys=@($manifest.Files.PSObject.Properties.Name)
if($manifest.Mode -cne 'Active' -or $manifest.ExeHash -cne $previousExe -or $manifest.Files.Core -cne $previousCore -or
   $keys.Count -ne 4 -or @($keys|Where-Object{-not $files.ContainsKey($_)}).Count){throw 'UNKNOWN_OWN_INSTALLATION'}
AssertGameFiles $manifest $previousCore
$buildHash=Hash $buildPath
$build=Get-Content -LiteralPath $buildPath -Raw|ConvertFrom-Json
if($UnifiedFrontend -and $build.CoreHash -cne 'ECD7B186EDA47F62DF94F9A024566A94C8A489918A2C4F308A8B9241DF1E4DF5'){
 throw 'UNIFIED_FRONTEND_CANDIDATE_MISMATCH'
}
if($MenuRepair -and $build.CoreHash -cne '0A1C6CCB9EFDAC7C0D2ACD75923032A44DC354D1DC56797BCFD98BF1A496D045'){
 throw 'MENU_REPAIR_CANDIDATE_MISMATCH'
}
if($SettingsRepair -and $build.CoreHash -cne '0AA6D8F939D3709ABB2481938ED3179F865258430987A66FB3A4A1411A8F2BCB'){
 throw 'SETTINGS_REPAIR_CANDIDATE_MISMATCH'
}
if($AdaptiveRead -and $build.CoreHash -cne '06C207776B257AA6466696EFC2B2CC3B6B7903232BFC40D8D7107708FB9735F9'){
 throw 'ADAPTIVE_READER_CANDIDATE_MISMATCH'
}
if($EnglishRead -and $build.CoreHash -cne '3F6C6AD748DC56671C2DB0B871CDDF9721D39CB68EC55E934B863CFC44FC0918'){
 throw 'ENGLISH_READER_CANDIDATE_MISMATCH'
}
$artifactRoot=[IO.Path]::GetFullPath((Join-Path $root ('build/'+$buildName)))+'\'
$buildCore=[IO.Path]::GetFullPath($build.Core)
$linkedIr=[IO.Path]::GetFullPath($build.LinkedIR)
if($build.Kind -cne $buildKind -or $build.ExpectedExeHash -cne $buildExpected -or
   $build.CoreTag -cne $tag -or $build.Werror -ne $true -or $build.ActionsEnabled -ne ($actions -or $AdaptiveRead -or $EnglishRead) -or
   $build.DllRuntimeTrial -ne $false -or $build.Installed -ne $false -or
   -not $buildCore.StartsWith($artifactRoot,[StringComparison]::OrdinalIgnoreCase) -or
   -not $linkedIr.StartsWith($artifactRoot,[StringComparison]::OrdinalIgnoreCase) -or
   (Hash $buildCore) -cne $build.CoreHash -or (Hash $linkedIr) -cne $build.LinkedIRHash -or
   ($build.SelfTest -join ' ') -notmatch '^PASS core_5d52_read_stage checks=\d+ game_calls=0'){throw 'CORE_PROVENANCE'}
foreach($p in @($build.Sources)+@($build.RuntimeReaderProof)){
 if((Hash $p.Path) -cne $p.Hash){throw 'CORE_PROOF_CHANGED'}
}
if($PublicNavigation){
 $testerScan=Get-Content -Raw -LiteralPath (Join-Path $root 'build/reports/public-button-scan-5d52-clear-pointer-20261208.json') | ConvertFrom-Json
 $menuScan=Get-Content -Raw -LiteralPath (Join-Path $root 'build/reports/public-button-scan-5d52-open-menu-20261208.json') | ConvertFrom-Json
 foreach($scan in @($testerScan,$menuScan)){
  if($scan.kind -cne 'EU55D52FrontendReaderProbe' -or $scan.identity -ne $true -or
     $scan.public_button_scan_matches -ne $true -or $scan.private_payload_reads -ne 0 -or
     $scan.text_logged -ne $false -or $scan.game_calls -ne 0){throw 'PUBLIC_BUTTON_SCAN_UNCONFIRMED'}
 }
 if(!$testerScan.tester_read -or $testerScan.menu_read -or $testerScan.public_button_scan_count -ne 1 -or
    !$menuScan.menu_read -or $menuScan.tester_read -or $menuScan.public_button_scan_count -ne 9 -or
    $testerScan.pid -ne $menuScan.pid -or $testerScan.creation -ne $menuScan.creation){throw 'PUBLIC_BUTTON_SCAN_INCOMPLETE'}
}
if(-not $Install){
 [pscustomobject]@{Result='CHECK_ONLY_PASS';Exe=$expected;Core=$build.CoreHash;Scope=$build.Scope}
 return
}
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$backup=Join-Path $root ('build/inprocess-backups/'+$stamp+'-'+$buildName)
[void][IO.Directory]::CreateDirectory($backup)
foreach($key in $files.Keys){
 $copy=Join-Path $backup $files[$key]
 Copy-Item -LiteralPath (Join-Path $bin $files[$key]) -Destination $copy
 if((Hash $copy) -cne $manifest.Files.$key){throw 'BACKUP_HASH_MISMATCH'}
}
$backupManifest=Join-Path $backup 'inprocess-install.json'
Copy-Item -LiteralPath $manifestPath -Destination $backupManifest
if((Hash $backupManifest) -cne $manifestBefore){throw 'BACKUP_MANIFEST_MISMATCH'}
AssertClosed
AssertGameFiles $manifest $previousCore
if((Hash $manifestPath) -cne $manifestBefore -or (Hash $buildPath) -cne $buildHash -or
   (Hash $buildCore) -cne $build.CoreHash){throw 'PRE_REPLACE_IDENTITY_CHANGED'}
$target=Join-Path $bin $files.Core
$staged=Join-Path $bin ('.EU5AccessCore-'+[Guid]::NewGuid().ToString('N')+'.tmp')
$swapBackup=Join-Path $backup 'previous-core-from-replace.dll'
$replaced=$false
try {
 [IO.File]::Copy($buildCore,$staged,$false)
 if((Hash $staged) -cne $build.CoreHash){throw 'STAGED_HASH_MISMATCH'}
 AssertClosed
 [IO.File]::Replace($staged,$target,$swapBackup)
 $replaced=$true
 if((Hash $swapBackup) -cne $previousCore){throw 'SWAP_BACKUP_MISMATCH'}
 AssertGameFiles $manifest $build.CoreHash
 $manifest.ExeHash=$expected
 $manifest.Files.Core=$build.CoreHash
 $manifest.CoreBuild=$tag
 $manifest.Scope=$build.Scope
 $manifest|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $manifestPath -Encoding utf8
 $saved=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
 if($saved.ExeHash -cne $expected -or $saved.Files.Core -cne $build.CoreHash -or $saved.CoreBuild -cne $tag){
  throw 'NEW_MANIFEST_MISMATCH'
 }
} catch {
 if($replaced){
  AssertClosed
  if((Hash $target) -cne $build.CoreHash){throw 'ROLLBACK_TARGET_CHANGED'}
  [IO.File]::Copy((Join-Path $backup $files.Core),$staged,$false)
  [IO.File]::Replace($staged,$target,(Join-Path $backup 'failed-candidate-from-replace.dll'))
  Copy-Item -LiteralPath $backupManifest -Destination $manifestPath -Force
  if((Hash $target) -cne $previousCore -or (Hash $manifestPath) -cne $manifestBefore){throw 'ROLLBACK_VERIFY_FAILED'}
 }
 throw
} finally {
 if(Test-Path -LiteralPath $staged){Remove-Item -LiteralPath $staged}
}
$record=[ordered]@{Kind=$installKind;Schema=1;ExpectedExeHash=$expected;CoreHash=$build.CoreHash
 CoreTag=$tag;Scope=$build.Scope;BackupPath=$backup;PreviousCoreHash=$previousCore;ManifestBefore=$manifestBefore
 ManifestAfter=(Hash $manifestPath);BuildReceiptHash=$buildHash;GameStarted=$false;ActionsEnabled=$actions;DllRuntimeTrial=$false}
$record|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $receiptPath -Encoding utf8
$record|ConvertTo-Json -Depth 5
