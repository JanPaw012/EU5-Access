"""Exact-PE candidate rel32 references; metadata only, no copied game bodies.
Candidates need instruction/control-flow verification before use as evidence.
"""
import bisect
import hashlib
import pathlib
import struct

exe = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
data = exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
assert digest == 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe = struct.unpack_from('<I', data, 60)[0]
sections = []
for i in range(struct.unpack_from('<H', data, pe + 6)[0]):
    off = pe + 24 + struct.unpack_from('<H', data, pe + 20)[0] + 40 * i
    _, va, size, raw_offset = struct.unpack_from('<IIII', data, off + 8)
    flags = struct.unpack_from('<I', data, off + 36)[0]
    sections.append((va, size, raw_offset, flags))
def raw(rva):
    for va, size, raw_offset, _ in sections:
        if va <= rva < va + size:
            return raw_offset + rva - va
    raise ValueError(rva)
pdata, count = struct.unpack_from('<II', data, pe + 24 + 112 + 24)
ranges = [struct.unpack_from('<III', data, raw(pdata) + i)[:2] for i in range(0, count, 12)]
starts = [value[0] for value in ranges]
targets = {0x313AB50, 0xDC9980, 0xBA1560, 0xBA5AB0, 0xEC2720, 0xEC2750}
lines = ['SOURCE=rel32 candidate metadata, not Ghidra or proven call graph', 'EXE_SHA256=' + digest]
for va, size, raw_offset, flags in sections:
    if not flags & 0x20000000:
        continue
    for opcode in (0xE8, 0xE9):
        at = data.find(bytes([opcode]), raw_offset, raw_offset + size - 4)
        while at != -1:
            rva = va + at - raw_offset
            target = rva + 5 + struct.unpack_from('<i', data, at + 1)[0]
            if target in targets:
                index = bisect.bisect_right(starts, rva) - 1
                lo, hi = ranges[index] if index >= 0 and rva < ranges[index][1] else (rva, rva + 5)
                lines.append(f'CANDIDATE source={rva:X} target={target:X} opcode={opcode:X} pdata_start={lo:X} size={hi-lo:X}')
            at = data.find(bytes([opcode]), at + 1, raw_offset + size - 4)
for va, size, raw_offset, flags in sections:
    if not flags & 0x20000000:
        continue
    for prefix in (b'\x48\x8d', b'\x4c\x8d'):
        at = data.find(prefix, raw_offset, raw_offset + size - 6)
        while at != -1:
            if data[at + 2] & 0xC7 == 5:
                rva = va + at - raw_offset
                target = rva + 7 + struct.unpack_from('<i', data, at + 3)[0]
                if target in targets:
                    index = bisect.bisect_right(starts, rva) - 1
                    lo, hi = ranges[index] if index >= 0 and rva < ranges[index][1] else (rva, rva + 7)
                    lines.append(f'RIP_CANDIDATE source={rva:X} target={target:X} pdata_start={lo:X} size={hi-lo:X}')
            at = data.find(prefix, at + 1, raw_offset + size - 6)
base = struct.unpack_from('<Q', data, pe + 48)[0]
for va, size, raw_offset, flags in sections:
    if flags & 0x20000000:
        continue
    for target in targets:
        needle = struct.pack('<Q', base + target)
        at = data.find(needle, raw_offset, raw_offset + size)
        while at != -1:
            lines.append(f'POINTER_CANDIDATE source={va+at-raw_offset:X} target={target:X}')
            at = data.find(needle, at + 1, raw_offset + size)
report = pathlib.Path('build/reports/tooltip-lobby-update-call-candidates-20261009.txt')
report.write_text('\n'.join(lines) + '\n', encoding='utf-8')
print('\n'.join(lines))
