param()
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
. (Join-Path $workspace 'tools/compat_20261111/Get-LegacyReadProbeSources.ps1')
$baselinePath=Join-Path $workspace 'build/reports/diagnostic-bridge-artifact-DCB92AA9489D-20261111.json'
$baselineHash='01F3118EF262FE65849826D61B0010EF346B36B14543B80331A8ADF6F326EA5F'
if((Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash -cne $baselineHash){throw 'LEGACY_CORE_BASELINE_RECEIPT_CHANGED'}
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$sources=@(Get-LegacyReadProbeSources -Workspace $workspace)
$own=@('native/compat_db67_legacy_read_probe.c','native/compat_db67_legacy_read_profile.h','native/compat_db67_profile.h',
 'tools/compat_20261111/Get-LegacyReadProbeSources.ps1','tools/Build-EU5CompatLegacyRead.ps1','tools/Read-EU5CompatLegacyRead-20261111.ps1') |
 ForEach-Object {[IO.Path]::GetFullPath((Join-Path $workspace $_))}
$normalization=@()
foreach($source in $sources){
 if($source.Path -in $own){continue}
 $relative=[IO.Path]::GetRelativePath($workspace,$source.Path)
 $old=@($baseline.SourcesAfter | Where-Object {$_.File -ieq $relative})
 if($old.Count -ne 1){throw ('LEGACY_FROZEN_CORE_SOURCE_MISSING '+$relative)}
 if($source.Hash -cne $old[0].Hash){
    if($relative -ine 'native\diagnostic_bridge_transport.inc'){throw ('LEGACY_FROZEN_CORE_SOURCE_CHANGED '+$relative)}
    $literal='#define DB_CORE_BUILD "542F-diagnostic-v1-20261028"'
    $wrapped="#ifndef DB_CORE_BUILD`n"+$literal+"`n#endif"
    $actualText=[IO.File]::ReadAllText($source.Path)
    if([regex]::Matches($actualText,[regex]::Escape($wrapped)).Count -ne 1){throw 'LEGACY_TRANSPORT_NORMALIZATION_SHAPE'}
    $normalized=$actualText.Replace($wrapped,$literal)
    $normalizedHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($normalized)))
    if($normalizedHash -cne $old[0].Hash){throw 'LEGACY_TRANSPORT_NORMALIZATION_HASH'}
    $normalization+= [pscustomobject]@{Path=$source.Path;ActualHash=$source.Hash;BaselineHash=$old[0].Hash;NormalizedHash=$normalizedHash;Rule='Only exact DB_CORE_BUILD ifndef wrapper removed'}
 }
}
$profile=Join-Path $workspace 'native/compat_db67_profile.h'
if((Get-FileHash -LiteralPath $profile -Algorithm SHA256).Hash -cne '2D133FE52DA254F11DFDC351A938B5E52B27D0115B2D72A56F77DF9E8D6D715B'){throw 'LEGACY_DB67_PROFILE_CHANGED'}
$sessionPath=Join-Path $workspace 'build/reports/compat-read-start-20261111-65.json'
$sessionHash='2785BC7A2C09DA7A4445F76EBD0097DE1D78DC2B188834927823CD72B2AAD517'
if((Get-FileHash -LiteralPath $sessionPath -Algorithm SHA256).Hash -cne $sessionHash){throw 'LEGACY_SESSION_CHANGED'}
$compiler=Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$attempt=Join-Path $workspace ('build/compat-legacy-read-20261111/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
[IO.Directory]::CreateDirectory($attempt) | Out-Null
$envNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP');$prior=@{}
foreach($name in $envNames){$prior[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try {
 $cache=Join-Path $workspace 'build/compat-legacy-read-cache'
 foreach($folder in @('global','local','temp')){[IO.Directory]::CreateDirectory((Join-Path $cache $folder)) | Out-Null}
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
 $env:TEMP=Join-Path $cache 'temp';$env:TMP=$env:TEMP
 $probeCandidate=Join-Path $attempt 'EU5AccessCompatDB67LegacyRead.exe'
 $testCandidate=Join-Path $attempt 'EU5AccessCompatDB67LegacyReadSelfTest.exe'
 $testLog=Join-Path $attempt 'selftest.txt';$source=Join-Path $workspace 'native/compat_db67_legacy_read_probe.c'
 $common=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
 foreach($mode in @('fixture','probe')){
    $extra=@();if($mode -eq 'fixture'){$extra=@('-DEU5_LEGACY_READ_SELFTEST')}
    $binary=if($mode -eq 'fixture'){$testCandidate}else{$probeCandidate}
    $output=@(& $compiler @common @extra '-o' $binary $source '-lkernel32' '-ladvapi32' '-luser32' 2>&1)
    $code=$LASTEXITCODE;$text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
    [IO.File]::WriteAllText((Join-Path $attempt ($mode+'-compiler.txt')),('ExitCode='+$code+[Environment]::NewLine+$text+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
    if($code -ne 0){throw ('LEGACY_BUILD_FAILED mode='+$mode+' exit='+$code+' '+$text)}
    if($mode -eq 'fixture'){
        $output=@(& $testCandidate 2>&1);$testExit=$LASTEXITCODE;$testText=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
        [IO.File]::WriteAllText($testLog,$testText+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
        if($testExit -ne 0 -or $testText -notmatch '^PASS compat_db67_legacy_read checks=\d+ private_payload_reads=0 id0_payload_reads=0 game_calls=0 game_start=0 hooks=0 input=0$'){
            throw ('LEGACY_FIXTURE_FAILED exit='+$testExit+' log='+$testLog+' '+$testText)
        }
    }
 }
 $after=@(Get-LegacyReadProbeSources -Workspace $workspace)
 if(($sources | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress)){throw 'LEGACY_SOURCE_CHANGED_DURING_BUILD'}
 $probe=Join-Path $workspace 'build/EU5AccessCompatDB67LegacyRead.exe'
 $test=Join-Path $workspace 'build/EU5AccessCompatDB67LegacyReadSelfTest.exe'
 $log=Join-Path $workspace 'build/reports/compat-legacy-read-selftest-20261111.txt'
 Copy-Item -LiteralPath $probeCandidate -Destination $probe;Copy-Item -LiteralPath $testCandidate -Destination $test;Copy-Item -LiteralPath $testLog -Destination $log
 $receipt=[ordered]@{
  Kind='EU5DB67LegacyReadProbeBuild';Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o');Sources=$sources
  ProbePath=$probe;ProbeHash=(Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash
  SelfTestPath=$test;SelfTestHash=(Get-FileHash -LiteralPath $test -Algorithm SHA256).Hash
  SelfTestLog=$log;SelfTestLogHash=(Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash;SelfTestExitCode=$testExit
  BuildWerror=$true;BaselineNormalization=$normalization;BaselineReceiptHash=$baselineHash;SessionReceiptHash=$sessionHash;SourceReaderUnchanged=$true
  ExpectedExeHash='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
  CompilerHash=(Get-FileHash -LiteralPath $compiler -Algorithm SHA256).Hash
  GameStarted=$false;ProbeExecuted=$false;Installed=$false
 }
 $receiptPath=Join-Path $attempt 'receipt.json';$canonical=Join-Path $workspace 'build/reports/compat-legacy-read-build-20261111.json'
 [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 6)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 Copy-Item -LiteralPath $receiptPath -Destination $canonical
 [pscustomobject]@{Result='LEGACY_READ_PROBE_FIXTURE_PASS';Receipt=$canonical;AttemptReceipt=$receiptPath;SelfTest=$testText} | ConvertTo-Json
} finally {foreach($name in $envNames){[Environment]::SetEnvironmentVariable($name,$prior[$name],'Process')}}