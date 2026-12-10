"""Locate the 61F9 private country job in our own PE, never the game image.

The corresponding source listing pins two request offsets and the serial
offset. Multiple reciprocal references must identify exactly one symbol.
This reads a workspace-owned binary only; it neither reads nor writes a PID.
"""
import hashlib
import pathlib
import struct
import sys

sys.path.insert(0, str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64
from capstone.x86_const import X86_OP_MEM, X86_REG_RIP

binary = pathlib.Path('build/EU5AccessCore.61F9-list-tree-select.dll')
data = binary.read_bytes()
assert hashlib.sha256(data).hexdigest().upper() == '61F93224681C5D4D178D43910DC9628C96DB980070206B3914A871C85461F9F9'
pe = struct.unpack_from('<I', data, 60)[0]
number = struct.unpack_from('<H', data, pe+6)[0]
optional_size = struct.unpack_from('<H', data, pe+20)[0]
sections = []
for i in range(number):
    at = pe+24+optional_size+i*40
    name = data[at:at+8].rstrip(b'\0').decode('ascii')
    size, rva, raw_size, raw = struct.unpack_from('<IIII', data, at+8)
    sections.append((name, rva, size, raw, raw_size))

def read_rva(rva, count):
    for _, start, _, raw, raw_size in sections:
        if start <= rva and rva+count <= start+raw_size:
            return data[raw+rva-start:raw+rva-start+count]
    raise ValueError('RVA outside stored PE sections')

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
pdata = next(s for s in sections if s[0] == '.pdata')
candidates = []
for at in range(pdata[3], pdata[3]+pdata[4]-11, 12):
    start, end, _ = struct.unpack_from('<III', data, at)
    if not start or end <= start:
        continue
    ins = list(decoder.disasm(read_rva(start, min(end-start, 350)), start))
    # Request map_read_action/map_read_serial, from the original own listing.
    action = any(x.mnemonic == 'cmp' and '0xafa0]' in x.op_str for x in ins)
    serial = any(x.mnemonic == 'mov' and '0xafa8]' in x.op_str for x in ins)
    if not action or not serial:
        continue
    refs = []
    for x in ins:
        for op in x.operands:
            if op.type == X86_OP_MEM and op.mem.base == X86_REG_RIP:
                refs.append((x.address, x.mnemonic, x.op_str, x.address+x.size+op.mem.disp))
    # First cmp(RIP) is batch.serial+41024; next mov(RIP) is count+41036.
    cmp_ref = next(r for r in refs if r[1] == 'cmp')
    mov_ref = next(r for r in refs if r[1] == 'mov')
    base = cmp_ref[3]-41024
    if mov_ref[3] != base+41036:
        continue
    # Header.count and first are independent extra references.
    assert any(r[3] == base+13224 for r in refs)
    assert any(r[3] == base+41032 for r in refs)
    assert any(s[1] <= base and base+41048 <= s[1]+s[2] for s in sections if s[0] == '.data')
    candidates.append((start, base, refs))
assert len(candidates) == 1, f'Expected one verified own mailbox, got {len(candidates)}'
start, base, refs = candidates[0]
print(f'OWN_CORE_SHA256={hashlib.sha256(data).hexdigest().upper()}')
print(f'OWN_READ_FUNCTION_RVA=0x{start:X} OWN_COUNTRY_MAILBOX_RVA=0x{base:X} SIZE=41048')
for at, mnemonic, operands, address in refs:
    print(f'{at:X} {mnemonic} {operands} -> ownRVA {address:X}')
