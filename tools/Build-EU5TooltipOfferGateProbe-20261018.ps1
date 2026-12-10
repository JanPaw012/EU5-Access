# Default compiles only. -CheckSymbols also runs ONLY --symbols-local after
# hashing our staged pair; it never opens/reads/waits for EU5 or installs.
# The local check enumerates the whitelist: ACCESS/GATE are mandatory;
# optimized-away optional symbols remain explicitly unknown in live output.
[CmdletBinding(PositionalBinding=$false)]
param([switch]$CheckSymbols)
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    & '.\build\tools\zig-x86_64-windows-0.14.1\zig.exe' cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessTooltipOfferGateProbe-20261018.exe' 'native\tooltip_offer_gate_probe_20261018.c' -lkernel32 -ladvapi32 -luser32 -ldbghelp
    if($LASTEXITCODE -ne 0){throw 'TOOLTIP_OFFER_GATE_BUILD_FAILED'}
    'TOOLTIP_OFFER_GATE_BUILD_OK; no game run or install'
    if($CheckSymbols) {
        $symbolsDirectory=Join-Path $projectDirectory 'build\diagnostics\core-AEFF-offer-symbols'
        $core=Join-Path $symbolsDirectory 'EU5AccessCore.dll'
        $pdb=Join-Path $symbolsDirectory 'EU5AccessCore.pdb'
        if((Get-FileHash -LiteralPath $core -Algorithm SHA256).Hash -ne 'AEFF853F24E0225D15AABA4E89C20D7D063520C5B7FA94A73961CC9FBDC8DC5B' -or
           (Get-FileHash -LiteralPath $pdb -Algorithm SHA256).Hash -ne '3391F17D82D09A902D534460823211766321DFE6273EFB82680DC88109028022'){throw 'TOOLTIP_OFFER_GATE_LOCAL_PAIR_MISMATCH'}
        & '.\build\EU5AccessTooltipOfferGateProbe-20261018.exe' --symbols-local
        if($LASTEXITCODE -ne 0){throw 'TOOLTIP_OFFER_GATE_LOCAL_SYMBOL_CHECK_FAILED'}
        'TOOLTIP_OFFER_GATE_LOCAL_SYMBOLS_OK; game_opened=0; game_reads=0; no install'
    }
} finally {Pop-Location}
