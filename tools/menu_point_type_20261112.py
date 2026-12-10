"""Resolve PE RTTI/slots only for the unknown type measured in the menu probe."""
import json
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes

runtime = ROOT / 'build/reports/menu-point-probe-runtime-20261112-145914-4323935.json'
raw = runtime.read_bytes()
r = json.loads(raw)
require(r['pid'] == 2396 and r['creation'] == 134389686193178358 and r['identity'], 'RUNTIME_IDENTITY')
require(r['game_calls'] == r['private_payload_reads'] == 0 and not r['text_logged'], 'RUNTIME_SCOPE')
vt = int(r['surfaces'][2]['vt_rva'], 16)
data = EXE.read_bytes()
require(sha_bytes(data) == EXPECTED, 'EXE_HASH')
p = PE(data)
col = p.fields(vt-8, '<Q')[0] - p.base
sig, offset, cd, td, hierarchy, own = p.fields(col, '<IIIIII')
require(sig == 1 and offset == cd == 0 and own == col, 'PRIMARY_COL')
result = dict(exe_sha256=EXPECTED, runtime_sha256=sha_bytes(raw), vtable_rva=f'{vt:X}', name=p.type_name(td),
              hierarchy=p.hierarchy(hierarchy), methods={f'{slot:X}':f'{p.fields(vt+slot, "<Q")[0]-p.base:X}' for slot in (0x58,0x68,0x108,0x110)},
              proof='PE_RTTI_only_not_native_admission', process_reads=0, game_calls=0)
require(sha_bytes(EXE.read_bytes()) == EXPECTED and runtime.read_bytes() == raw, 'FINAL_IDENTITY')
dest = ROOT / 'build/reports/menu-point-type-20261112.json'
require(not dest.exists(), 'REPORT_EXISTS')
dest.write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
print(json.dumps(result))
