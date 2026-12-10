# One bounded read of strictly numeric current/progress, retired and separate
# read-cost own logs under a pinned release artifact.
# No game memory, GUI/input, native call, launch, build or installation.
[CmdletBinding(PositionalBinding=$false)]
param([Parameter(Mandatory=$true)][string]$ArtifactPath,
      [Parameter(Mandatory=$true)][string]$ArtifactHash)
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$reportDirectory=Join-Path $projectDirectory 'build\reports'
$artifact=[IO.Path]::GetFullPath($ArtifactPath)
if([IO.Path]::GetDirectoryName($artifact) -cne $reportDirectory -or
   [IO.Path]::GetFileName($artifact) -cnotmatch '^lobby-stabilization-artifact-[0-9A-F]{12}-20261020\.json$' -or
   $ArtifactHash -cnotmatch '^[0-9A-F]{64}$'){throw 'LOBBY_EVIDENCE_ARTIFACT_ARGUMENT_INVALID'}
function FileHash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
if((FileHash $artifact) -cne $ArtifactHash){throw 'LOBBY_EVIDENCE_ARTIFACT_HASH_MISMATCH'}
$release=Get-Content -LiteralPath $artifact -Raw | ConvertFrom-Json
if($release.CoreHash -cnotmatch '^[0-9A-F]{64}$' -or -not $release.CoreBuildWerror -or
   -not $release.OtherCompiledBaselineSourcesUnchanged -or [long]$release.CoreImageSize -le 0){
    throw 'LOBBY_EVIDENCE_ARTIFACT_INVALID'
}
$archive=[IO.Path]::GetFullPath([string]$release.Archive)
if($archive -cne (Join-Path $projectDirectory ('build\EU5AccessCore.lobby-stabilization-'+$release.CoreHash.Substring(0,12)+'.dll'))){
    throw 'LOBBY_EVIDENCE_ARCHIVE_PATH_MISMATCH'
}
$numericReader=Join-Path $PSScriptRoot 'Read-EU5TooltipReadCostLog-20261020.ps1'
$readerPins=@($release.SourceHashesAfter | Where-Object {$_.File -ceq 'tools\Read-EU5TooltipReadCostLog-20261020.ps1'})
if($readerPins.Count -ne 1 -or (FileHash $numericReader) -cne $readerPins[0].Hash){throw 'LOBBY_EVIDENCE_NUMERIC_READER_MISMATCH'}
$numericReaderHash=$readerPins[0].Hash
$detailSchema=Join-Path $PSScriptRoot 'TooltipDetailSchema.ps1'
$detailPins=@($release.SourceHashesAfter | Where-Object {$_.File -ceq 'tools\TooltipDetailSchema.ps1'})
if($detailPins.Count -ne 1 -or (FileHash $detailSchema) -cne $detailPins[0].Hash){throw 'LOBBY_EVIDENCE_DETAIL_SCHEMA_MISMATCH'}
. $detailSchema
$selfHash=FileHash $PSCommandPath
$selfPins=@($release.SourceHashesAfter | Where-Object {$_.File -ceq 'tools\Read-EU5TooltipReadCostEvidence-20261020.ps1'})
if($selfPins.Count -ne 1 -or $selfPins[0].Hash -cne $selfHash){throw 'LOBBY_EVIDENCE_RELEASE_READER_MISMATCH'}
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core=[string]$release.CoreHash
    Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
    License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$gameDirectory=Split-Path -Parent $expectedExe
