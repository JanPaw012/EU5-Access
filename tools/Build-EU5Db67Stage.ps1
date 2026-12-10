# Separate limited DB67 Core candidate; no installation or game launch.
param([switch]$WorkerOnly,[switch]$ReaderOnly,[switch]$NativePreflightOnly,[switch]$PickerOnly,[switch]$ActorOnly,[switch]$AnimationOnly)
if(([int]$WorkerOnly.IsPresent+[int]$ReaderOnly.IsPresent+[int]$NativePreflightOnly.IsPresent+[int]$PickerOnly.IsPresent+[int]$ActorOnly.IsPresent+[int]$AnimationOnly.IsPresent) -gt 1){throw 'STAGE_SELECT_ONE_FIXTURE'}
$fixture='All';$fixtureSlug='all'
if($WorkerOnly){$fixture='Worker';$fixtureSlug='worker'}
if($ReaderOnly){$fixture='Reader';$fixtureSlug='reader'}
if($NativePreflightOnly){$fixture='NativePreflight';$fixtureSlug='native-preflight'}
if($PickerOnly){$fixture='Picker';$fixtureSlug='picker'}
if($ActorOnly){$fixture='Actor';$fixtureSlug='actor'}
if($AnimationOnly){$fixture='Animation';$fixtureSlug='animation'}
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
. (Join-Path $workspace 'tools/compat_20261111/Get-Db67StageSources.ps1')
$baselinePath=Join-Path $workspace 'build/reports/diagnostic-bridge-artifact-DCB92AA9489D-20261111.json'
$baselineHash='01F3118EF262FE65849826D61B0010EF346B36B14543B80331A8ADF6F326EA5F'
if((Get-FileHash -LiteralPath $baselinePath -Algorithm SHA256).Hash -cne $baselineHash){throw 'STAGE_BASELINE_RECEIPT_CHANGED'}
$baseline=Get-Content -LiteralPath $baselinePath -Raw | ConvertFrom-Json
$sources=@(Get-Db67StageSources -Workspace $workspace -Fixture $fixture)
$proof=[Collections.Generic.List[object]]::new()
foreach($source in $sources){
 $relative=[IO.Path]::GetRelativePath($workspace,$source.Path)
 if($relative -like 'native\db67_*' -or $relative -eq 'native\compat_db67_profile.h' -or $relative -like 'tools\*'){continue}
 $old=@($baseline.SourcesAfter | Where-Object {$_.File -ieq $relative})
 if($old.Count -ne 1){throw ('STAGE_UNKNOWN_SHARED_SOURCE '+$relative)}
 $normalizedHash=$source.Hash
 if($relative -ieq 'native\diagnostic_bridge_transport.inc'){
  $literal='#define DB_CORE_BUILD "542F-diagnostic-v1-20261028"';$wrapped="#ifndef DB_CORE_BUILD`n"+$literal+"`n#endif"
  $text=[IO.File]::ReadAllText($source.Path)
  if([regex]::Matches($text,[regex]::Escape($wrapped)).Count -ne 1){throw 'STAGE_TRANSPORT_TAG_SHAPE'}
  $normalizedHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($text.Replace($wrapped,$literal))))
 }
 if($normalizedHash -cne $old[0].Hash){throw ('STAGE_SHARED_SOURCE_CHANGED '+$relative)}
 $proof.Add([pscustomobject]@{Path=$source.Path;ActualHash=$source.Hash;BaselineHash=$old[0].Hash;NormalizedHash=$normalizedHash})
}
if((Get-FileHash -LiteralPath (Join-Path $workspace 'native/compat_db67_profile.h')).Hash -cne '2D133FE52DA254F11DFDC351A938B5E52B27D0115B2D72A56F77DF9E8D6D715B'){throw 'STAGE_DB67_PROFILE_CHANGED'}
$attempt=Join-Path $workspace ('build/db67-stage-20261112/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
[void][IO.Directory]::CreateDirectory($attempt)
$compiler=Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$envNames=@('ZIG_GLOBAL_CACHE_DIR','ZIG_LOCAL_CACHE_DIR','TEMP','TMP');$prior=@{}
foreach($name in $envNames){$prior[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try {
 $cache=Join-Path $workspace 'build/db67-stage-cache'
 foreach($folder in @('global','local','temp')){[void][IO.Directory]::CreateDirectory((Join-Path $cache $folder))}
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $cache 'global';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
 $env:TEMP=Join-Path $cache 'temp';$env:TMP=$env:TEMP
 $common=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function')
 $results=@()
 $checks=@('db67_menu_extras','db67_credits_content','db67_tester_reader','db67_tester_dispatch','db67_mode','db67_input_readiness','db67_native_preflight','db67_propagation_metadata','db67_animation_contract_growth','db67_stage_picker_point','db67_stage_reader','db67_stage_actor','db67_stage_worker')
 if($WorkerOnly){$checks=@('db67_stage_worker')}
 if($ReaderOnly){$checks=@('db67_stage_reader')}
 if($NativePreflightOnly){$checks=@('db67_native_preflight')}
 if($PickerOnly){$checks=@('db67_stage_picker_point')}
 if($ActorOnly){$checks=@('db67_stage_actor')}
 if($AnimationOnly){$checks=@('db67_animation_contract_growth')}
 foreach($check in $checks){
  $binary=Join-Path $attempt ($check+'_selftest.exe');$source=Join-Path $workspace ('native/'+$check+'_selftest.c')
  $output=@(& $compiler @common '-o' $binary $source '-lkernel32' '-ladvapi32' '-luser32' 2>&1)
  $code=$LASTEXITCODE;$text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
  [IO.File]::WriteAllText((Join-Path $attempt ($check+'-compiler.txt')),('ExitCode='+$code+[Environment]::NewLine+$text+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
  if($code -ne 0){throw ('STAGE_FIXTURE_BUILD_FAILED '+$check+' exit='+$code+' '+$text)}
  $output=@(& $binary 2>&1);$code=$LASTEXITCODE;$text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
  $log=Join-Path $attempt ($check+'-selftest.txt');[IO.File]::WriteAllText($log,$text+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
  if($code -ne 0 -or $text -notmatch ('^PASS '+[regex]::Escape($check)+' checks=\d+.*game_calls=0')){throw ('STAGE_FIXTURE_FAILED '+$check+' exit='+$code+' log='+$log+' '+$text)}
  $results+=[pscustomobject]@{Name=$check;ExitCode=$code;Log=$log;Hash=(Get-FileHash -LiteralPath $log).Hash;Output=$text}
 }
 if($fixture -ne 'All'){
  $after=@(Get-Db67StageSources -Workspace $workspace -Fixture $fixture)
  if(($sources | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress)){throw 'STAGE_SOURCE_CHANGED_DURING_BUILD'}
  $receipt=[ordered]@{Kind='EU5DB67StageFixture';Fixture=$fixture;Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o');Werror=$true
   Sources=$sources;Tests=$results;SharedSourceProof=$proof;BaselineReceiptHash=$baselineHash
   CompilerHash=(Get-FileHash -LiteralPath $compiler).Hash;GameStarted=$false;Installed=$false;RuntimeConfirmed=$false;CoreBuilt=$false}
  $receiptPath=Join-Path $attempt ($fixtureSlug+'-receipt.json')
  [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 8)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
  Copy-Item -LiteralPath $receiptPath -Destination (Join-Path $workspace ('build/reports/db67-stage-'+$fixtureSlug+'-build-20261111.json'))
  [pscustomobject]@{Result='DB67_STAGE_FIXTURE_PASS';Fixture=$fixture;Receipt=$receiptPath;Tests=$results.Output} | ConvertTo-Json -Depth 4
  return
 }
 # Audit the compiler's optimized definitions, then link precisely that IR.
 # -shared and libraries belong to linking; C flags stay in the emit step.
 $core=Join-Path $attempt 'EU5AccessCoreDB67Stage.dll'
 $ir=Join-Path $attempt 'EU5AccessCoreDB67Stage.ll'
 $output=@(& $compiler @common '-S' '-emit-llvm' '-o' $ir (Join-Path $workspace 'native/db67_stage_core.c') 2>&1)
 $code=$LASTEXITCODE;$text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
 [IO.File]::WriteAllText((Join-Path $attempt 'core-ir-compiler.txt'),('ExitCode='+$code+[Environment]::NewLine+$text+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
 if($code -ne 0){throw ('STAGE_CORE_IR_BUILD_FAILED exit='+$code+' '+$text)}
 $irText=[IO.File]::ReadAllText($ir);$irHash=(Get-FileHash -LiteralPath $ir -Algorithm SHA256).Hash
 $definitionLines=[regex]::Matches($irText,'(?m)^define\b')
 $definitions=[regex]::Matches($irText,'(?m)^define\b[^\r\n@]*@(?:"([^"\r\n]+)"|([A-Za-z_$][A-Za-z0-9_.$-]*))\s*\(')
 if(!$definitionLines.Count -or $definitionLines.Count -ne $definitions.Count){throw 'STAGE_IR_DEFINITION_PARSE_REFUSED'}
 $defined=@($definitions | ForEach-Object {if($_.Groups[1].Success){$_.Groups[1].Value}else{$_.Groups[2].Value}} | Sort-Object)
 if(@($defined | Sort-Object -Unique).Count -ne $defined.Count){throw 'STAGE_IR_DUPLICATE_DEFINITION'}
 $required=@('EU5AccessAutoRun','s67_actor_message_proc','s67_input_thread')
 foreach($name in $required){if(@($defined | Where-Object {$_ -ceq $name}).Count -ne 1){throw ('STAGE_IR_CANARY_MISSING '+$name)}}
 $forbidden=@('keyboard_proc','input_thread','post_activation','activation_message_proc','request_menu_activation',
  'request_credits_back','si_capture_safety_on_hwnd','dm_step','st_step','mp_step','tta_step','ng_step','nr_step','ld_step','ca_step','lg_step','sp_step','am_step')
 foreach($name in $forbidden){if(@($defined | Where-Object {$_ -ceq $name -or $_.StartsWith($name+'.',[StringComparison]::Ordinal)}).Count){throw ('STAGE_OLD_RECEIVER_RETAINED '+$name)}}
 $irAuditPath=Join-Path $attempt 'optimized-ir-receiver-audit.json'
 $irAudit=[ordered]@{Kind='EU5DB67OptimizedIRReceiverAudit';Schema=1;IRPath=$ir;IRHash=$irHash
  DefinitionCount=$defined.Count;DefinedSymbols=$defined;RequiredSymbols=$required;RequiredSymbolsPresent=$true
  ForbiddenDispatchSymbols=$forbidden;OldDispatchDefinitionsAbsent=$true
  Scope='Optimized compiler IR definitions; the exact audited IR is the linker input'
  Limitation='Named definitions only. Inlining is not excluded; this is not a complete call-graph or native-ABI proof. No claim about a COFF symbol table.'}
 [IO.File]::WriteAllText($irAuditPath,($irAudit | ConvertTo-Json -Depth 5)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 $linkArgs=@('cc','-target','x86_64-windows-gnu','-O2','-Werror','-shared','-Wl,--gc-sections')
 $output=@(& $compiler @linkArgs '-o' $core $ir '-lkernel32' '-ladvapi32' '-luser32' 2>&1)
 $code=$LASTEXITCODE;$text=($output | ForEach-Object {"$_"}) -join [Environment]::NewLine
 [IO.File]::WriteAllText((Join-Path $attempt 'core-compiler.txt'),('ExitCode='+$code+[Environment]::NewLine+$text+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
 if($code -ne 0){throw ('STAGE_CORE_IR_LINK_FAILED exit='+$code+' '+$text)}
 if((Get-FileHash -LiteralPath $ir -Algorithm SHA256).Hash -cne $irHash){throw 'STAGE_IR_CHANGED_DURING_LINK'}
 $after=@(Get-Db67StageSources -Workspace $workspace -Fixture $fixture)
 if(($sources | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress)){throw 'STAGE_SOURCE_CHANGED_DURING_BUILD'}
 $candidate=Join-Path $workspace 'build/EU5AccessCoreDB67Stage.dll';Copy-Item -LiteralPath $core -Destination $candidate
 $receipt=[ordered]@{
  Kind='EU5DB67LimitedStageCoreBuild';Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o')
  CorePath=$candidate;CoreHash=(Get-FileHash -LiteralPath $candidate).Hash;CoreBuild='DB67-stage-tester-v2-20261112'
  ExpectedExeHash='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
  Werror=$true;Sources=$sources;Tests=$results;SharedSourceProof=$proof;BaselineReceiptHash=$baselineHash
  LinkedIR=$ir;LinkedIRHash=$irHash;LinkedExactAuditedIR=$true
  OptimizedIRAudit=$irAuditPath;OptimizedIRAuditHash=(Get-FileHash -LiteralPath $irAuditPath).Hash
  RequiredIRSymbols=$required;ForbiddenDispatchSymbols=$forbidden;OldDispatchDefinitionsAbsent=$true
  SymbolAuditLimitation=$irAudit.Limitation
  CompilerHash=(Get-FileHash -LiteralPath $compiler).Hash;Scope='hardware tester, full Credits document/open/back, owned public tooltip, menu supplements including private GUI account speech, public version/checksum copy, MCP; other native menu actions remain disabled'
  GameStarted=$false;Installed=$false;RuntimeConfirmed=$false;NvdaConfirmed=$false
 }
 $receiptPath=Join-Path $attempt 'receipt.json';[IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json -Depth 8)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
 Copy-Item -LiteralPath $receiptPath -Destination (Join-Path $workspace 'build/reports/db67-stage-build-20261112.json')
 [pscustomobject]@{Result='DB67_LIMITED_STAGE_BUILD_PASS';Core=$candidate;CoreHash=$receipt.CoreHash;Receipt=$receiptPath;Tests=$results.Output} | ConvertTo-Json -Depth 4
} finally {foreach($name in $envNames){[Environment]::SetEnvironmentVariable($name,$prior[$name],'Process')}}
