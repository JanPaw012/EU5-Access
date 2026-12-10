# Compile the new PDB-free Diplomacy member V45b helper only. No run, game access or installation.
# Publish immutable new outputs from a fresh own staging directory.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\country_diplomacy_member_probe_v45b_20261019.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessCountryDiplomacyMemberProbeV45b-20261019.exe'
$metadata=$binary+'.build.json'
if((Test-Path -LiteralPath $binary) -or (Test-Path -LiteralPath $metadata)){throw 'CDS45B_OUTPUT_ALREADY_EXISTS'}
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'CDS45B_SOURCE_OUTSIDE_WORKSPACE'}
    if($sourceHashes.ContainsKey($full)){return}
    $sourceHashes[$full]=(Get-FileHash -LiteralPath $full -Algorithm SHA256).Hash
    $body=Get-Content -LiteralPath $full -Raw
    foreach($include in [regex]::Matches($body,'(?m)^\s*#include\s+"([^"]+)"')) {
        AddSource (Join-Path (Split-Path -Parent $full) $include.Groups[1].Value)
    }
}
AddSource $probeSource
$builderHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$stagingDirectory=Join-Path $projectDirectory ('build\country-diplomacy-member-v45b-build-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stagingDirectory -ErrorAction Stop | Out-Null
$stagedBinary=Join-Path $stagingDirectory 'probe.exe'
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $stagedBinary $probeSource -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'CDS45B_COUNTRY_DIPLOMACY_MEMBER_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'CDS45B_SOURCE_CHANGED_DURING_BUILD'}
    }
    if((Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $builderHash){throw 'CDS45B_BUILDER_CHANGED_DURING_BUILD'}
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    $binaryHash=(Get-FileHash -LiteralPath $stagedBinary -Algorithm SHA256).Hash
    # File.Copy(overwrite:false) is the actual no-clobber gate, independent
    # of the early existence check or the duration of the compiler.
    [IO.File]::Copy($stagedBinary,$binary,$false)
    if((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $binaryHash){throw 'CDS45B_PUBLISHED_BINARY_MISMATCH'}
    $build=[ordered]@{
        Kind='CountryDiplomacyMemberV45b';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedExeVersion='1.0'
        ExpectedCoreHash='91C925237B4D63D908F0D44C0CD78B7693A6166D8084EC2A7C7503BA47D9FE25'
        ProbeSource='native\country_diplomacy_member_probe_v45b_20261019.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=$binaryHash;BuilderSha256=$builderHash;Sources=$sources
        Run=$false;PdbRequired=$false;NativeCalls=0
        ExpectedProcessId=45604;ExpectedCreation=[int64]134368441771887268
        ExpectedExeBase=[int64]140700125233152;ExpectedExeSize=144310272
        ExpectedCoreBase=[int64]140714561568768;ExpectedCoreSize=8478720
    }
    $metadataBytes=[Text.UTF8Encoding]::new($false).GetBytes(($build | ConvertTo-Json -Depth 6))
    $metadataStream=[IO.File]::Open($metadata,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {$metadataStream.Write($metadataBytes,0,$metadataBytes.Length)} finally {$metadataStream.Dispose()}
    'CDS45B_COUNTRY_DIPLOMACY_MEMBER_PROBE_BUILD_OK; no run or install'
    'CDS45B_BUILD_METADATA '+$metadata
} finally {Pop-Location}
