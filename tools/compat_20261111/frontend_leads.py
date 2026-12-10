"""DB67 frontend singleton leads: bounded PE metadata, never runtime admission."""
from pathlib import Path
import datetime, hashlib, json, struct, sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from compat_pe_20261111 import PE, ROOT, EXE, EXPECTED, require, sha_bytes, hexv
sys.path.insert(0, str(ROOT/'build/tools/capstone-local'))
import capstone
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM, CS_AC_WRITE
from capstone.x86_const import X86_REG_RIP
require(Path(capstone.__file__).resolve().is_relative_to(ROOT/'build/tools/capstone-local'), 'CAPSTONE_ORIGIN')
data=EXE.read_bytes(); require(sha_bytes(data)==EXPECTED, 'EXE_CHANGED')
pe=PE(data); decoder=Cs(CS_ARCH_X86, CS_MODE_64); decoder.detail=True
wanted={0x78C52E0:'FrontendIdlerCtor',0x1BC520:'InterfaceApplicationCtor'}
callers={}; functions={}
for section in pe.sections:
    if not section['characteristics'] & 0x20000000: continue
    begin,end=section['raw_offset'],section['raw_offset']+section['raw_size']
    pos=min((v for v in (data.find(b'\xe8',begin,end),data.find(b'\xe9',begin,end)) if v>=0),default=-1)
    while pos>=0 and pos+5<=end:
        rva=section['rva']+pos-begin
        target=rva+5+struct.unpack_from('<i',data,pos+1)[0]
        if target in wanted:
            bounds=pe.function_range(rva)
            if bounds:
                start=int(bounds['begin_rva'],16);stop=int(bounds['end_rva'],16)
                require(stop-start<=65536,'CALLER_BOUND')
                if start not in functions:
                    raw=pe.raw(start,stop-start)
                    instructions=list(decoder.disasm(data[raw:raw+stop-start],pe.base+start))
                    require(sum(x.size for x in instructions)==stop-start,'DECODE_BOUND')
                    functions[start]=instructions
                hit=next((x for x in functions[start] if x.address==pe.base+rva),None)
                if hit and hit.mnemonic in ('call','jmp') and len(hit.operands)==1 and hit.operands[0].type==CS_OP_IMM and hit.operands[0].imm==pe.base+target:
                    callers.setdefault(start,[]).append({'instruction_rva':hexv(rva),'target_rva':hexv(target),'target_role':wanted[target],'kind':hit.mnemonic})
        pos=min((v for v in (data.find(b'\xe8',pos+1,end),data.find(b'\xe9',pos+1,end)) if v>=0),default=-1)
rows=[]
for start,sites in sorted(callers.items()):
    references=[]
    for ins in functions[start]:
        for op in ins.operands:
            if op.type==CS_OP_MEM and op.mem.base==X86_REG_RIP:
                at=ins.address+ins.size+op.mem.disp-pe.base
                if any(s['rva']<=at<s['rva']+s['virtual_size'] and s['characteristics']&0x80000000 for s in pe.sections):
                    references.append({'instruction_rva':hexv(ins.address-pe.base),'global_rva':hexv(at),'width':op.size,'write':bool(op.access&CS_AC_WRITE)})
    rows.append({'caller':pe.function_range(start),'ctor_calls':sites,'writable_references':references})
require(sha_bytes(EXE.read_bytes())==EXPECTED,'EXE_CHANGED_AFTER')
report={'kind':'DB67FrontendSingletonLeads','created_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'exe_sha256':EXPECTED,'script_sha256':sha_bytes(Path(__file__).read_bytes()),'source':'PE_and_aligned_Capstone_not_runtime','game_calls':0,'process_reads':0,'runtime_admission':False,'callers':rows}
out=ROOT/'build/reports/compat-frontend-leads-20261111.json'
out.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'report':str(out),'callers':rows}))