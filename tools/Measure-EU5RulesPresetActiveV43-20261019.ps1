# Compile the reviewed bounded read-only helper, then measure the pinned
# already-open preset once and copy own activation evidence. No game launch,
# input, native calls, name/payload read, installation or target writes.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5RulesPresetActiveMetadataProbeV43-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetActiveMetadataV43-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesActivationEvidenceV43-20261019.ps1')
