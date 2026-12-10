# Returns the complete local include closure, including inactive branches.
function Get-LegacyReadProbeSources {
    param([Parameter(Mandatory)][string]$Workspace)
    $root=[IO.Path]::GetFullPath($Workspace)
    $queue=[Collections.Generic.Queue[string]]::new()
    $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $queue.Enqueue((Join-Path $root 'native/compat_db67_legacy_read_probe.c'))
    while($queue.Count){
        $path=[IO.Path]::GetFullPath($queue.Dequeue())
        if(-not $path.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'LEGACY_INCLUDE_OUTSIDE_PROJECT'}
        if(-not $seen.Add($path)){continue}
        $text=[IO.File]::ReadAllText($path)
        foreach($match in [regex]::Matches($text,'(?m)^\s*#\s*include\s*"([^"]+)"')){
            $queue.Enqueue((Join-Path (Split-Path -Parent $path) $match.Groups[1].Value))
        }
    }
    foreach($relative in @('tools/compat_20261111/Get-LegacyReadProbeSources.ps1','tools/Build-EU5CompatLegacyRead.ps1','tools/Read-EU5CompatLegacyRead-20261111.ps1')){
        [void]$seen.Add((Join-Path $root $relative))
    }
    @($seen | Sort-Object | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}})
}