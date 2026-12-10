# Focused warning/modal/shared-dispatch checks. No EU5 start or install.
param([string[]]$Checks=@('dlc_warning_selftest','account_message_selftest','inprocess_navigation_selftest','tester_activation_selftest'))
$ErrorActionPreference='Stop'
$warningProject=Split-Path -Parent $PSScriptRoot
Push-Location $warningProject
try {
 $warningZig=Join-Path $warningProject 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
 $warningArgs=@('cc','-target','x86_64-windows-gnu','-fms-extensions','-std=c11','-O2','-Wall','-Wextra','-Werror')
 & $warningZig @warningArgs -shared -o build\EU5AccessCore.dll native\eu5access_inprocess.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'WARNING_CORE_BUILD_FAILED'}
 & $warningZig @warningArgs -Wno-unused-function -o build\EU5AccessDlcWarningProbe.exe native\dlc_warning_probe.c -lkernel32 -ladvapi32 -luser32
 if($LASTEXITCODE -ne 0){throw 'WARNING_PROBE_BUILD_FAILED'}
 foreach($warningTest in $Checks) {
  if($warningTest -notin @('dlc_warning_selftest','account_message_selftest','inprocess_navigation_selftest','tester_activation_selftest')) {throw 'UNKNOWN_WARNING_CHECK'}
  $warningSource=Join-Path 'native' ($warningTest+'.c')
  $warningBinary=Join-Path 'build' ($warningTest+'.exe')
  & $warningZig @warningArgs -Wno-unused-function -o $warningBinary $warningSource -lkernel32 -ladvapi32 -luser32
  if($LASTEXITCODE -ne 0){throw "WARNING_TEST_BUILD_FAILED_$warningTest"}
  & (Join-Path $warningProject $warningBinary) | Tee-Object -FilePath (Join-Path 'build\reports' ($warningTest+'.dlc-warning-20261006.txt'))
  if($LASTEXITCODE -ne 0){throw "WARNING_TEST_FAILED_$warningTest"}
 }
 'DLC_WARNING_BUILD_OK; no EU5 start or install'
} finally {Pop-Location}
