param()
$ErrorActionPreference='Stop'
$workspace=Split-Path -Parent $PSScriptRoot
$receipt=Get-Content -LiteralPath (Join-Path $workspace 'build/reports/db67-stage-build-20261112.json') -Raw | ConvertFrom-Json
if($receipt.CoreHash -cne 'D72F19392A8EBBF0991D41341766212E94244D1BA41637E12F59C2CF9238E111' -or
 (Get-FileHash -LiteralPath $receipt.LinkedIR).Hash -cne $receipt.LinkedIRHash){throw 'OWN_CORE_PROVENANCE'}
$attempt=Join-Path $workspace ('build/core-map-20261112/'+[DateTime]::UtcNow.ToString('HHmmss-fffffff'))
[void][IO.Directory]::CreateDirectory($attempt)
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $workspace 'build/db67-stage-cache/global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $workspace 'build/db67-stage-cache/local'
$env:TEMP=$attempt;$env:TMP=$attempt
$binary=Join-Path $attempt 'core.obj'
& (Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe') cc -target x86_64-windows-gnu -O2 -Werror -c -o $binary $receipt.LinkedIR
if($LASTEXITCODE){throw 'OWN_CORE_MAP_LINK_FAILED'}
$hash=(Get-FileHash -LiteralPath $binary).Hash
$layout=Join-Path $attempt 'layout.exe'
& (Join-Path $workspace 'build/tools/zig-x86_64-windows-0.14.1/zig.exe') cc -target x86_64-windows-gnu -std=c11 -fms-extensions -O2 -Wall -Wextra -Werror -Wno-unused-function -o $layout (Join-Path $workspace 'native/db67_tester_job_layout.c') -lkernel32 -ladvapi32 -luser32
if($LASTEXITCODE){throw 'OWN_LAYOUT_BUILD_FAILED'}
$layoutText=@(& $layout)
if($LASTEXITCODE){throw 'OWN_LAYOUT_READ_FAILED'}
$layoutText | Set-Content -LiteralPath (Join-Path $workspace 'build/reports/tester-job-layout-20261112.json')
[pscustomobject]@{Object=$binary;Hash=$hash;LinkedIRHash=$receipt.LinkedIRHash;GameContacted=$false;Installed=$false}|ConvertTo-Json
$layoutText
