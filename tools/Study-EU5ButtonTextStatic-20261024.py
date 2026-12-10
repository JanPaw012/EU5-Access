"""Bounded static PE/xref research; game bodies/instructions stay in TEMP.
No process access, game calls, input, launch or DLL changes.
"""
import hashlib
import bisect
import json
import os
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
EXE = pathlib.Path('C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis V/binaries/eu5.exe')
EXPECTED = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
data = EXE.read_bytes()
assert hashlib.sha256(data).hexdigest().upper() == EXPECTED
pe = struct.unpack_from('<I', data, 0x3c)[0]
opt = pe+24
base = struct.unpack_from('<Q', data, opt+24)[0]
sections = []
for i in range(struct.unpack_from('<H', data, pe+6)[0]):
    at = opt+struct.unpack_from('<H', data, pe+20)[0]+40*i
    sections.append((data[at:at+8].rstrip(b'\0').decode(), *struct.unpack_from('<IIII', data, at+8)))


def off(rva, size=1):
    matches = [raw+rva-va for _, vs, va, rs, raw in sections if va <= rva and rva+size <= va+rs]
    assert len(matches) == 1
    return matches[0]


def rva_at(pos):
    return next(va+pos-raw for _, vs, va, rs, raw in sections if raw <= pos < raw+rs)


pdata, length = struct.unpack_from('<II', data, opt+112+24)
bounds = list(struct.iter_unpack('<III', data[off(pdata, length):off(pdata, length)+length]))
bound_set = set(bounds)


def unwind_root(row):
    seen = set()
    while row[2] not in seen:
        seen.add(row[2])
        p = off(row[2], 4)
        flags, count = data[p] >> 3, data[p+2]
        if not flags & 4:
            return row
        row = struct.unpack_from('<III', data, off(row[2]+4+((count+1)&~1)*2, 12))
        assert row in bound_set
    raise ValueError('unwind cycle')


roots = {row: unwind_root(row) for row in bounds}
starts = [row[0] for row in bounds]
groups = {}
for row, root in roots.items():
    groups.setdefault(root, []).append(row)


def function(rva):
    index = bisect.bisect_right(starts, rva)-1
    if index < 0 or rva >= bounds[index][1]:
        return None
    root = roots[bounds[index]]
    spans = sorted(groups[root])
    assert all(spans[i-1][1] == spans[i][0] for i in range(1, len(spans)))
    return dict(rva=f'{root[0]:X}', length=f'{spans[-1][1]-root[0]:X}')


sys.path.insert(0, str(ROOT/'build/tools/capstone-local'))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM
from capstone.x86_const import X86_REG_RIP
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True


def refs(target):
    found = []
    for name, vs, va, rs, raw in sections:
        if name != '.text':
            continue
        # RIP-relative LEA/MOV, checked by independent instruction decoding.
        for m in re.finditer(rb'[\x48-\x4f][\x8d\x8b\x89][\x05\x0d\x15\x1d\x25\x2d\x35\x3d]', data[raw:raw+rs]):
            rva = va+m.start()
            pos = raw+m.start()
            if rva+7+struct.unpack_from('<i', data, pos+3)[0] != target:
                continue
            ins = next(decoder.disasm(data[pos:pos+15], base+rva), None)
            if ins and any(o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP and
                           ins.address+ins.size+o.mem.disp == base+target for o in ins.operands):
                found.append(dict(rva=f'{rva:X}', function=function(rva)))
    return found


result = dict(kind='EU5ButtonTextStatic20261024', exe_sha256=EXPECTED,
              tool_sha256=hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest(),
              process_reads=0, game_calls=0, launch=0, findings=[])
targets = sys.argv[1:]
if not targets:
    for word in ('buttonText',):
        start = 0
        while True:
            pos = data.find(word.encode()+b'\0', start)
            if pos < 0:
                break
            start = pos+1
            rva = rva_at(pos)
            pointers = [f'{rva_at(m.start()):X}' for m in re.finditer(re.escape(struct.pack('<Q', base+rva)), data)]
            result['findings'].append(dict(term=word, rva=f'{rva:X}', refs=refs(rva), pointer_refs=pointers))
