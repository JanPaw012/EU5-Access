# Compile only the PDB-free Start39 Rules timing helper. No run, start/install.
# Record the actual local quoted-include closure and binary hash for review.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_read_timing_probe_v39_20261018.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesReadTimingProbeV39-20261018.exe'
$metadata=$binary+'.build.json'
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'RR39_SOURCE_OUTSIDE_WORKSPACE'}
    if($sourceHashes.ContainsKey($full)){return}
    $sourceHashes[$full]=(Get-FileHash -LiteralPath $full -Algorithm SHA256).Hash
    $body=Get-Content -LiteralPath $full -Raw
    foreach($include in [regex]::Matches($body,'(?m)^\s*#include\s+"([^"]+)"')) {
        AddSource (Join-Path (Split-Path -Parent $full) $include.Groups[1].Value)
    }
}
AddSource $probeSource
$builderHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $binary $probeSource -lkernel32 -ladvapi32 -luser32 -ldbghelp
    if($LASTEXITCODE -ne 0){throw 'RR39_RULES_READ_TIMING_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'RR39_SOURCE_CHANGED_DURING_BUILD'}
    }
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    [ordered]@{
        Kind='RulesReadTimingV39';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedCoreHash='ECFF4659A123E818AC15B2B9A395FAF7B0EA67C2BC611192F4EA9D8FD2DD678F'
        ProbeSource='native\rules_read_timing_probe_v39_20261018.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
        BuilderSha256=$builderHash;Sources=$sources;Run=$false;PdbRequired=$false;NativeCalls=0
    } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $metadata -Encoding utf8
    'RR39_RULES_READ_TIMING_PROBE_BUILD_OK; no run or install'
    'RR39_BUILD_METADATA '+$metadata
} finally {Pop-Location}
