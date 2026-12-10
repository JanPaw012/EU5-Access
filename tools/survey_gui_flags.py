"""Read-only survey of widget vtable methods in the exact supported EU5 PE.

Requires locally available capstone. Does not copy the executable or execute it.
Reports operand widths/masks and nearby control flow; results are evidence for
manual analysis, not a visibility classifier.
"""
import argparse
import bisect
import hashlib
import pathlib
import struct
import sys

parser = argparse.ArgumentParser()
parser.add_argument('exe', type=pathlib.Path)
parser.add_argument('--capstone-dir', type=pathlib.Path)
parser.add_argument('--out', type=pathlib.Path, required=True)
parser.add_argument('--rva', action='append', default=[], help='Full method region (hex RVA)')
parser.add_argument('--region', action='append', default=[], help='Known instruction boundary RVA:length (hex)')
parser.add_argument('--scan-flags', action='store_true', help='Survey code references to D8..DB')
parser.add_argument('--no-vtables', action='store_true', help='Only requested regions/methods')
parser.add_argument('--quiet', action='store_true', help='Print only the report location')
args = parser.parse_args()
if args.capstone_dir:
    sys.path.insert(0, str(args.capstone_dir))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM

data = args.exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF':
    raise SystemExit('Unsupported EXE hash')
pe = struct.unpack_from('<I', data, 0x3c)[0]
sections = []
count, opt = struct.unpack_from('<H', data, pe + 6)[0], struct.unpack_from('<H', data, pe + 20)[0]
base = struct.unpack_from('<Q', data, pe + 24 + 24)[0]
for i in range(count):
    off = pe + 24 + opt + 40*i
    name = data[off:off+8].split(b'\0')[0].decode()
    vs, va, rs, rp = struct.unpack_from('<IIII', data, off+8)
    sections.append((name, va, vs, rp, rs))
def raw(rva):
    for _, va, _, rp, rs in sections:
        if va <= rva < va+rs:
            return rp+rva-va
    raise ValueError(hex(rva))
pv, psz = struct.unpack_from('<II', data, pe+24+112+3*8)
ranges = [struct.unpack_from('<III', data, raw(pv)+i)[:2] for i in range(0, psz, 12)]
starts = [s for s, _ in ranges]
def function(addr):
    n = bisect.bisect_right(starts, addr)-1
    return ranges[n] if n >= 0 and addr < ranges[n][1] else None
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
targets = {}
regions = {}
for text in args.region:
    start, length = (int(x,16) for x in text.split(':'))
    if not 0 < length <= 20000:
        raise SystemExit('Invalid region size')
    regions[start] = (start, start+length)
    targets.setdefault(start, []).append('requested')
for text in args.rva:
    targets.setdefault(int(text, 16), []).append('requested')
for name, rva in [('widget',0x6566B50),('window',0x6565C10),('button',0x631BF20),('uber',0x6315CE8)]:
    if args.no_vtables:
        break
    for idx in range(160):
        ptr = struct.unpack_from('<Q', data, raw(rva)+idx*8)[0]-base
        if not 0x1000 <= ptr < 0x6000000:
            break
        targets.setdefault(ptr, []).append(f'{name}[{idx}]')
lines = [f'EXE_SHA256={digest}', f'vtable_methods={len(targets)}']
if args.scan_flags:
    for name, va, _, rp, rs in sections:
        if name != '.text':
            continue
        for disp in range(0xd8, 0xdc):
            pattern = struct.pack('<I', disp)
            at = data.find(pattern, rp, rp+rs)
            while at >= 0:
                bounds = function(va+at-rp)
                if bounds and bounds[1]-bounds[0] <= 20000:
                    targets.setdefault(bounds[0], []).append('scan')
                at = data.find(pattern, at+4, rp+rs)
interesting = []
for addr, names in targets.items():
    bounds = regions.get(addr) or function(addr)
    if not bounds:
        continue # no reliable instruction boundary: never decode a displacement
    start, end = bounds
    if end-start > 20000:
        continue
    ins = list(md.disasm(data[raw(start):raw(start)+end-start], base+start))
    hits = [j for j, inst in enumerate(ins) if any(op.type == CS_OP_MEM and op.mem.disp in (0xd8,0xd9,0xda,0xdb) for op in inst.operands)]
    full = 'requested' in names
    if not hits and not full:
        continue
    interesting.append(start)
    lines.append(f'\nMETHOD RVA={start:X} end={end:X} slots={",".join(names)}')
    shown = set()
    for j in (range(len(ins)) if full else hits):
        for k in range(max(0,j-5), min(len(ins),j+10)):
            if k not in shown:
                inst=ins[k]
                widths=','.join(str(op.size) for op in inst.operands if op.type==CS_OP_MEM and 0xd8<=op.mem.disp<=0xdb)
                lines.append(f'{inst.address-base:08X} {inst.mnemonic:8} {inst.op_str} widths={widths}')
                shown.add(k)
lines.append(f'\nflag_methods={len(interesting)}')
args.out.write_text('\n'.join(lines)+'\n', encoding='utf-8')
print(str(args.out) if args.quiet else '\n'.join(lines))
