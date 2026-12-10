"""Map own Core globals from the exact IR object; never maps game symbols."""
import hashlib
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compat_pe_20261111 import PE

root = Path(__file__).resolve().parent.parent
core = root / 'build/EU5AccessCoreDB67Stage.dll'
obj = root / 'build/core-map-20261112/141922-8095502/core.obj'
expected = 'D72F19392A8EBBF0991D41341766212E94244D1BA41637E12F59C2CF9238E111'
data, raw = core.read_bytes(), obj.read_bytes()
assert hashlib.sha256(data).hexdigest().upper() == expected
pe = PE(data)
_, count, _, table, nsym, optional, _ = struct.unpack_from('<HHIIIHH', raw)
strings = table + 18 * nsym
sections = []
for i in range(count):
    at = 20 + optional + i * 40
    size, start, rel, _, nrel = struct.unpack_from('<IIIIH', raw, at + 16)
    sections.append(dict(name=raw[at:at+8].split(b'\0')[0].decode(), size=size, raw=start, reloc=rel, nrel=nrel))
symbols = {}
i = 0
while i < nsym:
    at = table + i * 18
    name = raw[at:at+8]
    if name[:4] == bytes(4):
        offset = struct.unpack_from('<I', name, 4)[0]
        name = raw[strings+offset:raw.index(b'\0', strings+offset)]
    else:
        name = name.split(b'\0')[0]
    value, section, typ, storage, aux = struct.unpack_from('<IhHBB', raw, at+8)
    symbols[i] = dict(name=name.decode(), value=value, section=section)
    i += 1 + aux
entry = next(s for s in symbols.values() if s['name'] == 'EU5AccessAutoRun')
export, _ = pe.directories[0]
nname, functions, names, ordinals = pe.fields(export+24, '<IIII')
entry_rva = None
for i in range(nname):
    if pe.string(pe.fields(names+4*i, '<I')[0]) == 'EU5AccessAutoRun':
        ordinal = pe.fields(ordinals+2*i, '<H')[0]
        entry_rva = pe.fields(functions+4*ordinal, '<I')[0]
assert entry_rva is not None
text = sections[entry['section']-1]
assert text['name'] == '.text'
delta = entry_rva - entry['value']
original = raw[text['raw']:text['raw']+text['size']]
linked = data[pe.raw(delta, len(original)):pe.raw(delta, len(original))+len(original)]
skip = set()
relocs = []
for i in range(text['nrel']):
    offset, index, kind = struct.unpack_from('<IIH', raw, text['reloc']+10*i)
    assert kind in (1, 2, 3, 4, 5, 6, 7, 8, 9, 11)  # 11: SECREL/TLS offset32
    skip.update(range(offset, offset + (8 if kind == 1 else 4)))
    relocs.append((offset, symbols[index], kind))
assert all(a == b for i, (a, b) in enumerate(zip(original, linked)) if i not in skip), 'NON_RELOCATION_CODE_CHANGED'
wanted = {'s67t_job','s67t_hook','s67t_failed','s67t_serial','s67t_hwnd','s67t_thread','s67t_message',
          's67_actions_disabled','s67_job_live','s67_actor_phase','last_input_tick'}
mapped = {}
for offset, symbol, kind in relocs:
    if symbol['name'] not in wanted:
        continue
    assert 4 <= kind <= 9
    addend = struct.unpack_from('<i', original, offset)[0]
    displacement = struct.unpack_from('<i', linked, offset)[0]
    rva = delta + offset + 4 + kind - 4 + displacement - addend
    previous = mapped.setdefault(symbol['name'], rva)
    assert previous == rva, (symbol['name'], hex(previous), hex(rva))
assert wanted == set(mapped), wanted - set(mapped)
report = dict(core_sha256=expected, object_sha256=hashlib.sha256(raw).hexdigest().upper(),
              code_non_relocation_bytes_identical=True, code_size=len(original), relocations=len(relocs),
              symbols={name:f'{rva:X}' for name,rva in sorted(mapped.items())},
              game_contacted=False, installed=False)
destination = root / 'build/reports/tester-core-symbols-d72f-20261112.json'
destination.write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
print(json.dumps(report))
