# Compile the reviewed V45c helper, then measure the pinned open preset once.
# No own-log reread, game start, input, native call, installation or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5RulesPresetActiveMetadataProbeV45c-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetActiveMetadataV45c-20261019.ps1')
