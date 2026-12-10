# Compile only the PDB-free Start45 active-preset/editor metadata helper. No run, start/install.
# Record the actual local quoted-include closure and binary hash for review.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_preset_active_metadata_probe_v45_20261019.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesPresetActiveMetadataProbeV45-20261019.exe'
$metadata=$binary+'.build.json'
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'RPA45_SOURCE_OUTSIDE_WORKSPACE'}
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
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $binary $probeSource -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'RPA45_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'RPA45_SOURCE_CHANGED_DURING_BUILD'}
    }
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    [ordered]@{
        Kind='RulesPresetActiveMetadataV45';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedCoreHash='91C925237B4D63D908F0D44C0CD78B7693A6166D8084EC2A7C7503BA47D9FE25'
        ProbeSource='native\rules_preset_active_metadata_probe_v45_20261019.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
        BuilderSha256=$builderHash;Sources=$sources;Run=$false;PdbRequired=$false;NativeCalls=0
        ExpectedProcessId=45604;ExpectedCreation=[int64]134368441771887268
        ExpectedExeBase=[int64]140700125233152;ExpectedExeSize=144310272
        ExpectedCoreBase=[int64]140714561568768;ExpectedCoreSize=8478720
    } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $metadata -Encoding utf8
    'RPA45_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_OK; no run or install'
    'RPA45_BUILD_METADATA '+$metadata
} finally {Pop-Location}
