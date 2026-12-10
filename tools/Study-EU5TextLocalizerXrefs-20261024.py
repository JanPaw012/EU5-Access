"""Static localization xrefs; reuse reviewed PE helpers without their CLI.
Outputs only metadata; no process access, game invocation, or game-body copy.
"""
import ast
import hashlib
import json
import pathlib
import os
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
helper = ROOT/'tools/Study-EU5ButtonTextStatic-20261024.py'
parsed = ast.parse(helper.read_text(encoding='utf-8-sig'))
prefix = []
for node in parsed.body:
    if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'result' for t in node.targets):
        break
    prefix.append(node)
else:
    raise ValueError('helper CLI boundary missing')
ns = {'__file__': str(helper), '__name__': 'reviewed_pe_helpers'}
exec(compile(ast.Module(body=prefix, type_ignores=[]), str(helper), 'exec'), ns)
data, base = ns['data'], ns['base']
out = dict(kind='EU5TextLocalizerXrefs20261024', tool_sha256=hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest(),
           helper_sha256=hashlib.sha256(helper.read_bytes()).hexdigest(), exe_sha256=ns['EXPECTED'], findings=[])
for target in sys.argv[1:]:
    if target.startswith('site:'):
        at = int(target[5:],16)
        pos = ns['off'](at, 160)
        code = list(ns['decoder'].disasm(data[pos:pos+160],base+at))
        path = pathlib.Path(os.environ['TEMP'])/f'eu5-textlocal-site-{at:X}-20261024.txt'
        path.write_text('\n'.join(f'{i.address-base:X} {i.mnemonic} {i.op_str}' for i in code)+'\n',encoding='utf-8')
        out['findings'].append(dict(target=target,instructions=str(path),sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    elif target.startswith('imm:'):
        value = int(target[4:], 16)
        found = {}
        for name, vs, va, rs, raw in ns['sections']:
            if name != '.text':
                continue
            for m in re.finditer(re.escape(struct.pack('<I', value)), data[raw:raw+rs]):
                for back in range(1, 8):
                    pos, at = raw+m.start()-back, va+m.start()-back
                    ins = next(ns['decoder'].disasm(data[pos:pos+15], base+at), None)
                    if ins and ins.mnemonic in ('mov', 'cmp', 'sub') and any(o.type == ns['CS_OP_IMM'] and o.imm == value for o in ins.operands):
                        found[at] = dict(rva=f'{at:X}', mnemonic=ins.mnemonic, function=ns['function'](at))
        out['findings'].append(dict(target=target, candidate_sites=list(found.values())))
    elif target.startswith('string:'):
        term = target[7:]
        found = []
        for m in re.finditer(re.escape(term.encode()+b'\0'), data):
            rva = ns['rva_at'](m.start())
            pointers = [f"{ns['rva_at'](p.start()):X}" for p in re.finditer(re.escape(struct.pack('<Q', base+rva)), data)]
            found.append(dict(rva=f'{rva:X}', pointers=pointers, code_refs=ns['refs'](rva)))
        out['findings'].append(dict(target=target, matches=found))
    else:
        rva = int(target, 16)
        sites = []
        for name, vs, va, rs, raw in ns['sections']:
            if name != '.text':
                continue
            for m in re.finditer(rb'\xe8....', data[raw:raw+rs], re.DOTALL):
                pos = raw+m.start()
                at = va+m.start()
                if at+5+struct.unpack_from('<i', data, pos+1)[0] == rva:
                    sites.append(dict(rva=f'{at:X}', function=ns['function'](at)))
        out['findings'].append(dict(target=target, candidate_call_sites=sites))
assert hashlib.sha256(ns['EXE'].read_bytes()).hexdigest().upper() == ns['EXPECTED']
dest = ROOT/'build/reports'/('text-localizer-xrefs-'+('-'.join(sys.argv[1:]).replace(':','-'))+'-20261024.json')
dest.write_text(json.dumps(out, indent=2)+'\n', encoding='utf-8')
print(json.dumps(out, indent=2))
