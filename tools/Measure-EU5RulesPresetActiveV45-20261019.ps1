# Compile the reviewed active-source/adapter/surface RPM-only helper, then
# measure the same pinned session once. No activation/tooltip-log reread,
# game start, input, native call, install, or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5RulesPresetActiveMetadataProbeV45-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetActiveMetadataV45-20261019.ps1')
