"""Bounded instruction leads for the declared playset collections, not ABI proof."""
import json
import sys
from compat_pe_20261111 import EXE,EXPECTED,ROOT,PE,require,sha_bytes,instruction_anchors
data=EXE.read_bytes();require(sha_bytes(data)==EXPECTED,'EXE_HASH');p=PE(data)
anchors=instruction_anchors(p,['GetGameOrderedDlcs','ModifiableMods'])
from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_MEM
from capstone.x86_const import X86_REG_RIP
decoder=Cs(CS_ARCH_X86,CS_MODE_64);decoder.detail=True;rows=[];targets=[]
for ref in anchors['references']:
    at=int(ref['instruction_rva'],16)+7;candidate=None
    for ins in decoder.disasm(data[p.raw(at,512):p.raw(at,512)+512],p.base+at):
        if ins.mnemonic=='lea' and len(ins.operands)==2 and ins.reg_name(ins.operands[0].reg) in ('rdx','r8'):
            mem=ins.operands[1]
            if mem.type==CS_OP_MEM and mem.mem.base==X86_REG_RIP:
                rva=ins.address+ins.size+mem.mem.disp-p.base
                if p.executable(rva):
                    function=p.function_range(rva)
                    if function is None:
                        size=0
                        for leaf in decoder.disasm(data[p.raw(rva,128):p.raw(rva,128)+128],p.base+rva):
                            size+=leaf.size
                            if leaf.mnemonic in ('ret','jmp'):
                                function=dict(begin_rva=f'{rva:X}',bytes=size,target_is_begin=True,basis='registered_entry_straight_line_leaf');break
                            require(leaf.mnemonic in ('mov','lea','xor','add','sub','nop') and size<64,'LEAF_REQUIRES_CONTROL_FLOW_REVIEW:'+leaf.mnemonic)
                    candidate=dict(instruction_rva=f'{ins.address-p.base:X}',wrapper_rva=f'{rva:X}',range=function);break
    row=dict(names=ref['seed_names'],registration=ref['pdata'],candidate=candidate);rows.append(row)
    if candidate and candidate['range'] and candidate['range']['target_is_begin'] and candidate['range']['bytes']<=65536:
        f=candidate['range'];targets.append(f"{candidate['wrapper_rva']}:{f['bytes']:X}:ModsCatalog_{ref['seed_names'][0]}")
require(len(rows)==2 and len(targets)==2,'UNIQUE_CATALOG_LEADS:'+json.dumps(rows))
require(sha_bytes(EXE.read_bytes())==EXPECTED,'FINAL_EXE_HASH')
out=ROOT/'build/reports/mods-db67-catalog-leads-20261113.json';dest=ROOT/'build/reports/mods-db67-playset-getter-targets-20261113.txt'
require(not out.exists() and not dest.exists(),'OUTPUT_EXISTS')
out.write_text(json.dumps(dict(exe_sha256=EXPECTED,source='Capstone registration candidates',rows=rows,game_calls=0),indent=2)+'\n',encoding='utf-8')
dest.write_text('\n'.join(targets)+'\n',encoding='ascii');print(json.dumps(rows))
