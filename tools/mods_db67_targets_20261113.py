"""Bounded follow-up targets from registration instructions/RTTI, no execution."""
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes
data=EXE.read_bytes();require(sha_bytes(data)==EXPECTED,'EXE_HASH');p=PE(data)
selected={0x6AE3E60:'ToggleOpenModsWrapper',0x6AE4190:'ToggleOpenDLCsWrapper',
          0x6AE48E0:'IsModsOpenWrapper',0x94479D0:'SelectedPlaysetIdWrapper',
          0x9449790:'ClearSearchStringWrapper'}
for slot,name in [(0x18,'ModsShow')]:
    selected[p.fields(0xCF091E8+slot,'<Q')[0]-p.base]=name
rows=[]
for address,label in selected.items():
    f=p.function_range(address)
    require(f and f['target_is_begin'] and f['bytes']<=65536,'FUNCTION_RANGE:'+label+':'+hex(address)+':'+str(f))
    rows.append(f'{address:X}:{f["bytes"]:X}:{label}')
require(sha_bytes(EXE.read_bytes())==EXPECTED,'FINAL_EXE_HASH')
dest=ROOT/'build/reports/mods-db67-wrapper-targets-20261113.txt'
require(not dest.exists(),'OUTPUT_EXISTS');dest.write_text('\n'.join(rows)+'\n',encoding='ascii')
print(dest.read_text())
