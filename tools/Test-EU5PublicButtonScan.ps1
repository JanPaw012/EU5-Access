[CmdletBinding()]param()
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sample = Join-Path $root 'build/reports/20260927-142039-520-scene-tree.json'
$reference = Get-Content -Raw -LiteralPath (Join-Path $root 'build/reports/ck3-ten-menu-buttons-offline-20261024.json') | ConvertFrom-Json
if ((Get-FileHash -LiteralPath $sample).Hash -ne $reference.sample_sha256) { throw 'MENU_SAMPLE_HASH' }
$archive = Get-Content -Raw -LiteralPath $sample | ConvertFrom-Json
if (!$archive.Complete -or !$archive.SceneTree.Complete -or $archive.SceneTree.Rejected) { throw 'MENU_SAMPLE_INCOMPLETE' }

$lines = [Collections.Generic.List[string]]::new()
$testerSource = [IO.File]::ReadAllText((Join-Path $root 'native/db67_tester_reader.inc'))
$parents = [regex]::Match($testerSource, 'const unsigned parent\[26\]=\{([^}]+)\}').Groups[1].Value.Split(',')
$types = [regex]::Match($testerSource, 'const unsigned type\[26\]=\{([^}]+)\}').Groups[1].Value.Split(',').Trim()
if ($parents.Count -ne 26 -or $types.Count -ne 26) { throw 'TESTER_TEMPLATE_UNAVAILABLE' }
$testerKinds = @{'DB67_VT_WINDOW_RVA'=1; 'DB67_VT_UBER_WIDGET_RVA'=1; 'DB67_VT_VBOX_RVA'=1;
                 'DB67_VT_HBOX_RVA'=1; 'DB67_VT_BUTTON_RVA'=2; 'DB67_VT_TEXT_RVA'=3; 'S67_PUBLIC_ICON_RVA'=0}
$lines.Add('26 1 1')
for ($i = 0; $i -lt 26; ++$i) {
    $kind = $testerKinds[$types[$i]]
    if ($null -eq $kind) { throw 'UNKNOWN_TESTER_TYPE' }
    $children = @(1..25 | Where-Object { [int]$parents[$_] -eq $i } | ForEach-Object { $_ + 1 })
    $parent = if ($i) { [int]$parents[$i] + 1 } else { 0 }
    $caption = if ($i -eq 13) { 21 } else { 0 }
    $lines.Add((@($kind, $parent, $caption, $children.Count) + $children) -join ' ')
}
$lines.Add('14 21 10')

$nodes = $archive.SceneTree.Nodes
$byAddress = @{}
$byParent = @{}
foreach ($node in $nodes) {
    $byAddress[[long]$node.Address] = $node
    $parent = [long]$node.Parent
    if (!$byParent.ContainsKey($parent)) { $byParent[$parent] = [Collections.Generic.List[object]]::new() }
    $byParent[$parent].Add($node)
}
function Find-ArchiveAnchor($panel, [string]$name) {
    $anchors = @(foreach ($anchor in $nodes | Where-Object Name -ceq $name) {
        $parent = $byAddress[[long]$anchor.Parent]
        while ($parent -and $parent.Depth -gt $panel.Depth) { $parent = $byAddress[[long]$parent.Parent] }
        if ($parent -and $parent.Address -eq $panel.Address) { $anchor }
    })
    if ($anchors.Count -ne 1) { throw 'ARCHIVE_ANCHOR' }
    return $anchors[0]
}

