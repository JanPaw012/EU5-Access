"""Follow-up on exact targets named by the wrapper instructions."""
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes
data=EXE.read_bytes();require(sha_bytes(data)==EXPECTED,'EXE_HASH');p=PE(data)
rows=[]
for at,name in [(0x6AE3E90,'ToggleOpenModsLeaf'),(0x6B1B9B0,'FrontendActionResolver')]:
    f=p.function_range(at);require(f and f['target_is_begin'] and f['bytes']<=4096,'FUNCTION_RANGE')
    rows.append(f'{at:X}:{f["bytes"]:X}:{name}')
dest=ROOT/'build/reports/mods-db67-open-leaf-targets-20261113.txt'
require(not dest.exists(),'OUTPUT_EXISTS');dest.write_text('\n'.join(rows)+'\n',encoding='ascii')
print(dest.read_text())
