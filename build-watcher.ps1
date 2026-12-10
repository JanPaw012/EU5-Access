param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $csc)) { throw 'Brak kompilatora .NET Framework x64.' }
if (-not (Test-Path -LiteralPath (Join-Path $projectRoot 'build\EU5AccessLoader-v04.exe'))) { throw 'Brak loadera v04.' }

Push-Location $projectRoot
try {
    & $csc /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessAutoHost.exe' /r:System.dll /r:System.Core.dll 'native\EU5AccessAutoHost.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja ukrytego hosta nie powiodła się.' }
    & $csc /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ '/out:build\EU5AccessWatcher.exe' /r:System.dll 'native\EU5AccessWatcher.cs'
    if ($LASTEXITCODE -ne 0) { throw 'Kompilacja obserwatora nie powiodła się.' }
    if ($SelfTest) {
        $testDirectory = Join-Path $projectRoot 'build\watcher-test'
        New-Item -ItemType Directory -Path $testDirectory -Force | Out-Null
        $targetPath = Join-Path $testDirectory 'eu5.exe'
        Copy-Item -LiteralPath 'build\EU5AccessNativeTarget-v03.exe' -Destination $targetPath -Force
        $targetInfo = New-Object Diagnostics.ProcessStartInfo
        $targetInfo.FileName = $targetPath
        $targetInfo.UseShellExecute = $false
        $targetInfo.CreateNoWindow = $true
        $targetInfo.RedirectStandardOutput = $true
        $target = [Diagnostics.Process]::Start($targetInfo)
        try {
            [void]$target.StandardOutput.ReadLine()
            $hostInfo = New-Object Diagnostics.ProcessStartInfo
            $hostInfo.FileName = Join-Path $projectRoot 'build\EU5AccessAutoHost.exe'
            $hostInfo.Arguments = '--startup ' + $target.Id
            $hostInfo.UseShellExecute = $false
            $hostInfo.CreateNoWindow = $true
            $run = [Diagnostics.Process]::Start($hostInfo)
            try {
                if (-not $run.WaitForExit(10000)) { throw 'Host testowy przekroczył limit czasu.' }
                if ($run.ExitCode -ne 1) { throw 'Host nie odrzucił nieznanego EXE.' }
                $log = Get-Content -Raw -LiteralPath 'build\reports\autostart-last.txt'
                if ($log -notmatch 'Nieznany SHA-256 eu5.exe') { throw 'Brak zapisu bezpiecznej odmowy dla nieznanego EXE.' }
            } finally { $run.Dispose() }
            'Test: ukryty host odrzuca nieznany eu5.exe przed skanem i wstrzyknięciem.'
        } finally {
            if (-not $target.HasExited) { $target.Kill(); [void]$target.WaitForExit(5000) }
            $target.Dispose()
        }
    }
    'Gotowe: obserwator i ukryty host. Bez zmian instalacji i rejestru.'
} finally { Pop-Location }
