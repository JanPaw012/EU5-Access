param([switch]$Candidate)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    $binary=if($Candidate){'build\EU5AccessPublicCaptionCandidateProbe.exe'}else{'build\EU5AccessPublicCaptionProbe.exe'}
    $report=if($Candidate){'build\reports\public-caption-candidate-probe-build-20261024.json'}else{'build\reports\public-caption-probe-build-20261024.json'}
    if(Test-Path -LiteralPath $report){throw 'PROBE_RECEIPT_ALREADY_EXISTS'}
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $binary 'native\public_button_caption_probe.c' -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'PUBLIC_CAPTION_PROBE_BUILD_FAILED'}
    $hashes=@{}
    Get-ChildItem -LiteralPath 'native' -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | ForEach-Object {$hashes[$_.Name]=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
    @{BinarySha256=(Get-FileHash $binary).Hash; Sources=$hashes; ReadOnly=$true; Candidate=[bool]$Candidate} | ConvertTo-Json -Depth 4 | Set-Content $report -Encoding utf8
    'PUBLIC_CAPTION_PROBE_BUILD_OK; no run or install'
} finally {Pop-Location}
