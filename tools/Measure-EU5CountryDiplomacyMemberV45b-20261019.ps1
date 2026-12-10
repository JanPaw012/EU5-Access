# Compile the reviewed Diplomacy member V45b helper, then measure the pinned Diplomacy source once.
# No own-log reread, game start, input, native call, installation or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5CountryDiplomacyMemberProbeV45b-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5CountryDiplomacyMemberV45b-20261019.ps1')
