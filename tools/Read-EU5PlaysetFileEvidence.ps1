# Bounded read-only evidence. Never output names, mod payloads or file contents.
param([string]$ReportPath='')
$ErrorActionPreference='Stop'
$playsetPath=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Paradox Interactive\Europa Universalis V\playsets.json'
$playsetInfo=Get-Item -LiteralPath $playsetPath
if($playsetInfo.Length -gt 1MB) { throw 'PLAYSET_FILE_TOO_LARGE' }
$playsetHash=(Get-FileHash -LiteralPath $playsetPath -Algorithm SHA256).Hash
$playsetText=[IO.File]::ReadAllText($playsetPath)
try { $playsetData=ConvertFrom-Json -InputObject $playsetText -ErrorAction Stop }
catch { throw 'PLAYSET_FILE_JSON_REJECTED' }
if((Get-FileHash -LiteralPath $playsetPath -Algorithm SHA256).Hash -ne $playsetHash) { throw 'PLAYSET_FILE_CHANGED_DURING_READ' }
$playsetItems=@($playsetData.playsets)
if(-not $playsetData.file_version -or $playsetItems.Count -lt 1 -or $playsetItems.Count -gt 128) { throw 'PLAYSET_FILE_SHAPE_REJECTED' }
$playsetEvidence=[Collections.Generic.List[string]]::new()
$playsetEvidence.Add(('PLAYSET_FILE utc={0:o} bytes={1} hash={2} count={3} names_output=0' -f [DateTime]::UtcNow,$playsetInfo.Length,$playsetHash,$playsetItems.Count))
for($playsetIndex=0;$playsetIndex -lt $playsetItems.Count;$playsetIndex++) {
 $playsetItem=$playsetItems[$playsetIndex]
 $playsetActivePresent=$null -ne $playsetItem.PSObject.Properties['isActive']
 if($playsetItem.name -isnot [string] -or -not $playsetItem.name.Length -or
    ($playsetActivePresent -and $playsetItem.isActive -isnot [bool]) -or $playsetItem.isAutomaticallySorted -isnot [bool] -or
    @($playsetItem.orderedListMods).Count -gt 4096 -or @($playsetItem.DLC).Count -gt 4096) { throw 'PLAYSET_RECORD_SHAPE_REJECTED' }
 $playsetEnabled=0; $playsetDlcStateAbsent=0
 foreach($playsetDlc in $playsetItem.DLC) {
  $playsetDlcStatePresent=$null -ne $playsetDlc.PSObject.Properties['isEnabled']
  if($playsetDlc.paradoxAppId -isnot [string] -or ($playsetDlcStatePresent -and $playsetDlc.isEnabled -isnot [bool])) { throw 'PLAYSET_DLC_SHAPE_REJECTED' }
  if(-not $playsetDlcStatePresent) { $playsetDlcStateAbsent++ }
  elseif($playsetDlc.isEnabled) { $playsetEnabled++ }
 }
 # Report omitted fields explicitly; do not invent their logical default.
 $playsetActive=if($playsetActivePresent) { [int]$playsetItem.isActive } else { -1 }
 $playsetEvidence.Add(('PLAYSET_RECORD index={0} active={1} active_present={2} name_present=1 mods={3} dlc={4} dlc_enabled={5} dlc_state_absent={6}' -f $playsetIndex,$playsetActive,[int]$playsetActivePresent,@($playsetItem.orderedListMods).Count,@($playsetItem.DLC).Count,$playsetEnabled,$playsetDlcStateAbsent))
}
if($ReportPath) { $playsetEvidence | Set-Content -LiteralPath $ReportPath -Encoding utf8 }
$playsetEvidence
$playsetText=$null; $playsetData=$null; $playsetItems=$null; $playsetItem=$null