$installedFiles=@{Proxy=(Join-Path $gameDirectory 'VERSION.dll');Core=(Join-Path $gameDirectory 'EU5AccessCore.dll');
    Controller=(Join-Path $gameDirectory 'nvdaControllerClient.dll');License=(Join-Path $gameDirectory 'EU5Access-NVDA-license.txt')}
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
$inventory=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($inventory.Count -ne 1){throw 'LOBBY_EVIDENCE_REQUIRES_ONE_EU5'}
$expectedPid=$inventory[0].Id;$expectedCreation=$inventory[0].StartTime.ToFileTimeUtc()
$expectedExeBase=$inventory[0].MainModule.BaseAddress.ToInt64()
$initialCore=@($inventory[0].Modules | Where-Object {$_.FileName -ceq $installedFiles.Core})
if($initialCore.Count -ne 1){throw 'LOBBY_EVIDENCE_REQUIRES_ONE_CORE'}
$expectedCoreBase=$initialCore[0].BaseAddress.ToInt64()
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'LOBBY_EVIDENCE_SESSION_CHANGED'}
    $game=$games[0]
    if($game.MainModule.FileName -cne $expectedExe -or $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne 144310272 -or (Get-Item -LiteralPath $expectedExe).VersionInfo.FileVersion -cne '1.0' -or
       (FileHash $expectedExe) -cne $expectedExeHash){throw 'LOBBY_EVIDENCE_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -cne 'Active' -or $manifest.ExeHash -cne $expectedExeHash -or $keys.Count -ne 4 -or
       @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'LOBBY_EVIDENCE_MANIFEST_MISMATCH'}
    foreach($key in $keys){
        if($manifest.Files.$key -cne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -cne $expectedFiles[$key]){
            throw ('LOBBY_EVIDENCE_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loaded=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loaded.Count -ne 1 -or $loaded[0].FileName -cne $installedFiles.Core -or
       $loaded[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loaded[0].ModuleMemorySize -ne [long]$release.CoreImageSize){throw 'LOBBY_EVIDENCE_LOADED_CORE_MISMATCH'}
    if((FileHash $archive) -cne $expectedFiles.Core -or (FileHash $artifact) -cne $ArtifactHash -or
       (FileHash $numericReader) -cne $numericReaderHash -or (FileHash $PSCommandPath) -cne $selfHash){
        throw 'LOBBY_EVIDENCE_OWN_INPUT_CHANGED'
    }
}
ConfirmSessionAndInstallation
$manifestHash=FileHash $manifestPath
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'-'+[guid]::NewGuid().ToString('N')
$report=Join-Path $reportDirectory ('tooltip-read-cost-evidence-'+$expectedPid+'-'+$expectedCreation+'-'+$stamp+'.txt')
$stream=[IO.File]::Open($report,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
$stream.Dispose()
function AddOwnReport([string[]]$lines){
    [IO.File]::AppendAllText($report,(($lines -join [Environment]::NewLine)+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
}
AddOwnReport @('LOBBY_EVIDENCE_PRE session=1 exe=1 manifest4=1 installed4=1 loaded_core=1 archive=1 game_memory=0 native_calls=0 input=0',
    ('LOBBY_SESSION pid={0} creation={1} exe_base={2} core_base={3} core_size={4} core_hash={5} artifact_hash={6}' -f
        $expectedPid,$expectedCreation,$expectedExeBase,$expectedCoreBase,$release.CoreImageSize,$expectedFiles.Core,$ArtifactHash))
$completed=$false
try {
    $tooltipOutput=@(& $numericReader -ExpectedProcessId $expectedPid -ExpectedCreation $expectedCreation)
    AddOwnReport $tooltipOutput
    $tooltipOutput | Write-Output
    $detailPath=Join-Path $env:LOCALAPPDATA ('EU5Access\tooltip-detail-'+$expectedPid+'.txt')
    if(Test-Path -LiteralPath $detailPath){
        $detailInfo=Get-Item -LiteralPath $detailPath
        if($detailInfo.Length -gt 4194304){throw 'LOBBY_EVIDENCE_DETAIL_TOO_LARGE'}
        $detailLines=@(Get-Content -LiteralPath $detailPath)
        $details=@(ConvertFrom-EU5TooltipDetail $detailLines)
        AddOwnReport @(('TOOLTIP_DETAIL receipts={0} complete={1} bytes={2}' -f $details.Count,@($details | Where-Object Complete).Count,$detailInfo.Length))
        AddOwnReport $detailLines
        $details | ForEach-Object {'TOOLTIP_DETAIL serial='+$_.Serial+' complete='+[int]$_.Complete+' rows='+$_.Rows.Count}
    }else{AddOwnReport @('TOOLTIP_DETAIL_NOT_PRESENT')}
    $activationPath=Join-Path $env:LOCALAPPDATA ('EU5Access\activation-'+$expectedPid+'.txt')
    if(Test-Path -LiteralPath $activationPath){
        $info=Get-Item -LiteralPath $activationPath
        if($info.Length -gt 16777216){throw 'LOBBY_EVIDENCE_ACTIVATION_TOO_LARGE'}
        $lines=@(Get-Content -LiteralPath $activationPath -Tail 192)
        $schema='^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z [A-Za-z_][A-Za-z_0-9]*(?: (?:pick_screen=[0-9a-fA-F]{8}(?:,[0-9a-fA-F]{8}){3}|pick_(?:point|local)=[0-9a-fA-F]{8},[0-9a-fA-F]{8}|(?!(?:pick_screen|pick_point|pick_local)=)[A-Za-z_][A-Za-z_0-9]*=-?[0-9a-fA-F]+))*$'
        foreach($line in $lines){if($line -cnotmatch $schema){throw 'LOBBY_EVIDENCE_ACTIVATION_NUMERIC_SCHEMA_REFUSED'}}
        AddOwnReport @(('LOBBY_ACTIVATION lines={0} bytes={1} modified_utc={2}' -f $lines.Count,$info.Length,$info.LastWriteTimeUtc.ToString('o')))
        AddOwnReport $lines
        $lines | Select-Object -Last 24
    } else {AddOwnReport @('LOBBY_ACTIVATION_NOT_PRESENT')}
    $completed=$true
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $detailSchema) -cne $detailPins[0].Hash){throw 'LOBBY_EVIDENCE_DETAIL_SCHEMA_CHANGED'}
    if((FileHash $manifestPath) -cne $manifestHash){throw 'LOBBY_EVIDENCE_MANIFEST_CHANGED'}
    AddOwnReport @(('LOBBY_EVIDENCE_POST session=1 exe=1 manifest4=1 installed4=1 loaded_core=1 archive=1 inputs_unchanged=1 reader_complete={0} game_memory=0 native_calls=0 input=0' -f [int]$completed))
}
'LOBBY_EVIDENCE_REPORT '+$report
