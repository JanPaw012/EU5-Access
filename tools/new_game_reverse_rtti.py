"""Read bounded RTTI for explicit known vtable RVAs of the supported EU5 PE."""
import argparse
import hashlib
import pathlib
import struct

p = argparse.ArgumentParser()
p.add_argument('exe', type=pathlib.Path)
p.add_argument('--vtable', action='append', default=[], type=lambda x: int(x, 16))
p.add_argument('--descriptor', action='append', default=[], type=lambda x: int(x, 16))
p.add_argument('--out', type=pathlib.Path, required=True)
a = p.parse_args()
if not a.vtable and not a.descriptor:
    raise SystemExit('An explicit vtable or descriptor is required')
d = a.exe.read_bytes()
digest = hashlib.sha256(d).hexdigest().upper()
if digest != 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF':
    raise SystemExit('Unsupported EXE')
pe = struct.unpack_from('<I', d, 60)[0]
base = struct.unpack_from('<Q', d, pe + 48)[0]
sections = []
for i in range(struct.unpack_from('<H', d, pe + 6)[0]):
    o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0] + 40 * i
    _, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
    sections.append((va, rs, rp))

def offset(rva, size):
    for va, rs, rp in sections:
        if va <= rva and rva + size <= va + rs:
            return rp + rva - va
    raise ValueError(f'Unmapped RVA {rva:X} size={size}')

def type_name(td):
    no = offset(td + 16, 256)
    end = d.find(b'\0', no, no + 256)
    if end < 0:
        raise SystemExit('Unterminated RTTI')
    return d[no:end].decode('ascii')

lines = ['EXE_SHA256=' + digest, 'SOURCE=bounded static PE RTTI, no runtime calls']
for td in a.descriptor:
    lines.append(f'TYPE_DESCRIPTOR={td:X} name={type_name(td)}')
for vt in a.vtable:
    col = struct.unpack_from('<Q', d, offset(vt - 8, 8))[0] - base
    co = offset(col, 24)
    sig, obj_offset, ctor_offset, td, hierarchy, self_rva = struct.unpack_from('<IIIIII', d, co)
    if sig != 1 or self_rva != col:
        raise SystemExit(f'Invalid COL {col:X}')
    name = type_name(td)
    methods = [struct.unpack_from('<Q', d, offset(vt + j * 8, 8))[0] - base for j in range(20)]
    lines.append(f'VTABLE={vt:X} object_offset={obj_offset:X} col={col:X} type_descriptor={td:X} name={name}')
    for j, method in enumerate(methods):
        lines.append(f'METHOD offset={j * 8:X} rva={method:X}')
a.out.write_text('\n'.join(lines) + '\n', encoding='utf-8')
print('\n'.join(lines))
