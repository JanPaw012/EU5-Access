# Verify existing evidence only. No compiler, tests, process read or installation.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$artifact=Join-Path $root 'build\reports\lobby-stabilization-artifact-1E68A466235B-20261020.json'
$expected='B4BFBF6EFAEE9BDF4CA7E4CC7C84A9271EF5955E5D2E0DF85D9C2D7C4C4FEFB3'
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function LocalPath([string]$path) {
 $full=[IO.Path]::GetFullPath($path)
 if(-not $full.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'AUDIT_PATH_OUTSIDE_PROJECT'}
 $full
}
if((Hash $artifact) -cne $expected){throw 'AUDIT_ARTIFACT_CHANGED'}
$a=Get-Content -LiteralPath $artifact -Raw | ConvertFrom-Json
if($a.CoreHash -cne '1E68A466235BC9A3CD8DB6C001E0BE2B953330D9F9E5C45F8FB02CEE40215A8C' -or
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
$out=Join-Path $root 'build\reports\tooltip-publication-family-audit-1E68A466235B-20261020.json'
$report=[ordered]@{Kind='TooltipRulesAdmissionArtifactAudit';CompletedUtc=[DateTime]::UtcNow.ToString('o')
 Artifact=$artifact;ArtifactHash=$expected;CoreHash=$a.CoreHash;SourceHashes=$a.SourceHashesAfter.Count
 Checkpoints=$receipts.Count;Result='PASS';GameRead=$false;GameStart=$false;Installation=$false}
$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($report | ConvertTo-Json))
$stream=[IO.File]::Open($out,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
'ARTIFACT_AUDIT_PASS sources='+$report.SourceHashes+' checkpoints='+$report.Checkpoints+' report='+$out
