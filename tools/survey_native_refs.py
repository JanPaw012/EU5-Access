"""Bounded read-only code/data references for the hash-pinned EU5 PE.

No process access, game calls, or executable copies. Candidate instructions
are accepted only after decoding from the containing .pdata function start.
"""
import argparse
import bisect
import hashlib
import pathlib
import struct
import sys

p = argparse.ArgumentParser()
p.add_argument('exe', type=pathlib.Path)
p.add_argument('--capstone-dir', type=pathlib.Path, required=True)
p.add_argument('--target', action='append', required=True)
p.add_argument('--out', type=pathlib.Path, required=True)
p.add_argument('--table', action='append', default=[], help='RVA:count of 64-bit pointers')
p.add_argument('--member-range', help='start:end:displacement, hexadecimal, bounded code survey')
a = p.parse_args()
sys.path.insert(0, str(a.capstone_dir))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP

d = a.exe.read_bytes()
digest = hashlib.sha256(d).hexdigest().upper()
if digest != 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF':
    raise SystemExit('Unsupported EXE hash')
pe = struct.unpack_from('<I', d, 0x3c)[0]
base = struct.unpack_from('<Q', d, pe+48)[0]
sections = []
for i in range(struct.unpack_from('<H', d, pe+6)[0]):
    off = pe+24+struct.unpack_from('<H', d, pe+20)[0]+40*i
    vs, va, rs, rp = struct.unpack_from('<IIII', d, off+8)
    sections.append((d[off:off+8].split(b'\0')[0].decode(), va, rs, rp))

def raw(rva):
    for _, va, size, rp in sections:
        if va <= rva < va+size:
            return rp+rva-va
    raise ValueError(hex(rva))

pv, psz = struct.unpack_from('<II', d, pe+24+112+24)
ranges = [struct.unpack_from('<III', d, raw(pv)+i)[:2] for i in range(0, psz, 12)]
starts = [s for s, _ in ranges]
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
targets = {int(t, 16) for t in a.target}
candidates = set()
data_refs = []
for name, va, size, rp in sections:
    for target in targets:
        needle = struct.pack('<Q', base+target)
        at = d.find(needle, rp, rp+size)
        while at >= 0:
            if (at-rp) % 8 == 0:
                data_refs.append((target, va+at-rp, name))
            at = d.find(needle, at+1, rp+size)
    if name != '.text':
        continue
    for opcode in (b'\xe8', b'\xe9', b'\x48\x8d', b'\x4c\x8d', b'\x48\x8b', b'\x4c\x8b'):
        at = d.find(opcode, rp, rp+size)
        while at >= 0:
            length = 5 if len(opcode) == 1 else 7
            if at+length <= rp+size and (length == 5 or d[at+2] & 0xc7 == 5):
                addr = va+at-rp
                target = addr+length+struct.unpack_from('<i', d, at+length-4)[0]
                if target in targets:
                    n = bisect.bisect_right(starts, addr)-1
                    if n >= 0 and addr < ranges[n][1] and ranges[n][1]-ranges[n][0] <= 40000:
                        candidates.add(ranges[n])
            at = d.find(opcode, at+len(opcode), rp+size)
lines = [f'EXE_SHA256={digest}', f'targets={",".join(hex(t) for t in sorted(targets))}']
for spec in a.table:
    addr, count = (int(v, 16) for v in spec.split(':'))
    if not 0 < count <= 160:
        raise SystemExit('Invalid table size')
    for i in range(count):
        value = struct.unpack_from('<Q', d, raw(addr)+8*i)[0]
        lines.append(f'TABLE at={addr+8*i:X} value={value:X} rva={value-base:X}')
for target, addr, name in sorted(data_refs):
    lines.append(f'DATA target={target:X} at={addr:X} section={name}')
for start, end in sorted(candidates):
    ins = list(md.disasm(d[raw(start):raw(start)+end-start], base+start))
    for j, inst in enumerate(ins):
        refs = []
        for op in inst.operands:
            if op.type == CS_OP_IMM and inst.mnemonic in ('call', 'jmp'):
                refs.append(op.imm-base)
            elif op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP:
                refs.append(inst.address+inst.size+op.mem.disp-base)
        for target in targets.intersection(refs):
            lines.append(f'\nCODE target={target:X} function={start:X} at={inst.address-base:X}')
            lines.extend(f'{x.address-base:08X} {x.mnemonic:8} {x.op_str}' for x in ins[max(0,j-6):j+9])
if a.member_range:
    lo, hi, disp = (int(v, 16) for v in a.member_range.split(':'))
    if not 0 < hi-lo <= 0x40000:
        raise SystemExit('Invalid member range')
    for start, end in ranges:
        if not lo <= start < hi or end-start > 40000:
            continue
        ins = list(md.disasm(d[raw(start):raw(start)+end-start], base+start))
        for j, inst in enumerate(ins):
            if any(op.type == CS_OP_MEM and op.mem.disp == disp for op in inst.operands):
                lines.append(f'\nMEMBER displacement={disp:X} function={start:X} at={inst.address-base:X}')
                lines.extend(f'{x.address-base:08X} {x.mnemonic:8} {x.op_str}' for x in ins[max(0,j-5):j+7])
a.out.write_text('\n'.join(lines)+'\n', encoding='utf-8')
print(a.out)
