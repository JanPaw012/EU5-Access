param([Parameter(Mandatory=$true)][string]$Path)
$ErrorActionPreference = 'Stop'
$bytes = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Path))
function U16([int]$at) { [BitConverter]::ToUInt16($bytes,$at) }
function U32([int]$at) { [BitConverter]::ToUInt32($bytes,$at) }
$pe = [int](U32 0x3c)
if ((U32 $pe) -ne 0x4550 -or (U16 ($pe+24)) -ne 0x20b) { throw 'Wymagany PE x64.' }
$optionalSize = U16 ($pe+20)
$sections = for ($i=0; $i -lt (U16 ($pe+6)); $i++) {
    $at = $pe+24+$optionalSize+$i*40
    [pscustomobject]@{ Virtual=(U32 ($at+12)); Size=(U32 ($at+16)); Raw=(U32 ($at+20)) }
}
function FileOffset([uint32]$rva) {
    foreach ($section in $sections) {
        if ($rva -ge $section.Virtual -and $rva -lt ($section.Virtual+$section.Size)) {
            return [int]($section.Raw+$rva-$section.Virtual)
        }
    }
    throw ('RVA poza sekcjami: 0x{0:X}' -f $rva)
}
function NameAt([uint32]$rva) {
    $at = FileOffset $rva
    $end = $at
    while ($end -lt $bytes.Length -and $end-$at -lt 256 -and $bytes[$end] -ne 0) { $end++ }
    if ($end -ge $bytes.Length -or $end-$at -ge 256) { throw 'Niepoprawna nazwa importu.' }
    [Text.Encoding]::ASCII.GetString($bytes,$at,$end-$at)
}
$dataDirectories = $pe+24+112
$imports = U32 ($dataDirectories+8)
$offset = FileOffset $imports
for ($i=0; $i -lt 1024; $i++) {
    $at=$offset+$i*20
    if ((U32 $at) -eq 0 -and (U32 ($at+12)) -eq 0) { break }
    $module = NameAt (U32 ($at+12))
    $thunkRva = U32 $at
    if ($thunkRva -eq 0) { $thunkRva = U32 ($at+16) }
    $thunk = FileOffset $thunkRva
    $names = for ($j=0; $j -lt 4096; $j++) {
        $value = [BitConverter]::ToUInt64($bytes,$thunk+$j*8)
        if ($value -eq 0) { break }
        if (($value -band 0x8000000000000000) -ne 0) { '#' + ($value -band 0xffff) }
        else { NameAt ([uint32]($value+2)) }
    }
    [pscustomobject]@{ Dll=$module; Functions=($names -join ', ') }
}
