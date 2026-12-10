$ErrorActionPreference='Stop'
$dlcProject=Split-Path -Parent $PSScriptRoot
Push-Location $dlcProject
try {
 $dlcZig=Join-Path $dlcProject 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
 $dlcArgs=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 & $dlcZig @dlcArgs -shared -o build\EU5AccessCore.dll native\eu5access_inprocess.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'DLC_CORE_BUILD_FAILED'}
 & $dlcZig @dlcArgs -Wno-unused-function -o build\EU5AccessDlcModsProbe.exe native\dlc_mods_probe.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'DLC_PROBE_BUILD_FAILED'}
 foreach($dlcTest in @('dlc_mods_selftest','inprocess_navigation_selftest','tester_activation_selftest','gui_root_discovery_test')) {
  $dlcSource=Join-Path 'native' ($dlcTest+'.c')
  if(-not(Test-Path -LiteralPath $dlcSource)){throw "DLC_TEST_SOURCE_MISSING_$dlcTest"}
  $dlcBinary=Join-Path 'build' ($dlcTest+'.exe')
  & $dlcZig @dlcArgs -Wno-unused-function -o $dlcBinary $dlcSource -lkernel32 -ladvapi32 -luser32
  if($LASTEXITCODE -ne 0){throw "DLC_TEST_BUILD_FAILED_$dlcTest"}
  & (Join-Path $dlcProject $dlcBinary) | Tee-Object -FilePath (Join-Path 'build\reports' ($dlcTest+'.20261006.txt'))
  if($LASTEXITCODE -ne 0){throw "DLC_TEST_FAILED_$dlcTest"}
 }
 'DLC_TARGETED_BUILD_OK; no EU5 start or install'
} finally {Pop-Location}
