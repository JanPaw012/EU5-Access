$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$framework = Split-Path $compiler
$output = Join-Path $projectRoot 'build'
New-Item -ItemType Directory -Path $output -Force | Out-Null
$sources = @(Get-ChildItem -LiteralPath (Join-Path $projectRoot 'src') -Filter '*.cs' | ForEach-Object { $_.FullName })
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ "/out:$output\EU5AccessProbe-v064.exe" /r:System.dll /r:System.Core.dll /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:System.Web.Extensions.dll "/r:$framework\WPF\UIAutomationClient.dll" "/r:$framework\WPF\UIAutomationTypes.dll" "/r:$framework\WPF\WindowsBase.dll" $sources
if ($LASTEXITCODE -ne 0) { throw 'Kompilacja prototypu nie powiodla sie.' }
$addonPackage = Join-Path $output 'EU5AccessNVDA-v01.nvda-addon'
$temporaryPackage = $addonPackage + '.writing'
Add-Type -AssemblyName System.IO.Compression
$packageStream = [IO.File]::Open($temporaryPackage, [IO.FileMode]::Create)
try {
  $archive = [IO.Compression.ZipArchive]::new($packageStream, [IO.Compression.ZipArchiveMode]::Create)
  try {
    foreach ($part in @('manifest.ini', 'appModules/eu5.py')) {
      $source = Join-Path (Join-Path $projectRoot 'nvda-addon') ($part.Replace('/', [IO.Path]::DirectorySeparatorChar))
      $entry = $archive.CreateEntry($part, [IO.Compression.CompressionLevel]::Optimal)
      $inputStream = [IO.File]::OpenRead($source)
      $entryStream = $entry.Open()
      try { $inputStream.CopyTo($entryStream) }
      finally { $entryStream.Dispose(); $inputStream.Dispose() }
    }
  } finally { $archive.Dispose() }
} finally { $packageStream.Dispose() }
Move-Item -LiteralPath $temporaryPackage -Destination $addonPackage -Force
Write-Output "Gotowe: $output\EU5AccessProbe-v064.exe"
Write-Output "Dodatek NVDA: $addonPackage"



