# One reviewed static getter, then one compile/read of the pinned V45 source.
# No game start, input, native game calls, installation or target writes.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$required=@{
 'Invoke-EU5DiplomacyMemberSourceGhidra-20261019.ps1'='F5845763520AA584608BA7C8D29DD940465EB63E9F2227C12EF7E4AF79A543BD'
 'Build-EU5CountryDiplomacySourceProbeV45-20261019.ps1'='84403576BA27643E3758AE43CE7184FAF2A49F5BA046CA8FA27BFE56ACBC1505'
 'Read-EU5CountryDiplomacySourceV45-20261019.ps1'='16688586F33E8619EFB2C215D6DCAB2928BADCCEF2618DE69496D5C175C2577D'
 'Measure-EU5CountryDiplomacySourceV45-20261019.ps1'='C2AE874D8DF97DD62A4276226540AFB6326F9CC9CAF2A210A1C68EB097C561EB'
}
function AssertReviewedInputs {
 foreach($file in $required.Keys) {
  if((Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $file) -Algorithm SHA256).Hash -cne $required[$file]) {
   throw ('DIPLOMACY_RESEARCH_REVIEWED_TOOL_CHANGED: '+$file)
  }
 }
 $source=Join-Path (Split-Path -Parent $PSScriptRoot) 'native\country_diplomacy_source_probe_v45_20261019.c'
 if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -cne '28EA8FF1B8A3817B6E6CA449399CFB026C011C6381F66B3C068CAC7C5E5066B7') {
  throw 'DIPLOMACY_RESEARCH_REVIEWED_SOURCE_CHANGED'
 }
}
AssertReviewedInputs
& (Join-Path $PSScriptRoot 'Invoke-EU5DiplomacyMemberSourceGhidra-20261019.ps1')
AssertReviewedInputs
& (Join-Path $PSScriptRoot 'Measure-EU5CountryDiplomacySourceV45-20261019.ps1')
AssertReviewedInputs
