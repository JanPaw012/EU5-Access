# Requires a NEW one-use terminal approval for this exact installation and
# ONE start. No prefix_rule/permanent allow. Starter49 owns a fresh marker.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
if((Test-Path -LiteralPath (Join-Path $projectDirectory 'build\tooltip-sync-scope-trial-20261020-49.used')) -or
   (Test-Path -LiteralPath (Join-Path $projectDirectory 'build\reports\tooltip-sync-scope-start-20261020-49.json'))){
    throw 'ONE_USE_TRIAL_49_ALREADY_USED'
}
$artifact=Join-Path $projectDirectory 'build\reports\lobby-stabilization-artifact-94AD2D442E31-20261020.json'
if((Get-FileHash -LiteralPath $artifact -Algorithm SHA256).Hash -cne '0FE963C55E965518EB3CA514B0E5D12B4542EBDAA3861C99AD5BFF31F62308C9'){throw 'TRIAL49_ARTIFACT_METADATA_CHANGED'}
$installer=Join-Path $PSScriptRoot 'Install-EU5TooltipSyncScope-20261020.ps1'
$starter=Join-Path $PSScriptRoot 'Start-EU5TooltipSyncScopeTrial-20261020-49.ps1'
if((Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash -cne '2C41234D0855D3DBEB30BAC43CBCC1F1DCC743B69B235855A67C4BD11E19BFF5' -or
   (Get-FileHash -LiteralPath $starter -Algorithm SHA256).Hash -cne 'FDCE2B07C1A650D72E2431F94B515DC1F8407D6EF9451DE6DCF9BB4D12C55228'){throw 'TRIAL49_SCRIPT_CHANGED'}
if(Get-Process eu5 -ErrorAction SilentlyContinue){throw 'TRIAL49_CLOSE_EU5_NORMALLY_BEFORE_INSTALL'}
& $installer
& $starter
