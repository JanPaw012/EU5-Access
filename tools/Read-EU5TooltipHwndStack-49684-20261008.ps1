# This is an explicit one-use diagnostic DLL load with a WH_GETMESSAGE hook.
# It is not a read-only RPM probe. No game-file modification or game call.
# The diagnostic DLL is pinned, passive after unhook, until EU5 exits.
# Build is deliberately separate. Root coordinates the single terminal approval.
param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 8) {throw 'STACK_PROBE_REQUIRES_X64_POWERSHELL'}
$projectDirectory=Split-Path -Parent $PSScriptRoot
$outputDirectory=Join-Path $projectDirectory 'build\tooltip-hwnd-stack-probe-20261008'
$report=Join-Path $projectDirectory 'build\reports\tooltip-hwnd-stack-49684-20261008.txt'
$used=Join-Path $outputDirectory 'probe-49684-134359596515819373.used'
$expectedExe='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
$expectedCore='27DF068D286F0599DBC69F23152105621811B70B688BE41F0C7FED843D47E8C2'
$bin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$exe=Join-Path $bin 'eu5.exe'
$core=Join-Path $bin 'EU5AccessCore.dll'
$helper=Join-Path $outputDirectory 'EU5TooltipHwndStackProbe.exe'
$hook=Join-Path $outputDirectory 'EU5TooltipHwndStackProbeHook.dll'

function Test-StackProbeSession {
    $game=Get-Process -Id 49684 -ErrorAction Stop
    if($game.ProcessName -ne 'eu5' -or $game.StartTime.ToFileTimeUtc() -ne 134359596515819373 -or
       -not [string]::Equals($game.Path,$exe,[StringComparison]::OrdinalIgnoreCase) -or
       (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expectedExe -or
       (Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne $expectedCore) {throw 'STACK_PROBE_SESSION_OR_DISK_HASH_MISMATCH'}
    $modules=@($game.Modules)
    $loadedExe=@($modules | Where-Object {[string]::Equals($_.FileName,$exe,[StringComparison]::OrdinalIgnoreCase)})
    $loadedCore=@($modules | Where-Object {[string]::Equals($_.FileName,$core,[StringComparison]::OrdinalIgnoreCase)})
    if($loadedExe.Count -ne 1 -or $loadedCore.Count -ne 1) {throw 'STACK_PROBE_LOADED_MODULE_MISMATCH'}
    return [pscustomobject]@{GameBase=$loadedExe[0].BaseAddress.ToInt64();GameSize=$loadedExe[0].ModuleMemorySize;
        CoreBase=$loadedCore[0].BaseAddress.ToInt64();CoreSize=$loadedCore[0].ModuleMemorySize}
}

if(Test-Path -LiteralPath $used) {throw 'ONE_USE_STACK_PROBE_ALREADY_USED'}
$manifest=Get-Content -LiteralPath (Join-Path $outputDirectory 'manifest.json') -Raw | ConvertFrom-Json
if($manifest.Version -ne 1 -or @($manifest.Sources.PSObject.Properties).Count -ne 2 -or
   @($manifest.Binaries.PSObject.Properties).Count -ne 2) {throw 'STACK_PROBE_MANIFEST_SHAPE'}
foreach($relative in @('tools\tooltip_hwnd_stack_probe.c','tools\tooltip_hwnd_stack_probe_hook.c')) {
    if($manifest.Sources.$relative -ne (Get-FileHash -LiteralPath (Join-Path $projectDirectory $relative) -Algorithm SHA256).Hash) {throw 'STACK_PROBE_SOURCE_CHANGED'}
}
foreach($name in @('EU5TooltipHwndStackProbe.exe','EU5TooltipHwndStackProbeHook.dll')) {
    if($manifest.Binaries.$name -ne (Get-FileHash -LiteralPath (Join-Path $outputDirectory $name) -Algorithm SHA256).Hash) {throw 'STACK_PROBE_BINARY_CHANGED'}
}
$before=Test-StackProbeSession
if($CheckOnly) {'STACK_PROBE_GUARDS_OK; no DLL load, hook, message or helper';return}
$marker=[IO.File]::Open($used,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$marker.Dispose()
Write-Output 'STACK_PROBE_START explicit diagnostic DLL load; pinned until EU5 exit; no native game calls'
& $helper $hook | Set-Content -LiteralPath $report -Encoding utf8
$helperExit=$LASTEXITCODE
try {
    $after=Test-StackProbeSession
    if($before.GameBase -ne $after.GameBase -or $before.GameSize -ne $after.GameSize -or
       $before.CoreBase -ne $after.CoreBase -or $before.CoreSize -ne $after.CoreSize) {throw 'STACK_PROBE_LOADED_MODULE_CHANGED'}
    foreach($name in @('EU5TooltipHwndStackProbe.exe','EU5TooltipHwndStackProbeHook.dll')) {
        if($manifest.Binaries.$name -ne (Get-FileHash -LiteralPath (Join-Path $outputDirectory $name) -Algorithm SHA256).Hash) {throw 'STACK_PROBE_BINARY_CHANGED_AFTER'}
    }
} catch {
    Add-Content -LiteralPath $report -Encoding utf8 -Value 'GUARDS after_session_or_own_binary=REFUSED; no accepted stack result'
    throw
}
Add-Content -LiteralPath $report -Encoding utf8 -Value ('GUARDS before_after_session=1 game_sha256={0} core_sha256={1} helper_exit={2}; diagnostic DLL only in workspace; game files untouched' -f $expectedExe,$expectedCore,$helperExit)
Get-Content -LiteralPath $report
if($helperExit -ne 0) {throw 'STACK_PROBE_REFUSED_OR_TIMED_OUT; inspect metadata report; no automatic retry'}
