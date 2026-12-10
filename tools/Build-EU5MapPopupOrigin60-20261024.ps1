# Compile one pinned read-only session60 diagnostic; no run/install/game start.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$taskRoot=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$taskArtifact=Join-Path $taskRoot 'build\reports\lobby-stabilization-artifact-542F33BEA950-20261020.json'
$taskArtifactHash='FA40A47F9C8DFBBD5B238DB8160B9FE00F5541B800AE60053A4F60D7B64C5E48'
$taskSource=Join-Path $taskRoot 'native\map_popup_origin60_probe_20261024.c'
$taskSourceHash='AA09C202907B849BDA3665C4F55C6DCF49996CBFE3905BBBA1295AF7AF8AB1EA'
$taskBinary=Join-Path $taskRoot 'build\EU5AccessMapPopupOrigin60Probe-20261024.exe'
$taskLog=Join-Path $taskRoot 'build\reports\map-popup-origin60-compile-20261024.txt'
$taskReceipt=Join-Path $taskRoot 'build\reports\map-popup-origin60-build-20261024.json'
$taskCompiler=Join-Path $taskRoot 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$taskCompilerHash='1DDF230367E07738C4A769EAE66C1DB7469E37BD520E81C86356453D0DB2B9FD'
function TaskHash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
if((TaskHash $taskArtifact) -cne $taskArtifactHash){throw 'MPO60_BUILD_ARTIFACT_DRIFT'}
$taskRelease=Get-Content -LiteralPath $taskArtifact -Raw | ConvertFrom-Json
if($taskRelease.CoreHash -cne '542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B' -or
   -not $taskRelease.CoreBuildWerror -or $taskRelease.CompilerHash -cne $taskCompilerHash){throw 'MPO60_BUILD_RELEASE_INVALID'}
$taskSelfHash=TaskHash $PSCommandPath
function AssertTaskInputs {
 if((TaskHash $taskArtifact) -cne $taskArtifactHash -or (TaskHash $taskSource) -cne $taskSourceHash -or
    (TaskHash $taskCompiler) -cne $taskCompilerHash -or (TaskHash $PSCommandPath) -cne $taskSelfHash){throw 'MPO60_BUILD_INPUT_DRIFT'}
 foreach($entry in $taskRelease.SourceHashesAfter){
  $full=[IO.Path]::GetFullPath((Join-Path $taskRoot $entry.File))
  if(-not $full.StartsWith($taskRoot+'\',[StringComparison]::OrdinalIgnoreCase) -or
     (TaskHash $full) -cne $entry.Hash){throw ('MPO60_BUILD_RELEASE_SOURCE_DRIFT '+$entry.File)}
 }
}
AssertTaskInputs
foreach($path in @($taskBinary,$taskLog,$taskReceipt)){if(Test-Path -LiteralPath $path){throw 'MPO60_BUILD_OUTPUT_EXISTS'}}
Push-Location $taskRoot
try {
 $taskOutput=@(& $taskCompiler cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $taskBinary $taskSource -lkernel32 -ladvapi32 -luser32 2>&1)
 $taskExit=$LASTEXITCODE
 [IO.File]::WriteAllText($taskLog,($taskOutput -join [Environment]::NewLine),[Text.UTF8Encoding]::new($false))
 $taskOutput | ForEach-Object {Write-Output ([string]$_)}
 if($taskExit -ne 0){throw ('MPO60_BUILD_FAILED '+$taskExit)}
 AssertTaskInputs
 $taskResult=[ordered]@{Schema=1;Result='PASS';CompletedUtc=[DateTime]::UtcNow.ToString('o');
  Artifact=$taskArtifact;ArtifactHash=$taskArtifactHash;Source=$taskSource;SourceHash=$taskSourceHash;
  Builder=$PSCommandPath;BuilderHash=$taskSelfHash;Compiler=$taskCompiler;CompilerHash=$taskCompilerHash;
  Binary=$taskBinary;BinaryHash=(TaskHash $taskBinary);Log=$taskLog;LogHash=(TaskHash $taskLog);
  SourceHashes=$taskRelease.SourceHashesAfter.Count;InputsUnchanged=$true;Werror=$true;
  ProcessRead=$false;NativeCalls=$false;Input=$false;GameStart=$false;Installation=$false}
 $taskBytes=[Text.UTF8Encoding]::new($false).GetBytes(($taskResult | ConvertTo-Json -Depth 4))
 $taskStream=[IO.File]::Open($taskReceipt,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
 try{$taskStream.Write($taskBytes,0,$taskBytes.Length)}finally{$taskStream.Dispose()}
 'MPO60_BUILD_PASS '+$taskReceipt
} finally {Pop-Location}
