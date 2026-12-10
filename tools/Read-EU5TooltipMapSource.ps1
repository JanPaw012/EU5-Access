# One bounded RPM-only probe. No GUI action, input, hooks or game calls.
param([switch]$RulesOnly,[string]$SourceAddress='',[switch]$PanelTiming,[switch]$OverviewTiming,[switch]$RootHistory,[switch]$RulesTiming)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$coreHash='F9F94BF6B7FF59F144A88376ABFA9D94F1F3317BDCF0C8BE0824E848DBF2831A'
if($RulesTiming -and ($RulesOnly -or $SourceAddress -or $PanelTiming -or $OverviewTiming -or $RootHistory)){throw 'MAP_TOOLTIP_SOURCE_MODE_ARGUMENT'}
if(($SourceAddress -and ($RulesOnly -or $PanelTiming -or $OverviewTiming -or $RootHistory -or $SourceAddress -cnotmatch '^[0-9a-f]{1,16}$')) -or
   ($RulesOnly -and ($PanelTiming -or $OverviewTiming)) -or ($PanelTiming -and $OverviewTiming)){throw 'MAP_TOOLTIP_SOURCE_ADDRESS_ARGUMENT'}
if($RootHistory -and ($RulesOnly -or $PanelTiming -or $OverviewTiming)){throw 'MAP_TOOLTIP_SOURCE_MODE_ARGUMENT'}
if($RootHistory) {
    $symbolsDirectory=Join-Path $projectDirectory 'build\diagnostics\core-F9F9-symbols'
    if((Get-FileHash -LiteralPath (Join-Path $symbolsDirectory 'EU5AccessCore.dll') -Algorithm SHA256).Hash -ne $coreHash -or
       (Get-FileHash -LiteralPath (Join-Path $symbolsDirectory 'EU5AccessCore.pdb') -Algorithm SHA256).Hash -ne '85B74BEB80E1CF0325B4FB5DD187B3529F81A0B49ADC52B8DD93B2DE7063A0A4'){throw 'ROOT_HISTORY_OWN_SYMBOL_PAIR_MISMATCH'}
}
$games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($games.Count -ne 1){throw 'MAP_TOOLTIP_SOURCE_ONE_GAME_REQUIRED'}
$game=$games[0]
if($game.MainModule.FileName -ne $expectedExe -or
 (Get-FileHash -LiteralPath $expectedExe -Algorithm SHA256).Hash -ne $expectedHash){throw 'MAP_TOOLTIP_SOURCE_EXE_MISMATCH'}
$manifest=Get-Content -LiteralPath (Join-Path $projectDirectory 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$corePath=Join-Path (Split-Path -Parent $expectedExe) 'EU5AccessCore.dll'
if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedHash -or
 @($manifest.Files.PSObject.Properties).Count -ne 4 -or $manifest.Files.Core -ne $coreHash -or
 (Get-FileHash -LiteralPath $corePath -Algorithm SHA256).Hash -ne $coreHash -or
 @($game.Modules | Where-Object {$_.FileName -eq $corePath}).Count -ne 1){throw 'MAP_TOOLTIP_SOURCE_CORE_MISMATCH'}
$creation=$game.StartTime.ToFileTimeUtc()
$reportKind=if($RulesOnly){'rules-tree'}elseif($RulesTiming){'rules-read-timing'}elseif($PanelTiming){'country-panel-timing'}elseif($OverviewTiming){'overview-timing'}elseif($RootHistory){'tooltip-root-history'}elseif($SourceAddress){'tooltip-map-source'}else{'tooltip-map-timing'}
$report=Join-Path $projectDirectory ('build\reports\'+$reportKind+'-{0}-{1}-20261015.txt' -f $game.Id,$creation)
if($RulesOnly) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --rules | Set-Content -LiteralPath $report -Encoding utf8
    $probeCode=$LASTEXITCODE
    Get-Content -LiteralPath $report | Where-Object {$_ -match '^(RULES_VIEW|RULES_TREE_END|RULES_CURRENT|MAP_TOOLTIP_SOURCE_END)'}
} elseif($RulesTiming) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --rules-timing | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
} elseif($RootHistory) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --root-history | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
} elseif($OverviewTiming) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --overview-timing | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
} elseif($PanelTiming) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --panel-timing | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
} elseif($SourceAddress) {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation --source $SourceAddress | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
} else {
    & (Join-Path $projectDirectory 'build\EU5AccessTooltipMapSourceProbe.exe') $game.Id $creation | Tee-Object -FilePath $report
    $probeCode=$LASTEXITCODE
}
if($probeCode -ne 0){throw ('MAP_TOOLTIP_SOURCE_PROBE_REFUSED: '+$report)}
if((Get-Process -Id $game.Id -ErrorAction Stop).StartTime.ToFileTimeUtc() -ne $creation){throw 'MAP_TOOLTIP_SOURCE_SESSION_CHANGED'}
'MAP_TOOLTIP_SOURCE_REPORT '+$report
