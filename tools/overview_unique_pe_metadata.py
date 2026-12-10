"""Ograniczone metadane rejestracji Podsumowania, tylko dysk zgodnego EXE."""
import hashlib, pathlib, struct, sys
sys.path.insert(0, str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP
p = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
d = p.read_bytes()
h = hashlib.sha256(d).hexdigest().upper()
assert h == 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe = struct.unpack_from('<I', d, 60)[0]
base = struct.unpack_from('<Q', d, pe+48)[0]
sections = []
for i in range(struct.unpack_from('<H', d, pe+6)[0]):
    o = pe+24+struct.unpack_from('<H', d, pe+20)[0]+40*i
    _, va, rs, rp = struct.unpack_from('<IIII', d, o+8)
    sections.append((va, rs, rp))
def raw(r):
    for va, rs, rp in sections:
        if va <= r < va+rs: return rp+r-va
    raise ValueError(hex(r))
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
out = ['EXE_SHA256='+h, 'SOURCE=bounded PE/Capstone, bez Ghidry i bez procesu']
for r, n in [(0x15981E0,0x1DE),(0x15AC920,0x250),(0x15ACB70,0x258),
             (0x15ACDD0,0x258),(0x15AD030,0x258),(0x4975D20,0x258),
             (0x4949840,0x2F),(0xA6C160,0x11D),(0x6CA810,0x10),
             (0xE32C60,0xDB),(0x15AC5C0,0x75),(0x15AC8A0,0x75)]:
    out.append(f'FUNCTION={r:X} LENGTH={n:X}')
    for x in md.disasm(d[raw(r):raw(r)+n], base+r):
        for op in x.operands:
            if op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP:
                target = x.address+x.size+op.mem.disp-base
                out.append(f'{x.address-base:08X} {x.mnemonic} {x.op_str} RIP_TARGET={target:X}')
for descriptor in [0x6246EC8,0x75EFA00,0x75EFAD8,0x75EFB10,0x75EFA70]:
    vt = struct.unpack_from('<Q', d, raw(descriptor))[0]-base
    out.append(f'DESCRIPTOR_OBJECT={descriptor:X} VT={vt:X}')
    for slot in range(5):
        value = struct.unpack_from('<Q', d, raw(vt+slot*8))[0]
        out.append(f'DESCRIPTOR_VT={vt:X} SLOT={slot*8:X} METHOD_RVA={value-base:X}')
for r in [0x62C1390,0x63A0080,0x63A09BC,0x63A09C8]:
    at = raw(r)
    end = d.find(b'\0', at, at+96)
    if end >= at: out.append(f'PUBLIC_KEY RVA={r:X} VALUE={d[at:end].decode("ascii")}')
out.append('CONCEPT_VBTABLE=631B640 DWORDS='+','.join(str(x) for x in struct.unpack_from('<ii',d,raw(0x631B640))))
for needle in [b'UniqueContentTypeCategory', b'UniqueContentDescription', b'CGameConcept']:
    cursor = 0
    emitted = 0
    while emitted < 12:
        at = d.find(needle, cursor)
        if at < 0: break
        lo = d.rfind(b'\0', max(0,at-160), at)+1
        hi = d.find(b'\0', at, at+256)
        if hi > at and d[lo:lo+2] == b'.?':
            out.append('RTTI_NAME='+d[lo:hi].decode('ascii'))
            emitted += 1
        cursor = at+len(needle)
report = pathlib.Path('build/reports/overview-unique-pe-metadata-20261004.txt')
report.write_text('\n'.join(out)+'\n', encoding='utf-8')
print('\n'.join(out))
