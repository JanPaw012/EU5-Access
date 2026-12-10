# Own bridge build and focused fixtures. Never installs, starts or calls EU5.
[CmdletBinding()]
param([string[]]$Checks=@('bridge','navigation','activation','roots','account','tooltip_settings'),[switch]$ChecksOnly)
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$baselineDirectory=Join-Path $projectDirectory 'build\diagnostics\menu-read-20261028-023904-5420025\old542F'
$baselineReceipt=Join-Path $projectDirectory 'build\reports\public-caption-probe-build-20261024.json'
$baselineReceiptHash='83B5C4A7C527F795093EF7AC080C029119E0A2A3174DBBC5EBF87809CA420C7C'
$testSources=@{
 bridge='native\diagnostic_bridge_selftest.c';navigation='native\inprocess_navigation_selftest.c'
 activation='native\tester_activation_selftest.c';roots='native\gui_root_discovery_test.c'
 account='native\menu_account_selftest.c';tooltip_settings='native\tooltip_settings_source_selftest.c'
}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function TextHash([string]$value){[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($value)))}
function SourceHashes {
 @(Get-ChildItem -LiteralPath (Join-Path $projectDirectory 'native') -File |
   Where-Object {$_.Extension -in '.c','.inc','.h'} | Sort-Object Name |
   ForEach-Object {[ordered]@{File=('native\'+$_.Name);Hash=(Hash $_.FullName)}})
}
function Segment([string]$text,[string]$start,[string]$end) {
 $first=$text.IndexOf($start,[StringComparison]::Ordinal)
 if($first -lt 0){throw ('BRIDGE_READER_START_MISSING '+$start)}
 $last=$text.IndexOf($end,$first+$start.Length,[StringComparison]::Ordinal)
 if($last -lt 0){throw ('BRIDGE_READER_END_MISSING '+$end)}
 $text.Substring($first,$last-$first)
}
# C0DB phase1 is exactly17 reversible substitutions in three files. The
# manifest and header are hash-pinned; no unknown EXE or runtime switch exists.
$c0dbManifest=Join-Path $projectDirectory 'tools\compat_20261111\c0db_profile_substitutions.json'
$c0dbManifestHash='CE8782CD533C42773DFBB21238E044917D8BD6F236CC51F475F18F462A37F63B'
if((Hash $c0dbManifest) -cne $c0dbManifestHash){throw 'BRIDGE_C0DB_MANIFEST_CHANGED'}
$c0dbProfile=Get-Content -LiteralPath $c0dbManifest -Raw | ConvertFrom-Json
$c0dbExpectedFiles=@('native\credits_content.inc','native\eu5access_inprocess.c','native\gui_root_discovery.inc')
if($c0dbProfile.Kind -cne 'C0dbCompileTimeProfileSubstitutions' -or $c0dbProfile.Schema -ne 1 -or
   $c0dbProfile.ExpectedExeHash -cne 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF' -or
   $c0dbProfile.RuntimeSelector -ne $false -or $c0dbProfile.AdmitsDB67 -ne $false -or
   $c0dbProfile.Header -cne 'native\compat_c0db_profile.h' -or
   @($c0dbProfile.Sources).Count -ne 3 -or @($c0dbProfile.Edits).Count -ne 17 -or @($c0dbProfile.Symbols).Count -ne 9 -or
   @($c0dbProfile.Sources.File | Sort-Object -Unique).Count -ne 3 -or
   @($c0dbProfile.Sources.File | Where-Object {$_ -notin $c0dbExpectedFiles}).Count){throw 'BRIDGE_C0DB_SCOPE_CHANGED'}
$c0dbHeaderPath=Join-Path $projectDirectory $c0dbProfile.Header
if((Hash $c0dbHeaderPath) -cne $c0dbProfile.HeaderHash){throw 'BRIDGE_C0DB_HEADER_CHANGED'}
$c0dbHeaderText=[IO.File]::ReadAllText($c0dbHeaderPath)
foreach($symbol in $c0dbProfile.Symbols){
 if($symbol.Kind -eq 'sha256_byte_initializer'){continue}
 $definition='(?m)^#define\s+'+[regex]::Escape($symbol.Name)+'\s+'+[regex]::Escape($symbol.OldLiteral)+'\r?$'
 if([regex]::Matches($c0dbHeaderText,$definition).Count -ne 1){throw 'BRIDGE_C0DB_LITERAL_CHANGED'}
}
$c0dbDigestMatch=[regex]::Match($c0dbHeaderText,'#define C0DB_EXE_SHA256_BYTES\s*\{([^}]+)\}')
if(-not $c0dbDigestMatch.Success){throw 'BRIDGE_C0DB_DIGEST_MISSING'}
$c0dbDigest=[byte[]]@([regex]::Matches($c0dbDigestMatch.Groups[1].Value,'0x([0-9A-Fa-f]{2})\b') |
 ForEach-Object {[Convert]::ToByte($_.Groups[1].Value,16)})
if($c0dbDigest.Count -ne 32 -or [Convert]::ToHexString($c0dbDigest) -cne $c0dbProfile.ExpectedExeHash){throw 'BRIDGE_C0DB_DIGEST_CHANGED'}
function NormalizeC0dbSource([string]$file,[string]$text) {
 $source=@($c0dbProfile.Sources | Where-Object File -ceq $file)
 if($source.Count -ne 1){throw 'BRIDGE_C0DB_SOURCE_NOT_DECLARED'}
 $source=$source[0]
 $beforePath=Join-Path $projectDirectory ('build\diagnostics\c0db-profile-source-backup-20261111\'+[IO.Path]::GetFileName($file))
 if($source.BeforePath -cne $beforePath -or (Hash $beforePath) -cne $source.BeforeHash -or
    (Hash (Join-Path $projectDirectory $file)) -cne $source.AfterHash){throw 'BRIDGE_C0DB_SOURCE_CHANGED'}
 $sourceEdits=@($c0dbProfile.Edits | Where-Object File -ceq $file)
 if($sourceEdits.Count -ne $source.EditCount){throw 'BRIDGE_C0DB_EDIT_SET'}
 for($index=$sourceEdits.Count-1;$index -ge 0;--$index){
  $edit=$sourceEdits[$index]
  if($edit.Count -ne 1 -or [regex]::Matches($text,[regex]::Escape($edit.After)).Count -ne 1){throw 'BRIDGE_C0DB_EDIT_OCCURRENCES'}
  $text=$text.Replace($edit.After,$edit.Before)
 }
 if($text -cne [IO.File]::ReadAllText($beforePath)){throw 'BRIDGE_C0DB_NONMECHANICAL_CHANGE'}
 return $text
}
$c0dbNormalizedSources=@{};$c0dbProfileProof=@()
foreach($source in $c0dbProfile.Sources){
 $normalized=NormalizeC0dbSource $source.File ([IO.File]::ReadAllText((Join-Path $projectDirectory $source.File)))
 if((TextHash $normalized) -cne $source.BeforeHash){throw 'BRIDGE_C0DB_NORMALIZED_BYTE_HASH'}
 $c0dbNormalizedSources[$source.File]=$normalized
 $c0dbProfileProof+=@{File=$source.File;BeforeHash=$source.BeforeHash;CurrentHash=$source.AfterHash;EditCount=$source.EditCount;ExactReverseEqual=$true}
}
if((Hash $baselineReceipt) -cne $baselineReceiptHash){throw 'BRIDGE_BASELINE_RECEIPT_CHANGED'}
$baseline=Get-Content -LiteralPath $baselineReceipt -Raw | ConvertFrom-Json
$baselineCorePath=Join-Path $baselineDirectory 'eu5access_inprocess.c'
if((Hash $baselineCorePath) -cne $baseline.Sources.'eu5access_inprocess.c'){throw 'BRIDGE_BASELINE_SOURCE_CHANGED'}
$oldText=[IO.File]::ReadAllText($baselineCorePath).Replace("`r`n","`n")
$newText=$c0dbNormalizedSources['native\eu5access_inprocess.c'].Replace("`r`n","`n")
$readerProof=@()
$segments=@(
 @('inspect_object','static void inspect_object(','static BOOL readable_protection('),
 @('read_menu','static Context read_menu(','static BOOL build_menu_from_found('),
 @('build_menu_from_found','static BOOL build_menu_from_found(','typedef enum Discovery')
)
foreach($segment in $segments){
 $old=Segment $oldText $segment[1] $segment[2];$new=Segment $newText $segment[1] $segment[2]
 if($old -cne $new){throw ('BRIDGE_542F_READER_CHANGED '+$segment[0])}
 $readerProof+=@{Part=$segment[0];Equal=$true;Hash=(TextHash $old);C0dbProfileNormalized=$true}
}
foreach($name in @('credits_back.inc','credits_content.inc')){
 $rawHash=Hash (Join-Path (Join-Path $projectDirectory 'native') $name)
 $profileKey='native\'+$name
 $normalizedByProfile=$c0dbNormalizedSources.ContainsKey($profileKey)
 $hash=if($normalizedByProfile){TextHash $c0dbNormalizedSources[$profileKey]}else{$rawHash}
 if($hash -cne $baseline.Sources.$name){throw ('BRIDGE_542F_CONSUMER_CHANGED '+$name)}
 $readerProof+=@{Part=$name;Equal=$true;Hash=$hash;CurrentHash=$rawHash;RawEqual=($hash -ceq $rawHash);C0dbProfileNormalized=$normalizedByProfile}
}
# Three diagnostic-only refusals preserve scope0 behavior. Strip only these
# exact approved insertions, then compare the entire file with pinned542F.
$menuActivationPath=Join-Path $projectDirectory 'native\menu_activation.inc'
$oldMenuPath=Join-Path $baselineDirectory 'menu_activation.inc'
if((Hash $oldMenuPath) -cne $baseline.Sources.'menu_activation.inc'){throw 'BRIDGE_BASELINE_MENU_CHANGED'}
$menuActivation=[IO.File]::ReadAllText($menuActivationPath).Replace("`r`n","`n")
$publicFocus="    if(db_public_scope)return FALSE; /* Diagnostic public focus boundary. */`n"
$modal="        if(db_public_scope && count)return FALSE; /* Diagnostic modal boundary. */`n"
$focusOpen='            (db_public_scope || (!credits_focus_extra(menu,surface,pointer) && !ach_focus_extra(menu,surface,pointer) &&'
$focusClose='            !dw_focus_extra(menu,surface,pointer)))) :'
foreach($insertion in @($publicFocus,$modal,$focusOpen,$focusClose)){
 if(([regex]::Matches($menuActivation,[regex]::Escape($insertion))).Count -ne 1){throw 'BRIDGE_PUBLIC_SCOPE_GUARD_CHANGED'}
}
$menuActivation=$menuActivation.Replace($publicFocus,'').Replace($modal,'')
$menuActivation=$menuActivation.Replace($focusOpen,'            !credits_focus_extra(menu,surface,pointer) && !ach_focus_extra(menu,surface,pointer) &&')
$menuActivation=$menuActivation.Replace($focusClose,'            !dw_focus_extra(menu,surface,pointer)) :')
$oldMenuActivation=[IO.File]::ReadAllText($oldMenuPath).Replace("`r`n","`n")
if($menuActivation -cne $oldMenuActivation){throw 'BRIDGE_542F_MENU_ACTIVATION_CHANGED'}
$readerProof+=@{Part='menu_activation.inc';EqualAfterOnlyThreePublicScopeRefusals=$true;Hash=(TextHash $oldMenuActivation);CurrentHash=(Hash $menuActivationPath)}
foreach($check in $Checks){if(-not $testSources.ContainsKey($check)){throw 'BRIDGE_UNKNOWN_CHECK'}}
if(-not $Checks.Count -or @($Checks | Sort-Object -Unique).Count -ne $Checks.Count){throw 'BRIDGE_CHECKS_INVALID'}
$before=SourceHashes;$compilerHash=Hash $compiler;$builderHash=Hash $PSCommandPath
$started=[DateTime]::UtcNow.ToString('o');$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')
$runDirectory=Join-Path $projectDirectory ('build\diagnostic-bridge-'+$stamp)
[void][IO.Directory]::CreateDirectory($runDirectory)
$core=Join-Path $runDirectory 'EU5AccessCore.dll'
$globalCache=Join-Path $projectDirectory 'build\diagnostic-bridge-cache\global'
$localCache=Join-Path $projectDirectory 'build\diagnostic-bridge-cache\local'
$tempDirectory=Join-Path $projectDirectory 'build\diagnostic-bridge-cache\temp'
foreach($directory in @($globalCache,$localCache,$tempDirectory)){[void][IO.Directory]::CreateDirectory($directory)}
$savedEnvironment=@{}
foreach($name in @('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP')){$savedEnvironment[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
$results=@()
Push-Location $projectDirectory
try {
 [Environment]::SetEnvironmentVariable('ZIG_GLOBAL_CACHE_DIR',$globalCache,'Process')
 [Environment]::SetEnvironmentVariable('ZIG_LOCAL_CACHE_DIR',$localCache,'Process')
 [Environment]::SetEnvironmentVariable('TEMP',$tempDirectory,'Process')
 [Environment]::SetEnvironmentVariable('TMP',$tempDirectory,'Process')
 if(-not $ChecksOnly) {
  & $compiler @argsBase '-shared' '-o' $core 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0){throw 'BRIDGE_CORE_BUILD_FAILED'}
 }
 foreach($check in $Checks){
  $binary=Join-Path $runDirectory ($check+'.exe')
  & $compiler @argsBase '-Wno-unused-function' '-o' $binary $testSources[$check] '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0){throw ('BRIDGE_TEST_BUILD_FAILED '+$check)}
  $output=@(& $binary 2>&1);$exitCode=$LASTEXITCODE;$log=Join-Path $runDirectory ($check+'.txt')
  $output | Set-Content -LiteralPath $log -Encoding utf8
  $output | ForEach-Object {Write-Output $_}
  if($exitCode -ne 0){throw ('BRIDGE_TEST_FAILED '+$check)}
  $results+=@{Check=$check;Source=$testSources[$check];Binary=$binary;BinaryHash=(Hash $binary);Log=$log;LogHash=(Hash $log);ExitCode=$exitCode}
 }
} finally {
 foreach($name in $savedEnvironment.Keys){[Environment]::SetEnvironmentVariable($name,$savedEnvironment[$name],'Process')}
 Pop-Location
}
$after=SourceHashes
if(($before | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress) -or
 (Hash $compiler) -cne $compilerHash -or (Hash $PSCommandPath) -cne $builderHash -or
 (Hash $c0dbManifest) -cne $c0dbManifestHash){throw 'BRIDGE_BUILD_INPUT_CHANGED'}
if($ChecksOnly) {
 $report=Join-Path $runDirectory 'checks-only.json'
 [ordered]@{StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');ChecksOnly=$true
  Checks=$Checks;Reports=$results;SourcesBefore=$before;SourcesAfter=$after;CompilerHash=$compilerHash;BuilderHash=$builderHash
  Reader542FProof=$readerProof;C0dbProfileManifest=$c0dbManifest;C0dbProfileManifestHash=$c0dbManifestHash;C0dbProfileProof=$c0dbProfileProof;CoreBuilt=$false;GameStart=$false;Installation=$false;GameMemoryRead=$false;NVDA=$false
 } | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $report -Encoding utf8
 'DIAGNOSTIC_BRIDGE_CHECKS_ONLY '+$report
 return
}
$coreHash=Hash $core
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.diagnostic-bridge-'+$coreHash.Substring(0,12)+'.dll')
if(Test-Path -LiteralPath $archive){if((Hash $archive) -cne $coreHash){throw 'BRIDGE_ARCHIVE_CONFLICT'}}
else {[IO.File]::Copy($core,$archive,$false)}
$report=Join-Path $projectDirectory ('build\reports\diagnostic-bridge-artifact-'+$coreHash.Substring(0,12)+'-'+[DateTime]::UtcNow.ToString('yyyyMMdd')+'.json')
[ordered]@{
 StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$coreHash;Core=$core;Archive=$archive
 SourcesBefore=$before;SourcesAfter=$after;Compiler=$compiler;CompilerHash=$compilerHash;Builder=$PSCommandPath;BuilderHash=$builderHash
 Checks=$Checks;Reports=$results;Reader542FProof=$readerProof;C0dbProfileManifest=$c0dbManifest;C0dbProfileManifestHash=$c0dbManifestHash;C0dbProfileProof=$c0dbProfileProof;BaselineReceipt=$baselineReceipt;BaselineReceiptHash=$baselineReceiptHash
 CoreBuildWerror=$true;CoreBuildCount=1;CoreBuildTag='542F-diagnostic-v1-20261028'
 GameStart=$false;Installation=$false;GameMemoryRead=$false;NVDA=$false
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $report -Encoding utf8
'DIAGNOSTIC_BRIDGE_CORE '+$coreHash
'DIAGNOSTIC_BRIDGE_REPORT '+$report
