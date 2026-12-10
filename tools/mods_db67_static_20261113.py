"""Read-only DB67 model RTTI and bounded registration leads for Mods/DLC.

No game body export, process access, execution or DLL admission. Uses the
existing exact-build PE and Capstone metadata survey; Ghidra is separate.
"""
import json
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes, instruction_anchors
from derive_eu5_gui_types import derive

dest = ROOT / 'build/reports/mods-db67-static-20261113.json'
targets = ROOT / 'build/reports/mods-db67-registration-targets-20261113.txt'
require(not dest.exists() and not targets.exists(), 'OUTPUT_EXISTS')
types = derive(EXE, roles={
    'frontend': '.?AVCFrontEndMainView@@',
    'mods': '.?AVCModsGui@NPdxModsGui@@',
})
require(types['status'] == 'candidate_only' and types['sha256_before'] == EXPECTED, 'RTTI_CANDIDATES:'+str(types['refusals']))
data = EXE.read_bytes()
require(sha_bytes(data) == EXPECTED, 'EXE_HASH')
p = PE(data)
anchors = instruction_anchors(p, ['ToggleOpenMods', 'ToggleOpenDLCs', 'IsModsOpen',
    'SelectedPlaysetId', 'LocalMods', 'ModifiablePlaysets', 'SelectedPlayset',
    'ActivePlayset', 'GetActivePlaysetDropdownIndex', 'GetSearchString', 'ClearSearchString'])
require(sha_bytes(EXE.read_bytes()) == EXPECTED, 'FINAL_EXE_HASH')
result = dict(kind='EU5DB67ModsStaticLeads', exe_sha256=EXPECTED,
    types=types, registrations=anchors, process_reads=0, game_calls=0,
    code_body_export_bytes=0, runtime_admission=False,
    tool_sha256=sha_bytes(__import__('pathlib').Path(__file__).read_bytes()))
rows = []
for row in anchors['functions']:
    f = row['pdata']
    if row['decoded'] and f['bytes'] <= 65536:
        names = sorted({name for r in anchors['references'] if r['pdata'] == f for name in r['seed_names']})
        rows.append(f"{f['begin_rva']}:{f['bytes']:X}:ModsRegistration_{'_'.join(names)}")
dest.write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
targets.write_text('\n'.join(rows)+'\n', encoding='ascii')
print(json.dumps(dict(status='static_candidates_only', references=anchors['reference_count'],
    registrations=len(rows), types={r['role']:r['primary_vtable_rva'] for r in types['types']},
    report=str(dest), targets=str(targets))))
