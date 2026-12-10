$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'TooltipDetailSchema.ps1')
$checks=0
function Check($condition){if(-not $condition){throw "DETAIL_TEST_FAILED check=$script:checks"};++$script:checks}
function Refuses([string[]]$lines){$bad=$false;try{$null=ConvertFrom-EU5TooltipDetail $lines}catch{$bad=$true};Check $bad}
$begin='v=2 stage=begin serial=42 frequency=10000000 buckets=1'
$scope='v=2 stage=scope serial=42 phase=2 site=4 calls=1 scopes=1 nested=20 proofs=1 unscoped=0 early=0 memo=20 scope_ticks=100 proof_ticks=40 semantic_ticks=50 final_ticks=10 ranges=300 bytes=2000 max_proofs=1 max_ranges=300 failures=2 dropped=0'
$failure='v=2 stage=failure serial=42 phase=2 site=4 last=0 scope=1 epoch=3 frame=5 clause=14 detail=4 result=0 node=12 vt=656d6e8 rds_reason=0 rds_index=0 rds_pass=0 property=774 category=2 reader_step=23'
$lines=@($begin,$scope,$failure,($failure.Replace('last=0','last=1')))
$lines+=@(0..16 | ForEach-Object {"v=2 stage=provider serial=42 phase=$_ ticks=100"})
$lines+='v=2 stage=end serial=42 lines=20'
$parsed=@(ConvertFrom-EU5TooltipDetail $lines)
Check ($parsed.Count -eq 1 -and $parsed[0].Complete -and $parsed[0].Serial -eq 42 -and $parsed[0].Rows.Count -eq 20)
Check ($parsed[0].Rows[1].property -eq 774 -and $parsed[0].Rows[1].reader_step -eq 23)
for($i=1;$i -lt $lines.Count;$i++){Check (-not @(ConvertFrom-EU5TooltipDetail $lines[0..($i-1)])[0].Complete)}
Refuses ($lines + $lines)
Refuses ($lines -replace 'serial=42 phase=4','serial=41 phase=4')
Refuses ($lines -replace 'lines=20','lines=19')
Refuses ($lines -replace 'site=4','site=10')
Refuses ($lines -replace 'unscoped=0','unscoped=2')
Refuses ($lines -replace 'last=0','last=1')
Refuses ($lines -replace 'frequency=10000000','frequency=0')
Refuses ($lines -replace 'serial=42','serial=18446744073709551616')
Refuses ($lines -replace 'property=774','property=private_name')
Refuses ($lines -replace 'stage=scope','stage=scope payload=private')
Refuses ($lines -replace 'clause=14','clause=23')
$model=@(ConvertFrom-EU5TooltipDetail ($lines -replace 'clause=14 detail=4 result=0','clause=20 detail=35 result=2'))
Check ($model[0].Complete -and $model[0].Rows[1].clause -eq 20 -and $model[0].Rows[1].detail -eq 35)
$route=@(ConvertFrom-EU5TooltipDetail ($lines -replace 'clause=14 detail=4 result=0','clause=21 detail=15 result=52968720'))
Check ($route[0].Complete -and $route[0].Rows[1].clause -eq 21 -and $route[0].Rows[1].detail -eq 15)
$modelRoute=@(ConvertFrom-EU5TooltipDetail ($lines -replace 'clause=14 detail=4 result=0','clause=22 detail=259 result=15414208'))
Check ($modelRoute[0].Complete -and $modelRoute[0].Rows[1].clause -eq 22 -and $modelRoute[0].Rows[1].detail -eq 259)
$two=@(ConvertFrom-EU5TooltipDetail ($lines + ($lines -replace 'serial=42','serial=43')))
Check ($two.Count -eq 2 -and $two[0].Serial -eq 42 -and $two[1].Serial -eq 43)
$truncated=@(ConvertFrom-EU5TooltipDetail ($lines[0..2]+($lines -replace 'serial=42','serial=43')))
Check ($truncated.Count -eq 2 -and -not $truncated[0].Complete -and $truncated[1].Complete)
"TOOLTIP_DETAIL_SCHEMA_PASS checks=$checks"
