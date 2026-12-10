# Compile the reviewed bounded read-only split, then measure the same pinned
# already-open preset once. No activation-log rerun, game launch, input,
# native call, private payload, install, or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5RulesPresetActiveMetadataProbeV43b-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetActiveMetadataV43b-20261019.ps1')
