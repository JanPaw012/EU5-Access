param([switch]$SkipContentTest,[ValidateSet('load_game_binding_selftest','load_game_content_selftest','load_game_controller_selftest')][string[]]$Checks)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
 $zig=Join-Path $projectDirectory 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
 $argsBase=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 & $zig @argsBase '-shared' '-o' 'build\EU5AccessCore.dll' 'native\eu5access_inprocess.c' '-lkernel32' '-ladvapi32' '-luser32'
 if($LASTEXITCODE -ne 0) { throw 'LOAD_CORE_BUILD_FAILED' }
 & $zig @argsBase '-Wno-unused-function' '-o' 'build\EU5AccessLoadGameProductionProbe.exe' 'native\load_game_production_probe.c' '-lkernel32' '-ladvapi32' '-luser32'
 if($LASTEXITCODE -ne 0) { throw 'LOAD_PRODUCTION_PROBE_BUILD_FAILED' }
 $selectedChecks=@('load_game_binding_selftest')
 if(-not $SkipContentTest) { $selectedChecks+= 'load_game_content_selftest' }
 if($PSBoundParameters.ContainsKey('Checks')) {$selectedChecks=$Checks}
 foreach($check in $selectedChecks) {
  $binary=Join-Path 'build' ($check+'.exe')
  & $zig @argsBase '-Wno-unused-function' '-o' $binary (Join-Path 'native' ($check+'.c')) '-lkernel32' '-ladvapi32' '-luser32'
  if($LASTEXITCODE -ne 0) { throw ('LOAD_TEST_BUILD_FAILED_'+$check) }
  & (Join-Path $projectDirectory $binary) | Tee-Object -FilePath (Join-Path 'build\reports' ($check+'.20261003.txt'))
  if($LASTEXITCODE -ne 0) { throw ('LOAD_TEST_FAILED_'+$check) }
 }
 'LOAD_TARGETED_BUILD_OK; no EU5 start, install or native calls'
} finally { Pop-Location }
