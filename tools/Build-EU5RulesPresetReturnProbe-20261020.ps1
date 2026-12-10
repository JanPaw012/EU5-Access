# Compile the new PDB-free return V1 helper only. No run, game access or installation.
# Publish immutable new outputs from a fresh own staging directory.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$probeSource=Join-Path $projectDirectory 'native\rules_preset_return_probe_20261020.c'
$binary=Join-Path $projectDirectory 'build\EU5AccessRulesPresetReturnProbe-20261020.exe'
$metadata=$binary+'.build.json'
if((Test-Path -LiteralPath $binary) -or (Test-Path -LiteralPath $metadata)){throw 'RPR20_OUTPUT_ALREADY_EXISTS'}
$sourceRoot=[IO.Path]::GetFullPath($projectDirectory)+[IO.Path]::DirectorySeparatorChar
$sourceHashes=@{}
function AddSource([string]$path) {
    $full=(Resolve-Path -LiteralPath $path).ProviderPath
    if(-not $full.StartsWith($sourceRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'RPR20_SOURCE_OUTSIDE_WORKSPACE'}
    if($sourceHashes.ContainsKey($full)){return}
    $sourceHashes[$full]=(Get-FileHash -LiteralPath $full -Algorithm SHA256).Hash
    $body=Get-Content -LiteralPath $full -Raw
    foreach($include in [regex]::Matches($body,'(?m)^\s*#include\s+"([^"]+)"')) {
        AddSource (Join-Path (Split-Path -Parent $full) $include.Groups[1].Value)
    }
}
AddSource $probeSource
$builderHash=(Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
$stagingDirectory=Join-Path $projectDirectory ('build\rules-preset-return-20261020-build-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stagingDirectory -ErrorAction Stop | Out-Null
$stagedBinary=Join-Path $stagingDirectory 'probe.exe'
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o $stagedBinary $probeSource -lkernel32 -ladvapi32 -luser32
    if($LASTEXITCODE -ne 0){throw 'RPR20_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_FAILED'}
    foreach($path in $sourceHashes.Keys) {
        if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHashes[$path]){throw 'RPR20_SOURCE_CHANGED_DURING_BUILD'}
    }
    if((Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash -ne $builderHash){throw 'RPR20_BUILDER_CHANGED_DURING_BUILD'}
    $sources=@($sourceHashes.GetEnumerator() | Sort-Object Key | ForEach-Object {
        [pscustomobject]@{Path=$_.Key.Substring($sourceRoot.Length);Sha256=$_.Value}
    })
    $binaryHash=(Get-FileHash -LiteralPath $stagedBinary -Algorithm SHA256).Hash
    # File.Copy(overwrite:false) is the actual no-clobber gate, independent
    # of the early existence check or the duration of the compiler.
    [IO.File]::Copy($stagedBinary,$binary,$false)
    if((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $binaryHash){throw 'RPR20_PUBLISHED_BINARY_MISMATCH'}
    $build=[ordered]@{
        Kind='RulesPresetReturnV1';CreatedUtc=[DateTime]::UtcNow.ToString('o')
        ExpectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
        ExpectedExeVersion='1.0'
        ExpectedCoreHash='6C7C72DBEB34585C491C9C7916AE114847579D77C98E40BFC2C41BC48E29278A'
        ProbeSource='native\rules_preset_return_probe_20261020.c'
        ProbeSourceHash=$sourceHashes[(Resolve-Path -LiteralPath $probeSource).ProviderPath]
        BinarySha256=$binaryHash;BuilderSha256=$builderHash;Sources=$sources
        Run=$false;PdbRequired=$false;NativeCalls=0
        ExpectedProcessId=16276;ExpectedCreation=[int64]134369197415506678
        ExpectedExeBase=[int64]140700125233152;ExpectedExeSize=144310272
        ExpectedCoreBase=[int64]140714753589248;ExpectedCoreSize=9732096
    }
    $metadataBytes=[Text.UTF8Encoding]::new($false).GetBytes(($build | ConvertTo-Json -Depth 6))
    $metadataStream=[IO.File]::Open($metadata,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {$metadataStream.Write($metadataBytes,0,$metadataBytes.Length)} finally {$metadataStream.Dispose()}
    'RPR20_RULES_PRESET_ACTIVE_METADATA_PROBE_BUILD_OK; no run or install'
    'RPR20_BUILD_METADATA '+$metadata
} finally {Pop-Location}

