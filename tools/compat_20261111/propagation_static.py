from pathlib import Path
import sys,json,struct
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools'))
from compat_pe_20261111 import PE,EXE,EXPECTED,require,sha_bytes
sys.path.insert(0,str(root/'build/tools/capstone-local'))
import capstone
require(Path(capstone.__file__).resolve().is_relative_to((root/'build/tools/capstone-local').resolve()),'CAPSTONE_ORIGIN')
from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_MEM,CS_OP_IMM
from capstone.x86_const import X86_REG_RIP
blob=EXE.read_bytes();require(sha_bytes(blob)==EXPECTED,'EXE_HASH');pe=PE(blob)
decoder=Cs(CS_ARCH_X86,CS_MODE_64);decoder.detail=True
result={'exe_sha256':EXPECTED,'functions':[],'types':{}}
for rva in (0xEC919B0,0xED18470):result['types'][f'{rva:X}']=pe.type_name(rva)
for start in (0xA0B9BB0,0xA0B3930,0xA0B8210,0xA0B8350):
 p=pe.function_range(start);require(p is not None,'FUNCTION_BOUND');end=int(p['end_rva'],16);require(0<end-start<0x4000,'SIZE')
 instructions=list(decoder.disasm(blob[pe.raw(start,end-start):pe.raw(start,end-start)+end-start],pe.base+start))
 require(instructions and instructions[-1].address+instructions[-1].size==pe.base+end,'DECODE_COMPLETE')
 calls=[];memory=[];branches=[];setups=[]
 for ins_index,ins in enumerate(instructions):
  at=f'{ins.address-pe.base:X}'
  if ins.mnemonic=='call' and ('0x240' in ins.op_str or (start==0xA0B3930 and ins.operands[0].type==CS_OP_IMM)):
   setups.append([{'at':f'{j.address-pe.base:X}','mnemonic':j.mnemonic,'operand':j.op_str} for j in instructions[max(0,ins_index-7):ins_index+1]])
  if ins.mnemonic in ('call','jmp'):
   if ins.operands and ins.operands[0].type==CS_OP_IMM:
    target=ins.operands[0].imm-pe.base;calls.append({'at':at,'kind':ins.mnemonic,'target':f'{target:X}','pdata':pe.function_range(target)})
   elif ins.mnemonic=='call':calls.append({'at':at,'kind':ins.mnemonic,'operand':ins.op_str})
  for op in ins.operands:
   if op.type==CS_OP_MEM and op.mem.base!=X86_REG_RIP and decoder.reg_name(op.mem.base) not in ('rsp','rbp'):
    memory.append({'at':at,'mnemonic':ins.mnemonic,'operand':ins.op_str,'width':op.size})
  if ins.mnemonic.startswith('j') or ins.mnemonic=='ret':branches.append({'at':at,'mnemonic':ins.mnemonic,'operand':ins.op_str})
 result['functions'].append({'start':f'{start:X}','end':f'{end:X}','bytes':end-start,'calls':calls,'memory_witnesses':memory,'branches':branches,'argument_witnesses':setups})
rtti=[]
for vt in (0xCCF7358,0xCCF8A08,0xCCF6618,0xCCF5D18,0xCCF4A68,0xCECD488):
 col=pe.fields(vt-8,'<Q')[0]-pe.base
 sig,offset,cd,td,chd,own=pe.fields(col,'<IIIIII')
 require(sig==1 and offset==0 and cd==0 and own==col,'RTTI_COL')
 hierarchy=pe.hierarchy(chd)
 push=[b for b in hierarchy['bases'] if b['name']=='.?AVCPdxGuiPushButton@@']
 require((len(push)==1 and push[0]['pmd']==[0,-1,0]) if vt==0xCCF7358 else not push,'PUSH_RTTI')
 rtti.append({'vtable_rva':f'{vt:X}','col_rva':f'{col:X}','hierarchy_rva':f'{chd:X}','type':pe.type_name(td),'pushbutton_bases':push})
result['rtti']=rtti
require(sha_bytes(EXE.read_bytes())==EXPECTED,'EXE_CHANGED')
summary={'exe_sha256':EXPECTED,'capstone_path':str(Path(capstone.__file__).resolve()),'types':result['types'],'rtti':rtti,'functions':[{'start':f['start'],'end':f['end'],'argument_witnesses':f['argument_witnesses']} for f in result['functions']]}
(root/'build/reports/compat-propagation-static-20261111.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'status':'PASS','rtti':rtti,'functions':[(f['start'],f['end']) for f in result['functions']]},indent=2))