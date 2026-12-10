# Requires a NEW one-use terminal approval for this exact installation and
# ONE start. No prefix_rule/permanent allow. Starter48 owns a fresh marker.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
if((Test-Path -LiteralPath (Join-Path $projectDirectory 'build\lobby-stabilization-trial-20261020-48.used')) -or
   (Test-Path -LiteralPath (Join-Path $projectDirectory 'build\reports\lobby-stabilization-start-20261020-48.json'))){
    throw 'ONE_USE_TRIAL_48_ALREADY_USED'
}
$artifact=Join-Path $projectDirectory 'build\reports\lobby-stabilization-artifact-76DAAF4D79A8-20261020.json'
if((Get-FileHash -LiteralPath $artifact -Algorithm SHA256).Hash -cne '5842265C7303B058A5B6ED0D45DF72528A68748346A25DE70C8B0ED6445988DC'){throw 'TRIAL48_ARTIFACT_METADATA_CHANGED'}
$installer=Join-Path $PSScriptRoot 'Install-EU5LobbyStabilization-20261020.ps1'
$starter=Join-Path $PSScriptRoot 'Start-EU5LobbyStabilizationTrial-20261020-48.ps1'
if((Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash -cne '0FB36D27D2B8CC0376E8BC0F79715AFF0A6D7EA88C13D31B7637749F8B6C6728' -or
   (Get-FileHash -LiteralPath $starter -Algorithm SHA256).Hash -cne '2A68D2751FC79FD8B66EF83C6DFCFB1D60AC784F58E57EF11F70D68C935588A0'){throw 'TRIAL48_SCRIPT_CHANGED'}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'TRIAL48_CLOSE_EU5_NORMALLY_BEFORE_INSTALL'}
& $installer
& $starter
