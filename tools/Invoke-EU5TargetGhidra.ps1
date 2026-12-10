param([string]$ReportName = 'tool-dialog-ghidra-20261001.txt',
      [string]$ReportDirectory = '',
      [string[]]$Targets = @('30FF9E0:33:ToolDialogCancel','311AB70:33:OkCloseCallback','30DAF70:449:CloseGuiWindow','3106740:60:ToolDialogButtonOnClick'))
$ErrorActionPreference = 'Stop'
$taskDirectory = Split-Path -Parent $PSScriptRoot
$ghidraDirectory = Join-Path $taskDirectory 'build/tools/ghidra_12.1.4_PUBLIC'
$jdkDirectory = Join-Path $taskDirectory 'build/tools/jdk-21.0.12.1+1'
$scratchDirectory = Join-Path $env:TEMP 'eu5-ghidra-static'
$reportRoot = if ($ReportDirectory) { [IO.Path]::GetFullPath($ReportDirectory) } else { Join-Path $taskDirectory 'build/reports' }
if (-not (Test-Path -LiteralPath $reportRoot -PathType Container)) { New-Item -ItemType Directory -Path $reportRoot -ErrorAction Stop | Out-Null }
$reportPath = Join-Path $reportRoot $ReportName
$classDirectory = Join-Path $taskDirectory 'build/ghidra-classes'
$installedExe = 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
if ((Get-FileHash -LiteralPath $installedExe -Algorithm SHA256).Hash -ne 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF') { throw 'UNSUPPORTED_EXE' }
# Reuse the existing TEMP project. No game bytes are imported into this workspace.
if (-not (Test-Path -LiteralPath (Join-Path $scratchDirectory 'EU5Static.gpr'))) { throw 'GHIDRA_TEMP_PROJECT_MISSING' }
New-Item -ItemType Directory -Path $classDirectory -Force | Out-Null
$env:CLASSPATH = ($classDirectory + ';' + ((Get-ChildItem -LiteralPath (Join-Path $ghidraDirectory 'Ghidra') -Recurse -Filter '*.jar').FullName -join ';'))
$env:APPDATA = Join-Path $taskDirectory 'build/tools/ghidra-user/roaming'
$env:LOCALAPPDATA = Join-Path $taskDirectory 'build/tools/ghidra-user/local'
& (Join-Path $jdkDirectory 'bin/javac.exe') -proc:none -d $classDirectory (Join-Path $PSScriptRoot 'Eu5TargetDecompiler.java')
if ($LASTEXITCODE -ne 0) { throw 'GHIDRA_JAVA_COMPILE_FAILED' }
& (Join-Path $jdkDirectory 'bin/java.exe') '-Xmx2G' '-Djava.system.class.loader=ghidra.GhidraClassLoader' '-Djava.awt.headless=true' Eu5TargetDecompiler $ghidraDirectory $scratchDirectory EU5Static $reportPath @Targets
if ($LASTEXITCODE -ne 0) { throw 'GHIDRA_DECOMPILE_FAILED' }
Write-Output ('GHIDRA_REPORT=' + $reportPath)
