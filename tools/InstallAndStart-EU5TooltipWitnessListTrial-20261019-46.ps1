# Run only after ordinary user closure and a NEW one-use terminal approval
# covering installation plus ONE start, without prefix_rule/permanent allow.
# Installer failure terminates here; starter46 owns its fresh CreateNew marker.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Install-EU5TooltipWitnessListDiagnostic-20261019.ps1')
& (Join-Path $PSScriptRoot 'Start-EU5TooltipWitnessListTrial-20261019-46.ps1')
