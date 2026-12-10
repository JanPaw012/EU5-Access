# Compile the reviewed Diplomacy source V45 helper, then measure the pinned Diplomacy source once.
# No own-log reread, game start, input, native call, installation or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5CountryDiplomacySourceProbeV45-20261019.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5CountryDiplomacySourceV45-20261019.ps1')
