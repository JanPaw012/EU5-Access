# Fresh compatible 6C7C session installation/session metadata around the existing bounded
# activation-only own-log reader. No game memory, own DLL layout, PDB, input,
# tooltip reader, launch, build or native call. This file does not run a probe.
[CmdletBinding(PositionalBinding=$false)]
param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$inventory=@(Get-Process eu5 -ErrorAction SilentlyContinue)
if($inventory.Count -ne 1){throw 'PRESET_RETURN_REQUIRES_ONE_PROCESS'}
$expectedPid=$inventory[0].Id
$expectedCreation=$inventory[0].StartTime.ToFileTimeUtc()
$inventoryCore=@($inventory[0].Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
if($inventoryCore.Count -ne 1){throw 'PRESET_RETURN_REQUIRES_ONE_CORE'}
$expectedCoreBase=$inventoryCore[0].BaseAddress.ToInt64()
$expectedCoreSize=9732096
$expectedExeBase=$inventory[0].MainModule.BaseAddress.ToInt64()
$expectedExeSize=144310272
$expectedExeVersion='1.0'
$expectedExe='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe'
$expectedExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedFiles=@{
    Proxy='3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554'
    Core='6C7C72DBEB34585C491C9C7916AE114847579D77C98E40BFC2C41BC48E29278A'
    Controller='598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866'
    License='36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89'
}
$gameDirectory=Split-Path -Parent $expectedExe
$installedFiles=@{
    Proxy=Join-Path $gameDirectory 'VERSION.dll'
    Core=Join-Path $gameDirectory 'EU5AccessCore.dll'
    Controller=Join-Path $gameDirectory 'nvdaControllerClient.dll'
    License=Join-Path $gameDirectory 'EU5Access-NVDA-license.txt'
}
$manifestPath=Join-Path $projectDirectory 'build\inprocess-install.json'
$archiveCore=Join-Path $projectDirectory 'build\EU5AccessCore.preset-diplomacy-access-6C7C72DBEB34.dll'
$evidenceScript=Join-Path $PSScriptRoot 'Read-EU5PresetReturnLogNoClobber-20261020.ps1'
$expectedActivationReaderHash='BDD7ADA397DA8E3A565EF16F958E58FC52FBC6E7051F4EEC92DE3FE74B81FDC3'
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff')+'-'+[Guid]::NewGuid().ToString('N')
$report=Join-Path $projectDirectory ('build\reports\preset-return-evidence-'+$expectedPid+'-'+$expectedCreation+'-6C7C-20261020-'+$stamp+'.txt')
function FileHash([string]$path) {
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw 'PRESET_RETURN_EVIDENCE_REQUIRED_FILE_MISSING'}
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
function ConfirmSessionAndInstallation {
    $games=@(Get-Process eu5 -ErrorAction SilentlyContinue)
    if($games.Count -ne 1 -or $games[0].Id -ne $expectedPid -or
       $games[0].StartTime.ToFileTimeUtc() -ne $expectedCreation){throw 'PRESET_RETURN_EVIDENCE_SESSION_MISMATCH'}
    $game=$games[0]
    $exeMetadata=Get-Item -LiteralPath $expectedExe
    if($game.MainModule.FileName -ne $expectedExe -or
       $game.MainModule.BaseAddress.ToInt64() -ne $expectedExeBase -or
       $game.MainModule.ModuleMemorySize -ne $expectedExeSize -or
       $exeMetadata.VersionInfo.FileVersion -ne $expectedExeVersion -or
       (FileHash $expectedExe) -ne $expectedExeHash){throw 'PRESET_RETURN_EVIDENCE_EXE_MISMATCH'}
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $keys=@($manifest.Files.PSObject.Properties.Name)
    if($manifest.Mode -ne 'Active' -or $manifest.ExeHash -ne $expectedExeHash -or
       $keys.Count -ne 4 -or @($keys | Where-Object {-not $expectedFiles.ContainsKey($_)}).Count){throw 'PRESET_RETURN_EVIDENCE_MANIFEST_MISMATCH'}
    foreach($key in $keys) {
        if($manifest.Files.$key -ne $expectedFiles[$key] -or (FileHash $installedFiles[$key]) -ne $expectedFiles[$key]){
            throw ('PRESET_RETURN_EVIDENCE_INSTALLED_FILE_MISMATCH: '+$key)
        }
    }
    $loadedCore=@($game.Modules | Where-Object {$_.ModuleName -ieq 'EU5AccessCore.dll'})
    if($loadedCore.Count -ne 1 -or $loadedCore[0].FileName -ne $installedFiles.Core -or
       $loadedCore[0].BaseAddress.ToInt64() -ne $expectedCoreBase -or
       $loadedCore[0].ModuleMemorySize -ne $expectedCoreSize){throw 'PRESET_RETURN_EVIDENCE_LOADED_CORE_MISMATCH'}
    if((FileHash $archiveCore) -ne $expectedFiles.Core){throw 'PRESET_RETURN_EVIDENCE_ARCHIVE_CORE_MISMATCH'}
}
ConfirmSessionAndInstallation
$session=[ordered]@{ProcessId=$expectedPid;Creation=$expectedCreation;ExePath=$expectedExe;ExeVersion=$expectedExeVersion;ExeBase=$expectedExeBase;ExeSize=$expectedExeSize;CoreHash=$expectedFiles.Core;CoreBase=$expectedCoreBase;CoreSize=$expectedCoreSize}
$manifestHash=FileHash $manifestPath
$scriptHash=FileHash $evidenceScript
$readerHash=FileHash $PSCommandPath
if($scriptHash -ne $expectedActivationReaderHash){throw 'PRESET_RETURN_EVIDENCE_INNER_READER_MISMATCH'}
$stream=[System.IO.File]::Open($report,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$stream.Dispose()
('PRESET_RETURN_EVIDENCE_PRE pid={0} creation={1} session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_hash={2} activation_reader_hash={3} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0 foreground_proof=0' -f $expectedPid,$expectedCreation,$manifestHash,$scriptHash) | Out-File -LiteralPath $report -Encoding utf8 -Append
('PRESET_RETURN_SESSION '+($session | ConvertTo-Json -Compress)) | Out-File -LiteralPath $report -Encoding utf8 -Append
$readComplete=$false
try {
    # The inner copy uses a new GUID path and File.Copy(overwrite:false).
    # This wrapper separately reserved its evidence file with CreateNew.
    # Activation only, at most 16 MiB; last192 lines.
    # This is the only invoked script. No tooltip reader or fixed tooltip report.
    & $evidenceScript | Tee-Object -FilePath $report -Append
    $readComplete=$true
} catch {
    'PRESET_RETURN_EVIDENCE_READER_REFUSED' | Out-File -LiteralPath $report -Encoding utf8 -Append
    throw
} finally {
    ConfirmSessionAndInstallation
    if((FileHash $manifestPath) -ne $manifestHash -or (FileHash $evidenceScript) -ne $scriptHash -or
       (FileHash $PSCommandPath) -ne $readerHash){throw 'PRESET_RETURN_EVIDENCE_OWN_FILES_CHANGED'}
    ('PRESET_RETURN_EVIDENCE_POST session=1 exact_exe=1 manifest4=1 installed4=1 loaded_core_pinned=1 archive_core=1 manifest_unchanged=1 reader_unchanged=1 reader_complete={0} game_memory=0 own_layout=0 pdb=0 input=0 native_calls=0 tooltip_reader=0' -f [int]$readComplete) | Out-File -LiteralPath $report -Encoding utf8 -Append
}
'PRESET_RETURN_EVIDENCE_REPORT '+$report
