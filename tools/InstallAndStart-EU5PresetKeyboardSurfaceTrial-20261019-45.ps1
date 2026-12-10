# Run only after ordinary user closure and a NEW one-use terminal approval
# covering installation plus ONE start, without prefix_rule/permanent allow.
# Installer failure terminates here; starter45 owns its fresh CreateNew marker.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Install-EU5PresetKeyboardSurface-20261019.ps1')
& (Join-Path $PSScriptRoot 'Start-EU5PresetKeyboardSurfaceTrial-20261019-45.ps1')