else:
    scratch = pathlib.Path(os.environ['TEMP'])
    for target in targets:
        if target.startswith('rtti:'):
            rva = int(target[5:], 16)
            pos = off(rva+16)
            end = data.find(b'\0', pos, pos+256)
            assert end > pos
            result['findings'].append(dict(target=target, name=data[pos:end].decode('ascii')))
            continue
        if target.startswith(('field:', 'fieldlea:')):
            lea = target.startswith('fieldlea:')
            displacement = int(target.split(':')[1], 16)
            sites = {}
            for name, vs, va, rs, raw in sections:
                if name != '.text':
                    continue
                for m in re.finditer(re.escape(struct.pack('<i', displacement)), data[raw:raw+rs]):
                    if lea and not 0x3200000 <= va+m.start() < 0x32f0000:
                        continue
                    for back in range(2, 5):
                        pos = raw+m.start()-back
                        ins = next(decoder.disasm(data[pos:pos+15], base+va+m.start()-back), None)
                        if ins and ((not lea and ins.mnemonic == 'mov' and ins.operands[0].type == CS_OP_MEM and ins.operands[0].mem.disp == displacement)
                                    or (lea and ins.mnemonic == 'lea' and ins.operands[1].type == CS_OP_MEM and ins.operands[1].mem.disp == displacement)):
                            at = ins.address-base
                            sites[at] = dict(rva=f'{at:X}', function=function(at))
            result['findings'].append(dict(target=target, writes=list(sites.values())))
            continue
        if target.startswith('table:'):
            rva = int(target[6:], 16)
            table = []
            for delta in range(-32, 48, 8):
                value = struct.unpack_from('<Q', data, off(rva+delta, 8))[0]
                text = None
                try:
                    p = off(value-base)
                    end = data.find(b'\0', p, p+100)
                    candidate = data[p:end].decode('ascii') if end >= p else ''
                    if candidate and all(32 <= ord(c) < 127 for c in candidate):
                        text = candidate
                except (AssertionError, UnicodeDecodeError):
                    pass
                table.append(dict(rva=f'{rva+delta:X}', value=f'{value:X}', text=text))
            result['findings'].append(dict(target=target, table=table))
            continue
        if target.startswith('vt:'):
            rva = int(target[3:], 16)
            result['findings'].append(dict(target=target, slots=[dict(slot=f'{delta:X}',
                function=function(struct.unpack_from('<Q', data, off(rva+delta, 8))[0]-base),
                rva=f'{struct.unpack_from("<Q", data, off(rva+delta, 8))[0]-base:X}') for delta in range(0, 0x288, 8)]))
            continue
        if target.startswith('xref:'):
            rva = int(target[5:], 16)
            result['findings'].append(dict(target=target, nearby_refs=[dict(rva=f'{rva+delta:X}', refs=refs(rva+delta))
                                        for delta in (-16, -8, 0, 8, 16)]))
            continue
        leaf = target.startswith('leaf:')
        rva = int(target[5:] if leaf else target, 16)
        fn = function(rva)
        if leaf and fn is None:
            instructions = []
            for ins in decoder.disasm(data[off(rva):off(rva)+64], base+rva):
                instructions.append(ins)
                if ins.mnemonic == 'ret':
                    break
            assert instructions[-1].mnemonic == 'ret'
            fn = dict(rva=f'{rva:X}', length=f'{sum(i.size for i in instructions):X}', bound='leaf through first ret, max64')
        assert fn
        start, size = int(fn['rva'], 16), int(fn['length'], 16)
        assert 0 < size <= 0x20000
        block = data[off(start, size):off(start, size)+size]
        code = list(decoder.disasm(block, base+start))
        path = scratch/f'eu5-buttontext-{start:X}-20261024-instructions.txt'
        path.write_text('\n'.join(f'{i.address-base:X} {i.mnemonic} {i.op_str}' for i in code)+'\n', encoding='utf-8')
        calls = [f'{i.operands[0].imm-base:X}' for i in code if i.mnemonic == 'call' and i.operands[0].type == CS_OP_IMM]
        result['findings'].append(dict(target=target, function=fn, calls=calls, instructions=str(path),
                                      instructions_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                                      decoded_bytes=sum(i.size for i in code), function_bytes=size,
                                      linear_decode_complete=sum(i.size for i in code)==size))
assert hashlib.sha256(EXE.read_bytes()).hexdigest().upper() == EXPECTED
dest = ROOT/'build/reports'/('buttontext-static-'+('-'.join(targets).replace(':', '-') or 'discovery')+'-20261024.json')
dest.write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
print(json.dumps(result, indent=2))
