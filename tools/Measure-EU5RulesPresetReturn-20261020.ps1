# Compile the reviewed return V1 helper and perform one bounded read-only measurement.
# No own-log reread, start, native call, input, installation or target write.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-EU5RulesPresetReturnProbe-20261020.ps1')
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetReturnProbe-20261020.ps1')

