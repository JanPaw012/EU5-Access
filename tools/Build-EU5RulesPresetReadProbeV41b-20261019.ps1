# Compile only the PDB-free Start41 preset-source helper. No run, start/install.
# Record the actual local quoted-include closure and binary hash for review.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_preset_read_probe_v41b_20261019.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesPresetReadProbeV41b-20261019.exe'
$metadata=$binary+'.build.json'
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'RP41B_SOURCE_OUTSIDE_WORKSPACE'}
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
    if($LASTEXITCODE -ne 0){throw 'RP41B_RULES_PRESET_READ_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'RP41B_SOURCE_CHANGED_DURING_BUILD'}
    }
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    [ordered]@{
        Kind='RulesPresetReadV41b';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedCoreHash='E1361F223F820681FBE09382FAFB1CBE038F0B09A1FB023D21A8EC500C7DB833'
        ProbeSource='native\rules_preset_read_probe_v41b_20261019.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
        BuilderSha256=$builderHash;Sources=$sources;Run=$false;PdbRequired=$false;NativeCalls=0
    } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $metadata -Encoding utf8
    'RP41B_RULES_PRESET_READ_PROBE_BUILD_OK; no run or install'
    'RP41B_BUILD_METADATA '+$metadata
} finally {Pop-Location}

