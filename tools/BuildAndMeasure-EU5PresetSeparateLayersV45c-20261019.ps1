# Reviewed candidate Core/checks, then one bounded read-only V45c helper.
# The installed game remains 91C9. No installation, game start or game input.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5PresetSeparateLayers-20261019.ps1')
& (Join-Path $PSScriptRoot 'Measure-EU5RulesPresetActiveV45c-20261019.ps1')
