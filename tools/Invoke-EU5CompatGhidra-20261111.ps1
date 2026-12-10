# Bounded static analysis of an exact known build. No game launch or install edit.
# Body reports/transient loader data stay in the existing approved TEMP area.
[CmdletBinding(PositionalBinding=$false)]param(
    [Parameter(Mandatory=$true)][string]$TargetsFile,
    [ValidateSet('DB67','5D52')][string]$ExeProfile='DB67'
)
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$exe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expected=@{
    DB67='DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
    '5D52'='5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
}[$ExeProfile]
$scratch=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Temp/eu5-ghidra-static'
$targets=[IO.Path]::GetFullPath($TargetsFile,$workspace)
if(-not $targets.StartsWith($workspace+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'TARGETS_OUTSIDE_WORKSPACE' }
if(-not (Test-Path -LiteralPath $scratch -PathType Container)) { throw 'EXISTING_TEMP_MISSING' }
foreach($path in @($exe,$targets,$scratch)) {
    $item=Get-Item -LiteralPath $path -Force
    while($null -ne $item) {
        if($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'REPARSE_PATH' }
        $parent=[IO.Path]::GetDirectoryName($item.FullName)
        if(-not $parent) { break }
        $item=Get-Item -LiteralPath $parent -Force
    }
}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expected) { throw 'EXE_HASH_MISMATCH' }
$lines=[IO.File]::ReadAllLines($targets)
if($lines.Count -lt 1 -or $lines.Count -gt 32) { throw 'TARGET_COUNT' }
$total=0
foreach($line in $lines) {
    if($line -cnotmatch '^[0-9A-Fa-f]{1,8}:[0-9A-Fa-f]{1,5}:[A-Za-z][A-Za-z0-9_]{0,79}$') { throw 'TARGET_FORMAT' }
    $length=[Convert]::ToInt32(($line -split ':')[1],16)
    if($length -lt 1 -or $length -gt 65536) { throw 'TARGET_LENGTH' }
    $total+=$length
}
if($total -gt 196608) { throw 'TARGET_TOTAL' }
$ghidra=Join-Path $workspace 'build\tools\ghidra_12.1.4_PUBLIC'
$jdk=Join-Path $workspace 'build\tools\jdk-21.0.12.1+1'
$classes=Join-Path $workspace 'build\ghidra-compat-classes'
$javaSource=Join-Path $PSScriptRoot 'Eu5CompatDecompiler.java'
$hashes=@{}
foreach($path in @($PSCommandPath,$javaSource,$targets)) { $hashes[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
$run=Join-Path $scratch ('compat-'+$ExeProfile.ToLowerInvariant()+'-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'-'+[Guid]::NewGuid().ToString('N'))
if(Test-Path -LiteralPath $run) { throw 'RUN_EXISTS' }
New-Item -ItemType Directory -Path $classes -Force | Out-Null
New-Item -ItemType Directory -Path $run | Out-Null
$env:CLASSPATH=$classes+';'+((Get-ChildItem -LiteralPath (Join-Path $ghidra 'Ghidra') -Recurse -Filter '*.jar').FullName -join ';')
$env:APPDATA=Join-Path $workspace 'build\tools\ghidra-user\roaming'
$env:LOCALAPPDATA=Join-Path $workspace 'build\tools\ghidra-user\local'
$env:TEMP=$run
$env:TMP=$run
& (Join-Path $jdk 'bin\javac.exe') -proc:none -d $classes $javaSource
if($LASTEXITCODE -ne 0) { throw 'JAVA_COMPILE_FAILED' }
$report=Join-Path $run 'targets.txt'
& (Join-Path $jdk 'bin\java.exe') '-Xmx6G' ('-Djava.io.tmpdir='+$run) ('-Deu5access.ghidra.scratch='+$scratch) ('-Duser.home='+(Join-Path $workspace 'build\tools\ghidra-user')) '-Djava.system.class.loader=ghidra.GhidraClassLoader' '-Djava.awt.headless=true' Eu5CompatDecompiler $ghidra $exe $targets $report $ExeProfile
if($LASTEXITCODE -ne 0) { throw 'GHIDRA_COMPAT_FAILED' }
foreach($path in $hashes.Keys) { if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -cne $hashes[$path]) { throw 'SOURCE_CHANGED' } }
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expected) { throw 'EXE_CHANGED' }
$receipt=[ordered]@{ exe_sha256=$expected; targets=@($lines); sources=$hashes; report_path=$report; report_sha256=(Get-FileHash -LiteralPath $report -Algorithm SHA256).Hash; autoanalysis=$false; saved_program=$false; game_started=$false; game_calls=0; process_reads=0; bodies_in_workspace=0 }
$receiptPath=Join-Path $workspace ('build\reports\compat-ghidra-'+[IO.Path]::GetFileName($run)+'.json')
[IO.File]::WriteAllText($receiptPath,($receipt|ConvertTo-Json -Depth 5),[Text.UTF8Encoding]::new($false))
'COMPAT_GHIDRA_REPORT='+$report
'COMPAT_GHIDRA_RECEIPT='+$receiptPath
