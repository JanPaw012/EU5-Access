"""Exact-build static references to the GUI context registry; no game bytes saved."""
import bisect, hashlib, pathlib, struct
data = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
assert hashlib.sha256(data).hexdigest().upper() == 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe = struct.unpack_from('<I', data, 0x3c)[0]
optional = struct.unpack_from('<H', data, pe + 20)[0]
sections = []
for i in range(struct.unpack_from('<H', data, pe + 6)[0]):
    at = pe + 24 + optional + 40 * i
    sections.append((data[at:at+8].split(b'\0')[0], *struct.unpack_from('<IIII', data, at+8)))
def raw(rva):
    return next(offset + rva - va for _, _, va, size, offset in sections if va <= rva < va + size)
pdata, length = struct.unpack_from('<II', data, pe + 24 + 112 + 24)
ranges = [struct.unpack_from('<III', data, raw(pdata)+i)[:2] for i in range(0, length, 12)]
starts = [lo for lo, _ in ranges]
lines = []
for name, _, va, size, offset in sections:
    if name != b'.text':
        continue
    for at in range(offset, offset + size - 7):
        if data[at:at+2] not in (b'\x48\x8d', b'\x4c\x8d') or data[at+2] & 0xc7 != 5:
            continue
        rva = va + at - offset
        target = rva + 7 + struct.unpack_from('<i', data, at+3)[0]
        if not 0x75DE0A8 <= target < 0x75DE1A8:
            continue
        lo, hi = ranges[bisect.bisect_right(starts, rva)-1]
        lines.append(f'GUI_REGISTRY_REF instruction={rva:X} target={target:X} function={lo:X}:{hi-lo:X}')
path = pathlib.Path('build/reports/gui-registry-references-20261006.txt')
path.write_text('\n'.join(lines)+'\n', encoding='utf-8')
print('\n'.join(lines))
