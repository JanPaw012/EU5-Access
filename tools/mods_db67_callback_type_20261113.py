"""Verify only the callback RTTI and methods observed by the bounded probe."""
import json
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes
sample=ROOT/'build/reports/mods-probe-runtime-20261113-060631-8454814.json'
raw=sample.read_bytes();r=json.loads(raw)
require(r['identity'] and r['complete'] and r['pid']==21056 and r['creation']==134390232338675812,'SAMPLE')
require(r['game_calls']==r['private_payload_reads']==0 and not r['action_ready'],'SCOPE')
data=EXE.read_bytes();require(sha_bytes(data)==EXPECTED,'EXE_HASH');p=PE(data);rows=[]
for vt in sorted({int(b['callback']['callable_vt_rva'],16) for b in r['buttons']}):
    col=p.fields(vt-8,'<Q')[0]-p.base
    sig,offset,cd,td,hierarchy,own=p.fields(col,'<IIIIII')
    require(sig==1 and offset==cd==0 and own==col,'PRIMARY_COL')
    methods={f'{slot:X}':f'{p.fields(vt+slot,"<Q")[0]-p.base:X}' for slot in (0,8,0x10,0x18,0x20)}
    rows.append(dict(vtable_rva=f'{vt:X}',name=p.type_name(td),hierarchy=p.hierarchy(hierarchy),methods=methods))
require(sha_bytes(EXE.read_bytes())==EXPECTED and sample.read_bytes()==raw,'FINAL_IDENTITY')
out=ROOT/'build/reports/mods-db67-callback-type-20261113.json';require(not out.exists(),'OUTPUT_EXISTS')
out.write_text(json.dumps(dict(exe_sha256=EXPECTED,sample_sha256=sha_bytes(raw),types=rows,
    proof='PE_RTTI_only',runtime_admission=False),indent=2)+'\n',encoding='utf-8')
print(json.dumps([dict(name=r['name'],vtable_rva=r['vtable_rva'],methods=r['methods']) for r in rows]))
