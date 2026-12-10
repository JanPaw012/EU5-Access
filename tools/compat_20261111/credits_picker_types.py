"""Resolve only RTTI metadata for types observed by the Credits metadata probe."""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes

runtime = ROOT / 'build/reports/compat-credits-metadata-probe-v2-runtime-20261111-084151-8696035.json'
raw = runtime.read_bytes()
observed = json.loads(raw)
require(observed['kind'] == 'EU5DB67CreditsPickerMetadata' and observed['status'] == 'metadata_observed', 'RUNTIME_KIND')
require(observed['pid'] == 47740 and observed['creation'] == 134388383042308989, 'RUNTIME_SESSION')
require(observed['game_calls'] == 0 and observed['private_payload_reads'] == 0 and not observed['action_ready'], 'RUNTIME_SCOPE')
data = EXE.read_bytes()
require(sha_bytes(data) == EXPECTED, 'EXE_HASH')
pe = PE(data)
roles = {'public_text_material': {int(t['material_vt_rva'], 16) for t in observed['texts']},
         'omitted_node_type_only': {int(observed['first_omitted_vt_rva'], 16)},
         'queue_allocator': {int(observed['queue']['allocator_vt_rva'], 16)}}
rows = []
for role, tables in roles.items():
    for vt in sorted(tables):
        require(vt != 0 and vt % 8 == 0, 'VT')
        col = pe.fields(vt - 8, '<Q')[0] - pe.base
        signature, offset, cd, td, hierarchy, own = pe.fields(col, '<IIIIII')
        require(signature == 1 and offset == 0 and cd == 0 and own == col, 'PRIMARY_COL')
        rows.append(dict(role=role, vtable_rva=f'{vt:X}', name=pe.type_name(td),
                         col_rva=f'{col:X}', type_descriptor_rva=f'{td:X}', hierarchy=pe.hierarchy(hierarchy)))
require(sha_bytes(EXE.read_bytes()) == EXPECTED and runtime.read_bytes() == raw, 'FINAL_IDENTITY')
destination = ROOT / 'build/reports/compat-credits-picker-types-20261111.json'
require(not destination.exists(), 'REPORT_EXISTS')
destination.write_text(json.dumps(dict(exe_sha256=EXPECTED, runtime_path=str(runtime.relative_to(ROOT)),
    runtime_sha256=sha_bytes(raw), types=rows, game_calls=0, process_reads=0, bodies_in_workspace=False,
    proof='PE_RTTI_metadata_only_not_Ghidra_or_native_admission'), indent=2) + '\n', encoding='utf-8')
print(json.dumps(dict(report=str(destination), types=[dict(role=r['role'], name=r['name'], vtable_rva=r['vtable_rva']) for r in rows])))