function Add-ArchiveFixture($container, [object[]]$expected) {
    $kinds = @{'CPdxGuiUberVBoxLayout'=1; 'CPdxGuiUberHBoxLayout'=1; '?$CPdxGuiUberWidget@VCPdxGuiWidget'=1;
               'CPdxGuiUberButton'=2; 'CPdxGuiUberTextbox'=3}
    $queue = [Collections.Generic.List[object]]::new()
    $queue.Add($container)
    $ids = @{}
    $rows = [Collections.Generic.List[string]]::new()
    $ids[[long]$container.Address] = 1
    for ($i = 0; $i -lt $queue.Count; ++$i) {
        $node = $queue[$i]
        $kind = [int]$kinds[$node.Type]
        $children = $byParent[[long]$node.Address]
        $count = if ($null -ne $children) { $children.Count } else { 0 }
        if (!$node.ChildrenVerified -or $count -ne $node.ChildCount) { throw 'MENU_SAMPLE_CHILDREN' }
        $links = @()
        if ($kind -eq 1 -or ($kind -eq 2 -and $count -le 2)) {
            foreach ($child in $children) {
                if ($ids.ContainsKey([long]$child.Address)) { throw 'MENU_SAMPLE_DUPLICATE' }
                $queue.Add($child)
                $ids[[long]$child.Address] = $queue.Count
                $links += $queue.Count
            }
        }
        # The archive has child edges but lacks the caption pointer. Model that
        # pointer only for the candidate shape, before comparing to the oracle.
        $caption = 0
        if ($kind -eq 2 -and $count -ge 1 -and $count -le 2) {
            $texts = @($children | Where-Object Type -ceq 'CPdxGuiUberTextbox')
            if ($texts.Count -eq 1) { $caption = $ids[[long]$texts[0].Address] }
        }
        $rows.Add((@($kind, [int]$ids[[long]$node.Parent], $caption, $count) + $links) -join ' ')
    }
    $lines.Add("$($queue.Count) 1 $($expected.Count)")
    $lines.AddRange($rows)
    foreach ($entry in $expected) {
        $lines.Add("$($ids[[long]$entry.Control.Address]) $($ids[[long]$entry.Caption.Address]) $($ids[[long]$entry.Control.Parent])")
    }
}

$panels = @($nodes | Where-Object Name -ceq 'mainmenu_panel')
if ($panels.Count -ne 1) { throw 'MENU_SAMPLE_PANEL' }
foreach ($group in @(@{Anchor='single_player_button'; First=1; Last=5}, @{Anchor='settings_button'; First=6; Last=9})) {
    $anchor = Find-ArchiveAnchor $panels[0] $group.Anchor
    $container = $byAddress[[long]$anchor.Parent]
    $expected = @(foreach ($id in $group.First..$group.Last) {
        $referenceButton = $reference.result[$id]
        $matches = @($byParent[[long]$container.Address] | Where-Object {
            $_.Type -ceq 'CPdxGuiUberButton' -and [string]$_.Name -ceq [string]$referenceButton.name
        })
        if ($matches.Count -ne 1 -or !$referenceButton.matches_archive) { throw 'MENU_SAMPLE_ORACLE' }
        $label = $byParent[[long]$matches[0].Address]
        if ($label.Count -ne 1 -or $label[0].Text -cne $referenceButton.public_caption) { throw 'MENU_SAMPLE_CAPTION' }
        @{Control=$matches[0]; Caption=$label[0]}
    })
    Add-ArchiveFixture $container $expected
}

$credits = @($nodes | Where-Object Name -ceq 'JominiFrontEndCreditsView')
if ($credits.Count -ne 1) { throw 'CREDITS_SAMPLE_VIEW' }
$back = Find-ArchiveAnchor $credits[0] 'back_button'
$outer = $byAddress[[long]$back.Parent]
$backCaption = @($byParent[[long]$outer.Address] | Where-Object Type -ceq 'CPdxGuiUberTextbox')
if ($backCaption.Count -ne 1) { throw 'CREDITS_SAMPLE_CAPTION_SHAPE' }
Add-ArchiveFixture $credits[0] @(@{Control=$outer; Caption=$backCaption[0]})

$output = Join-Path $root ('build/public-button-scan/' + [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fffffff'))
[void][IO.Directory]::CreateDirectory($output)
$data = Join-Path $output 'fixture.txt'
[IO.File]::WriteAllLines($data, $lines)
$env:ZIG_GLOBAL_CACHE_DIR = Join-Path $root 'build/compat-probe-cache/global'
$env:ZIG_LOCAL_CACHE_DIR = Join-Path $root 'build/compat-probe-cache/local'
$env:TEMP = $output
$env:TMP = $output
$compiler = Join-Path $root 'build/tools/zig-x86_64-windows-0.14.1/zig.exe'
$fixture = Join-Path $output 'fixture.exe'
& $compiler cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o $fixture (Join-Path $root 'native/public_button_scan_selftest.c')
if ($LASTEXITCODE) { throw "PUBLIC_BUTTON_FIXTURE_BUILD ($LASTEXITCODE)" }
$result = @(& $fixture $data)
if ($LASTEXITCODE -or $result.Count -ne 5 -or
    ($result[0..3] -join ',') -cne 'PASS positions=1 composite=0,PASS positions=5 composite=0,PASS positions=4 composite=0,PASS positions=1 composite=1') {
    throw 'PUBLIC_BUTTON_FIXTURE_FAILED'
}
$result
