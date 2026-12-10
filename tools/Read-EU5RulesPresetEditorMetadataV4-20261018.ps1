# Reuse the complete exact-session/EXE/manifest4/loaded-Core pre/post guards.
# The shared reader allows only versions3/4, checks the distinct V4 binary,
# and refuses to overwrite the distinct report-v4. No launch or game writes.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Read-EU5RulesPresetEditorMetadataV3-20261018.ps1') -MetadataVersion 4
