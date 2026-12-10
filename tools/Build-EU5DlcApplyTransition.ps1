# Targeted after the Apply presentation/phase correction. No start or install.
$ErrorActionPreference='Stop'
$transitionProject=Split-Path -Parent $PSScriptRoot
Push-Location $transitionProject
try {
 $transitionZig=Join-Path $transitionProject 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
 $transitionArgs=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 & $transitionZig @transitionArgs -shared -o build\EU5AccessCore.dll native\eu5access_inprocess.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'APPLY_TRANSITION_CORE_BUILD_FAILED'}
 & $transitionZig @transitionArgs -Wno-unused-function -o build\EU5AccessDlcModsProbe.exe native\dlc_mods_probe.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'APPLY_TRANSITION_PROBE_BUILD_FAILED'}
 foreach($transitionTest in @('dlc_mods_selftest','inprocess_navigation_selftest')) {
  $transitionSource=Join-Path 'native' ($transitionTest+'.c')
  $transitionBinary=Join-Path 'build' ($transitionTest+'.exe')
  & $transitionZig @transitionArgs -Wno-unused-function -o $transitionBinary $transitionSource -lkernel32 -ladvapi32 -luser32
  if($LASTEXITCODE -ne 0){throw "APPLY_TRANSITION_TEST_BUILD_FAILED_$transitionTest"}
  & (Join-Path $transitionProject $transitionBinary) | Tee-Object -FilePath (Join-Path 'build\reports' ($transitionTest+'.apply-transition-20261006.txt'))
  if($LASTEXITCODE -ne 0){throw "APPLY_TRANSITION_TEST_FAILED_$transitionTest"}
 }
 'APPLY_TRANSITION_BUILD_OK; no EU5 start or install'
} finally {Pop-Location}
