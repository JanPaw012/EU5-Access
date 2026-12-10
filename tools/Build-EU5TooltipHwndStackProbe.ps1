# Build only. Does not load the DLL in EU5, start EU5, install or run a probe.
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
$outputDirectory=Join-Path $projectDirectory 'build\tooltip-hwnd-stack-probe-20261008'
$sourceNames=@('tools\tooltip_hwnd_stack_probe.c','tools\tooltip_hwnd_stack_probe_hook.c')
$binaryNames=@('EU5TooltipHwndStackProbe.exe','EU5TooltipHwndStackProbeHook.dll')
$sourceHashes=[ordered]@{}
if(-not (Test-Path -LiteralPath $zig -PathType Leaf)) {throw 'STACK_PROBE_COMPILER_MISSING'}
foreach($relative in $sourceNames) {
    if(-not (Test-Path -LiteralPath (Join-Path $projectDirectory $relative) -PathType Leaf)) {throw 'STACK_PROBE_SOURCE_MISSING'}
    $sourceHashes[$relative]=(Get-FileHash -LiteralPath (Join-Path $projectDirectory $relative) -Algorithm SHA256).Hash
}
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
Push-Location $projectDirectory
try {
    $base=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
    & $zig @base '-shared' '-o' (Join-Path $outputDirectory $binaryNames[1]) $sourceNames[1] '-lkernel32' '-luser32'
    if($LASTEXITCODE -ne 0) {throw 'STACK_PROBE_HOOK_BUILD_FAILED'}
    & $zig @base '-municode' '-o' (Join-Path $outputDirectory $binaryNames[0]) $sourceNames[0] '-lkernel32' '-luser32' '-lpsapi' '-lbcrypt'
    if($LASTEXITCODE -ne 0) {throw 'STACK_PROBE_HELPER_BUILD_FAILED'}
    $manifest=[ordered]@{Version=1;BuiltUtc=[DateTime]::UtcNow.ToString('o');Sources=[ordered]@{};Binaries=[ordered]@{}}
    foreach($relative in $sourceNames) {
        if($sourceHashes[$relative] -ne (Get-FileHash -LiteralPath (Join-Path $projectDirectory $relative) -Algorithm SHA256).Hash) {throw 'STACK_PROBE_SOURCE_CHANGED_DURING_BUILD'}
        $manifest.Sources[$relative]=$sourceHashes[$relative]
    }
    foreach($name in $binaryNames) {$manifest.Binaries[$name]=(Get-FileHash -LiteralPath (Join-Path $outputDirectory $name) -Algorithm SHA256).Hash}
    $manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $outputDirectory 'manifest.json') -Encoding utf8
    'STACK_PROBE_BUILD_OK; no game start, load, probe, install or test'
} finally {Pop-Location}
