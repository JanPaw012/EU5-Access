"""Bounded type metadata for the exact settings tooltip getter; no process."""
import hashlib, pathlib, struct
p = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
d = p.read_bytes()
h = hashlib.sha256(d).hexdigest().upper()
assert h == 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe = struct.unpack_from('<I', d, 60)[0]
base = struct.unpack_from('<Q', d, pe+48)[0]
secs = [struct.unpack_from('<IIII',d,pe+24+struct.unpack_from('<H',d,pe+20)[0]+40*i+8) for i in range(struct.unpack_from('<H',d,pe+6)[0])]
def raw(r):
    for _,va,size,off in secs:
        if va <= r < va+size: return off+r-va
    raise ValueError(hex(r))
out = ['EXE_SHA256='+h, 'SOURCE=PE metadata, not Ghidra/runtime']
for r in [0x75C4928,0x75C46C8]:
    vt = struct.unpack_from('<Q',d,raw(r))[0]-base
    out.append(f'TYPE={r:X} VT={vt:X}')
    col = struct.unpack_from('<Q',d,raw(vt-8))[0]-base
    td = struct.unpack_from('<I',d,raw(col)+12)[0]
    at = raw(td)+16
    out.append('RTTI='+d[at:d.index(b'\0',at,at+512)].decode('ascii'))
    for slot in [0,8,0x10,0x18,0x20,0x28,0x30,0x38,0x40,0x48,0x50]:
        out.append(f'SLOT={slot:X} METHOD={struct.unpack_from("<Q",d,raw(vt+slot))[0]-base:X}')
pathlib.Path('build/reports/settings-tooltip-value-metadata-20261007.txt').write_text('\n'.join(out)+'\n',encoding='utf-8')
print('\n'.join(out))
