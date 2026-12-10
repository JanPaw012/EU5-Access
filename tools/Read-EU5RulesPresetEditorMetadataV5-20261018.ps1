# Full existing session/EXE/manifest4/loaded-Core pre/post guards, distinctV5
# binary/CLI/report and refusal to overwrite. No launch or target writes.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetEditorMetadataV3-20261018.ps1') -MetadataVersion 5
