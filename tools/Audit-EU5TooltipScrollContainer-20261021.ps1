# Verify existing evidence only. No compiler, tests, process read or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$artifact=Join-Path $root 'build\reports\lobby-stabilization-artifact-542F33BEA950-20261020.json'
$expected='FA40A47F9C8DFBBD5B238DB8160B9FE00F5541B800AE60053A4F60D7B64C5E48'
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function LocalPath([string]$path) {
 $full=[IO.Path]::GetFullPath($path)
 if(-not $full.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'AUDIT_PATH_OUTSIDE_PROJECT'}
 $full
}
if((Hash $artifact) -cne $expected){throw 'AUDIT_ARTIFACT_CHANGED'}
$a=Get-Content -LiteralPath $artifact -Raw | ConvertFrom-Json
if($a.CoreHash -cne '542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B' -or
   -not $a.CoreBuildWerror -or $a.Checks.Count -ne 18){throw 'AUDIT_ARTIFACT_INVALID'}
if((Hash (LocalPath $a.Archive)) -cne $a.CoreHash -or
   (Hash (Join-Path $root 'build\EU5AccessCore.dll')) -cne $a.CoreHash){throw 'AUDIT_CORE_CHANGED'}
foreach($entry in $a.SourceHashesAfter) {
 if((Hash (LocalPath (Join-Path $root $entry.File))) -cne $entry.Hash){throw ('AUDIT_SOURCE_CHANGED '+$entry.File)}
}
$receipts=@(Get-ChildItem -LiteralPath (LocalPath $a.RunDirectory) -Filter '*.checkpoint.json' -File)
if($receipts.Count -ne 38){throw 'AUDIT_CHECKPOINT_COUNT'}
foreach($receipt in $receipts) {
 $c=Get-Content -LiteralPath $receipt.FullName -Raw | ConvertFrom-Json
 if($c.Schema -ne 1 -or $c.ExitCode -ne 0 -or $c.BuilderHash -cne $a.BuilderHash -or
    $c.CompilerHash -cne $a.CompilerHash){throw 'AUDIT_CHECKPOINT_IDENTITY'}
 if(($c.InputsBefore | ConvertTo-Json -Depth 4 -Compress) -cne
    ($c.InputsAfter | ConvertTo-Json -Depth 4 -Compress)){throw 'AUDIT_CHECKPOINT_INPUT_DRIFT'}
 foreach($entry in $c.InputsAfter) {
  if((Hash (LocalPath (Join-Path $root $entry.File))) -cne $entry.Hash){throw ('AUDIT_CHECKPOINT_SOURCE '+$entry.File)}
 }
 if($c.BinaryFile -and (Hash (LocalPath (Join-Path $a.RunDirectory $c.BinaryFile))) -cne $c.BinaryHash){throw 'AUDIT_CHECKPOINT_BINARY'}
 if((Hash (LocalPath (Join-Path $a.RunDirectory $c.LogFile))) -cne $c.LogHash){throw 'AUDIT_CHECKPOINT_LOG'}
}
foreach($r in $a.Reports) {
 if($r.ExitCode -ne 0 -or (Hash (LocalPath $r.Path)) -cne $r.Hash -or
    (Hash (LocalPath $r.Binary)) -cne $r.BinaryHash){throw 'AUDIT_REPORT'}
}
if((Hash (LocalPath $a.ScriptCheck.Path)) -cne $a.ScriptCheck.Hash){throw 'AUDIT_SCHEMA_REPORT'}
if((Hash $artifact) -cne $expected){throw 'AUDIT_ARTIFACT_CHANGED'}
$auxPath=Join-Path $root 'build\reports\tooltip-strided-rds-selftest-20261021-01.json'
$auxExpected='1DC30B9AB7764BF9A015821F09993A31D228D354E4ECCE8A03A0A8107BC8B1B8'
if((Hash $auxPath) -cne $auxExpected){throw 'AUDIT_AUXILIARY_RECEIPT_CHANGED'}
$aux=Get-Content -LiteralPath $auxPath -Raw | ConvertFrom-Json
if($aux.Result -cne 'PASS' -or $aux.CompilerHash -cne $a.CompilerHash -or $aux.Inputs.Count -ne 2 -or
   $aux.GameRead -or $aux.GameStart -or $aux.NativeCalls){throw 'AUDIT_AUXILIARY_INVALID'}
foreach($entry in $aux.Inputs){
 if($entry.File -cnotin @('native\read_dependency_scope.inc','native\read_dependency_scope_selftest.c')){throw 'AUDIT_AUXILIARY_SOURCE_NOT_ALLOWED'}
 $pin=@($a.SourceHashesAfter | Where-Object {$_.File -ceq $entry.File})
 if($pin.Count -ne 1 -or $pin[0].Hash -cne $entry.Hash -or
    (Hash (LocalPath (Join-Path $root $entry.File))) -cne $entry.Hash){throw 'AUDIT_AUXILIARY_SOURCE_DRIFT'}
}
$auxLog=Join-Path $root 'build\reports\tooltip-strided-rds-selftest-20261021-01.txt'
$auxBinary=Join-Path $root 'build\tooltip-strided-rds-selftest-20261021-01.exe'
if((Hash $auxLog) -cne $aux.LogHash -or (Hash $auxBinary) -cne $aux.BinaryHash -or
   ([IO.File]::ReadAllText($auxLog).Trim()) -cne 'READ_DEPENDENCY_SCOPE_SELFTEST 416 PASS' -or
   (Hash $auxPath) -cne $auxExpected){throw 'AUDIT_AUXILIARY_EVIDENCE_CHANGED'}
$out=Join-Path $root 'build\reports\tooltip-scroll-container-audit-542F33BEA950-20261020.json'
$report=[ordered]@{Kind='TooltipRulesAdmissionArtifactAudit';CompletedUtc=[DateTime]::UtcNow.ToString('o')
 Artifact=$artifact;ArtifactHash=$expected;CoreHash=$a.CoreHash;SourceHashes=$a.SourceHashesAfter.Count
 Checkpoints=$receipts.Count;Result='PASS';GameRead=$false;GameStart=$false;Installation=$false}
$report['AuxiliaryChecks']=416
$report['AuxiliaryReceipt']=$auxPath
$report['AuxiliaryReceiptHash']=$auxExpected
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($report | ConvertTo-Json))
$stream=[IO.File]::Open($out,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
'ARTIFACT_AUDIT_PASS sources='+$report.SourceHashes+' checkpoints='+$report.Checkpoints+' report='+$out
