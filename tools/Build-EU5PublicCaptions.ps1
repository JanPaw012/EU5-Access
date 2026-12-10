# Compile own Core and focused fixtures; no game, memory of another process,
# input, NVDA, installation or launch. Every output is archived with sources.
[CmdletBinding()]
param([string[]]$Checks=@('captions','navigation','activation','account','tooltip_settings'))
$ErrorActionPreference='Stop'
$projectDirectory=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$coreSource=Join-Path $projectDirectory 'native\eu5access_inprocess.c'
if(-not (Select-String -LiteralPath $coreSource -SimpleMatch '#include "public_button_caption.inc"' -Quiet)){
    throw 'Eksperyment BE00/93E3 wycofany z produkcji. Baza542F nie korzysta z public_button_caption. Źródła eksperymentu i wrapper zachowano w build/diagnostics/public-caption-retired-20261028-035552-0292217; narzędzia offline pozostają dostępne.'
}
$compiler=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$testSources=@{
    captions='native\public_button_caption_selftest.c'
    navigation='native\inprocess_navigation_selftest.c'
    activation='native\tester_activation_selftest.c'
    account='native\menu_account_selftest.c'
    tooltip_settings='native\tooltip_settings_source_selftest.c'
}
foreach($check in $Checks){if(-not $testSources.ContainsKey($check)){throw 'PUBLIC_CAPTION_UNKNOWN_CHECK'}}
if(@($Checks | Sort-Object -Unique).Count -ne $Checks.Count){throw 'PUBLIC_CAPTION_DUPLICATE_CHECK'}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function Sources {
    @(Get-ChildItem -LiteralPath (Join-Path $projectDirectory 'native') -File |
        Where-Object {$_.Extension -in '.c','.inc','.h'} | Sort-Object Name |
        ForEach-Object {[ordered]@{File=('native\'+$_.Name);Hash=(Hash $_.FullName)}})
}
$before=Sources
$compilerHash=Hash $compiler
$started=[DateTime]::UtcNow.ToString('o')
$runId=[DateTime]::UtcNow.ToString('HHmmss-fffffff')
$runDirectory=Join-Path $projectDirectory ('build\public-captions-'+$runId)
[void][IO.Directory]::CreateDirectory($runDirectory)
$core=Join-Path $runDirectory 'EU5AccessCore.dll'
$argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
$results=@()
Push-Location $projectDirectory
try {
    & $compiler @argsBase '-shared' '-o' $core 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
    if($LASTEXITCODE -ne 0){throw 'PUBLIC_CAPTION_CORE_BUILD_FAILED'}
    foreach($check in $Checks){
        $binary=Join-Path $runDirectory ($check+'.exe')
        & $compiler @argsBase '-Wno-unused-function' '-o' $binary $testSources[$check] '-lkernel32' '-ladvapi32' '-luser32'
        if($LASTEXITCODE -ne 0){throw ('PUBLIC_CAPTION_TEST_BUILD_FAILED: '+$check)}
        $output=@(& $binary 2>&1);$exitCode=$LASTEXITCODE
        $log=Join-Path $runDirectory ($check+'.txt')
        $output | Set-Content -LiteralPath $log -Encoding utf8
        $output | ForEach-Object {Write-Output $_}
        if($exitCode -ne 0){throw ('PUBLIC_CAPTION_TEST_FAILED: '+$check)}
        $results+=@{Check=$check;Source=$testSources[$check];Binary=$binary;BinaryHash=(Hash $binary);Log=$log;LogHash=(Hash $log);ExitCode=$exitCode}
    }
} finally {Pop-Location}
$after=Sources
if(($before | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress) -or
    (Hash $compiler) -cne $compilerHash){throw 'PUBLIC_CAPTION_BUILD_INPUT_CHANGED'}
$coreHash=Hash $core
$archive=Join-Path $projectDirectory ('build\EU5AccessCore.public-captions-'+$coreHash.Substring(0,12)+'.dll')
if(Test-Path -LiteralPath $archive){if((Hash $archive) -cne $coreHash){throw 'PUBLIC_CAPTION_ARCHIVE_CONFLICT'}}
else {[IO.File]::Copy($core,$archive,$false)}
$report=Join-Path $projectDirectory ('build\reports\public-captions-artifact-'+$coreHash.Substring(0,12)+'-'+[DateTime]::UtcNow.ToString('yyyyMMdd')+'.json')
[ordered]@{
    StartedUtc=$started;CompletedUtc=[DateTime]::UtcNow.ToString('o');CoreHash=$coreHash;Core=$core;Archive=$archive
    SourcesBefore=$before;SourcesAfter=$after;Compiler=$compiler;CompilerHash=$compilerHash
    Builder=$PSCommandPath;BuilderHash=(Hash $PSCommandPath);Checks=$Checks;Reports=$results
    CoreBuildWerror=$true;CoreBuildCount=1;GameStart=$false;Installation=$false;GameMemoryRead=$false;NVDA=$false
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $report -Encoding utf8
'PUBLIC_CAPTION_CORE '+$coreHash
'PUBLIC_CAPTION_REPORT '+$report
