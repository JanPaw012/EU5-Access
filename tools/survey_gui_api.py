"""Read-only, bounded string-to-code survey for the supported EU5 executable.

Does not load the game, invoke its methods or copy executable data to the repo.
RIP references are decoded from .pdata function boundaries before reporting.
Findings are internal implementation evidence, not an API compatibility promise.
"""
import argparse
import bisect
import hashlib
import json
import pathlib
import struct
import sys

p = argparse.ArgumentParser()
p.add_argument('exe', type=pathlib.Path)
p.add_argument('--capstone-dir', type=pathlib.Path, required=True)
p.add_argument('--out', type=pathlib.Path, required=True)
p.add_argument('--name', action='append', required=True)
p.add_argument('--max-refs', type=int, default=6)
a = p.parse_args()
sys.path.insert(0, str(a.capstone_dir))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP

data = a.exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF':
    raise SystemExit('Unsupported EXE hash')
pe = struct.unpack_from('<I', data, 0x3c)[0]
opt = struct.unpack_from('<H', data, pe+20)[0]
base = struct.unpack_from('<Q', data, pe+48)[0]
sections = []
for i in range(struct.unpack_from('<H', data, pe+6)[0]):
    off = pe+24+opt+40*i
    name = data[off:off+8].split(b'\0')[0].decode()
    vs, va, rs, rp = struct.unpack_from('<IIII', data, off+8)
    sections.append((name, va, vs, rp, rs))

def raw(rva):
    for _, va, _, rp, rs in sections:
        if va <= rva < va+rs:
            return rp+rva-va
    raise ValueError(hex(rva))

def rva(off):
    for _, va, _, rp, rs in sections:
        if rp <= off < rp+rs:
            return va+off-rp
    raise ValueError(hex(off))

pv, psz = struct.unpack_from('<II', data, pe+24+112+3*8)
ranges = [struct.unpack_from('<III', data, raw(pv)+i)[:2] for i in range(0, psz, 12)]
starts = [s for s, _ in ranges]

def function(addr):
    n = bisect.bisect_right(starts, addr)-1
    return ranges[n] if n >= 0 and addr < ranges[n][1] else None

targets = {}
names = {}
for name in a.name:
    needle = name.encode()+b'\0'
    at = data.find(needle)
    locations = []
    while at >= 0:
        if at == 0 or data[at-1] == 0:
            loc = rva(at)
            locations.append(loc)
            targets[loc] = name
        at = data.find(needle, at+len(needle))
    names[name] = {'strings': [f'0x{x:X}' for x in locations], 'refs': []}

# Only candidate RIP-address loads, then verify the instruction from its real
# unwind range. Do not disassemble arbitrary bytes before a displacement.
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
cache = {}
for section, va, _, rp, rs in sections:
    if section != '.text':
        continue
    for opcode in (b'\x48\x8d', b'\x4c\x8d', b'\x48\x8b', b'\x4c\x8b'):
        at = data.find(opcode, rp, rp+rs)
        while at >= 0:
            if at+7 <= rp+rs and data[at+2] & 0xc7 == 5:
                addr = va+at-rp
                target = addr+7+struct.unpack_from('<i', data, at+3)[0]
                if target in targets:
                    bounds = function(addr)
                    if bounds and bounds[1]-bounds[0] <= 30000:
                        if bounds not in cache:
                            cache[bounds] = list(md.disasm(data[raw(bounds[0]):raw(bounds[0])+bounds[1]-bounds[0]], base+bounds[0]))
                        ins = cache[bounds]
                        for j, inst in enumerate(ins):
                            if inst.address != base+addr:
                                continue
                            if not any(op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP and inst.address+inst.size+op.mem.disp == base+target for op in inst.operands):
                                continue
                            names[targets[target]]['refs'].append({'rva':f'0x{addr:X}', 'function':f'0x{bounds[0]:X}',
                                'nearby':[f'{x.address-base:08X} {x.mnemonic} {x.op_str}' for x in ins[max(0,j-7):j+12]]})
                            break
            at = data.find(opcode, at+2, rp+rs)

for name, entry in names.items():
    entry['ref_count'] = len(entry['refs'])
    entry['refs'] = entry['refs'][:a.max_refs]
a.out.write_text(json.dumps({'exe_sha256':digest, 'names':names}, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
for name, entry in names.items():
    print(f'{name}: strings={",".join(entry["strings"])} refs={entry["ref_count"]} functions={",".join(x["function"] for x in entry["refs"])}')
