"""Hash-pinned, metadata-only study of DB67 menu/Credits activation.

No game launch, process reads, game module imports, native calls or code-body
exports. Instruction interpretation remains static evidence only.
"""
from __future__ import annotations
import argparse
import collections
import datetime
import json
from pathlib import Path
import re
import struct
import sys
from compat_pe_20261111 import PE, ROOT, EXE, EXPECTED, require, sha_bytes, hexv

FUNCTIONS = [
    ('local_rect_to_screen',0x30DC670,0x90C5500,None),
    ('screen_point_to_local',0x30DC420,0x90C5340,None),
    ('widget_origin',0x30DC300,0x90C50E0,None),
    ('widget_pick_at_local_point',0x30DE7A0,0x90C9400,None),
    ('screen_point_picker_wrapper',None,0x90C8FE0,None),
    ('alternate_picker_not_nativepick',None,0x90C90C0,None),
    ('native_input_modifier_mask',0xBA4760,0x47ADA40,None),
    ('button_action_lists',0x328F3F0,0xA0B2FB0,None),
    ('button_event_blocked',0x32921B0,0xA0B7BF0,0xA0B7E50),
    ('widget_base_event',None,0x90C9B60,None),
    ('button_primary_event',0x3291E20,0xA0B7AD0,None),
    ('uber_button_press',0xDB4560,0x73DE750,None),
    ('uber_button_release',0xDB4CF0,0x73DE9A0,None),
    ('base_button_press',None,0xA0B8210,None),
    ('base_button_release',0x3292520,0xA0B8350,None),
    ('action_manager_press',0xCDE2C0,0x6BF85D0,None),
    ('action_manager_release',0xCDE5A0,0x6BF8870,None),
    ('action_manager_invoke',0xCDE690,0x6BF8A30,None),
    ('context_current_getter',0x31A09C0,0x5AB76E0,None),
    ('context_process_pointer_event',0x3134BA0,0x5B9F740,None),
    ('context_remove_widget',None,0x5B9CA00,None),
    ('context_focus_transition',None,0x5B9D9B0,None),
    ('bound_action_possible',0xDB8070,0x7341C10,None),
    ('bound_action_valid',0xDB80E0,0x7341C30,None),
    ('bound_action_execute',0xDB8390,0x7341F30,None),
]
OLD_SOURCES = [
    'docs/aktywacja-menu-ghidra-20261001.md',
    'docs/stan-ok-i-warstwy-ghidra-20261001.md',
    'build/reports/menu-activation-ghidra-conditions-20261001.txt',
    'build/reports/tool-dialog-ghidra-picking-20261001.txt',
    'build/reports/tool-dialog-ghidra-activation-20261001.txt',
    'build/reports/menu-activation-ghidra-bound-model-20261001.txt',
]
GHIDRA_DEFAULT = (Path.home() / 'AppData/Local/Temp/eu5-ghidra-static' / 'compat-db67-20261111-021315-8420513ffe0f4189b589c5aaeee362e4/targets.txt')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,default=EXE)
    parser.add_argument('--out',type=Path,default=ROOT/'build/reports/compat-action-20261111.json')
    parser.add_argument('--ghidra',type=Path,action='append',default=[])
    args=parser.parse_args()
    before=args.exe.stat();data=args.exe.read_bytes()
    require(sha_bytes(data)==EXPECTED,'EXE_HASH')
    pe=PE(data)
    local=(ROOT/'build/tools/capstone-local').resolve();sys.path.insert(0,str(local))
    import capstone
    from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_MEM,CS_OP_IMM,CS_OP_REG,CS_AC_WRITE
    from capstone.x86_const import X86_REG_RIP,X86_REG_RSP,X86_REG_RBP
    require(Path(capstone.__file__).resolve().is_relative_to(local),'CAPSTONE_ORIGIN')
    decoder=Cs(CS_ARCH_X86,CS_MODE_64);decoder.detail=True
    decoded={};records=[]
    for role,old,start,bound in FUNCTIONS:
        pdata=pe.function_range(start)
        require(pdata is not None or bound is not None,'FUNCTION_BOUND')
        end=bound or int(pdata['end_rva'],16)
        require(0<end-start<=32768,'FUNCTION_SIZE')
        offset=pe.raw(start,end-start)
        instructions=list(decoder.disasm(data[offset:offset+end-start],pe.base+start))
        require(sum(i.size for i in instructions)==end-start,'FUNCTION_DECODE_'+hexv(start))
        decoded[start]=instructions
        fields=collections.Counter();rip=collections.defaultdict(set);calls=[];virtual=[]
        for ins in instructions:
            for op in ins.operands:
                if op.type==CS_OP_MEM:
                    if op.mem.base==X86_REG_RIP:
                        target=ins.address+ins.size+op.mem.disp-pe.base
                        if 0<=target<pe.image_size:rip[hexv(target)].add('write' if op.access&CS_AC_WRITE else 'read_or_address')
                    elif op.mem.base not in (X86_REG_RSP,X86_REG_RBP) and op.mem.base and 0<=op.mem.disp<=0x1000:
                        fields[(ins.reg_name(op.mem.base),hexv(op.mem.disp),op.size,'write' if op.access&CS_AC_WRITE else 'read_or_address')]+=1
                if ins.mnemonic in ('call','jmp'):
                    if op.type==CS_OP_IMM:
                        target=op.imm-pe.base
                        if pe.executable(target) and not start<=target<end:
                            calls.append(dict(at=hexv(ins.address-pe.base),target=hexv(target),kind='direct_call' if ins.mnemonic=='call' else 'tail_or_external_branch',pdata=pe.function_range(target)))
                    elif op.type==CS_OP_MEM and op.mem.base!=X86_REG_RIP and 0<=op.mem.disp<=0x400:
                        virtual.append(dict(at=hexv(ins.address-pe.base),slot_offset=hexv(op.mem.disp),base_register=ins.reg_name(op.mem.base)))
        records.append(dict(role=role,historical_rva=hexv(old) if old is not None else None,rva=hexv(start),pdata=pdata,
            analysis_end_rva=hexv(end),exact_end_from_pdata=bound is None,instruction_count=len(instructions),
            field_shapes=[dict(base=k[0],offset=k[1],width=k[2],access=k[3],count=v) for k,v in sorted(fields.items())],
            rip_targets=[dict(rva=k,access=sorted(v)) for k,v in sorted(rip.items(),key=lambda x:int(x[0],16))],
            calls=calls,virtual_call_slots=virtual,proof='static_semantic_correspondence_not_runtime_admission'))
    def witnesses(function,offset,width=None):
        result=[]
        for ins in decoded[function]:
            for op in ins.operands:
                if op.type==CS_OP_MEM and op.mem.base not in (X86_REG_RIP,X86_REG_RSP,X86_REG_RBP) and op.mem.disp==offset and (width is None or op.size==width):
                    result.append(dict(instruction_rva=hexv(ins.address-pe.base),base_register=ins.reg_name(op.mem.base),field_offset=hexv(offset),width=op.size))
        require(result,'FIELD_WITNESS_'+hexv(function)+'_'+hexv(offset))
        return result
    button_vtable=0xCCF7358
    slot_targets={0x68:0xA0B7AD0,0x108:0x73DE750,0x110:0x73DE9A0}
    for slot,target in slot_targets.items():require(pe.fields(button_vtable+slot,'<Q')[0]==pe.base+target,'BUTTON_SLOT')
    model=pe.locate_type('.?AVCPdxGuiUberButtonClickAction@@')
    require(model['unique_primary_anchor'] and model['primary_vtable_rvas']==['CCEE658'],'ACTION_MODEL_RTTI')
    model_slots={0x80:0x7341C10,0x90:0x7341C30,0x98:0x7341D00,0xD8:0x274C80,0xE0:0x274C90,0xE8:0x7341F30}
    for slot,target in model_slots.items():require(pe.fields(0xCCEE658+slot,'<Q')[0]==pe.base+target,'MODEL_SLOT')
    observations=[
      dict(subject='button_action_groups',evidence=witnesses(0xA0B8210,0x468,8)+witnesses(0xA0B8210,0x2C8,8)+sum([witnesses(0xA0B8350,o,8) for o in (0x508,0x2E8,0x3C8,0x308)],[]),conclusion='All six active Button list bases move by -8, including press468/2C8, release508/2E8 and click3C8/308. Group record stride48 and callback+40/virtual10 remain in A0B2FB0.'),
      dict(subject='rect_and_picker',evidence=witnesses(0x90C5500,0x118,4)+witnesses(0x90C5340,0x11C,4)+witnesses(0x90C9400,0x154,4)+witnesses(0x90C9400,0x104,4),conclusion='Complete Ghidra3 and independent instructions agree on public NativeRect three-argument wrappers and NativePick five-argument ordering. Shared internal helper90C50E0 now composes an input point; do not port old two-argument origin helper ABI merely from correspondence. Picker preserves reverse children, hidden state, material predicate and layer mask.'),
      dict(subject='historic_tick_name_correction',evidence=witnesses(0x47ADA40,0x178,8),conclusion='47ADA40 queries input backend global FABFF30 +178 virtual20/30/28, combining boolean results into bits1/2/4. It is not a clock. Old BA4760 callsites occupy the analogous position, but old function body is absent from searched repository reports; the historic name NativeTick and time interpretation are unsupported.'),
      dict(subject='event_dispatch',evidence=witnesses(0x90C9B60,0x108,8)+witnesses(0x90C9B60,0x110,8),
           conclusion='Event12 dispatches VT108 and event13 VT110. Historic slots110/118 changed; payload button+14, modifiers+18 and consumed+6 still appear in corresponding handlers.'),
      dict(subject='button_manager',evidence=witnesses(0x73DE750,0x9F8,8)+witnesses(0x73DE9A0,0x9F8,8),
           conclusion='Retained action manager moves A00 to9F8. Manager single88/confirm10/contextA0/preaction130/pending170 remain present in manager flow; no manager RTTI name is asserted.'),
      dict(subject='model_owner',evidence=witnesses(0x7341F30,0x10,8),conclusion='Exact CPdxGuiUberButtonClickAction uses owner widget+10. Its model vtable is CCEE658 with base IUIClickAction.'),
      dict(subject='context_focus',evidence=witnesses(0x5B9D9B0,0x118,8)+witnesses(0x5B9D9B0,0x120,8),
           conclusion='Focus transition stores pending target+120, transfers it to current+118, then clears pending. These offsets retain their historic values; semantic interpretation agrees with the complete context-focused Ghidra batch.'),
      dict(subject='context_pointer_gates',evidence=sum([witnesses(0x5B9F740,o) for o in (0xD8,0xE0,0x2CC,0x2FC,0x314,0x130,0x148,0x150)],[]),
           conclusion='Corresponding pointer-event routine retains rootD8/specialE0, modal count2CC, priority counts2FC/314 and capture/drag130/148/150. Read scopes still require fresh typed identity and live reversal; the fields are not standalone admission.'),
      dict(subject='context_other_counts',evidence=witnesses(0x5B9CA00,0x1CC,4)+witnesses(0x5B9CA00,0x2E4,4),
           conclusion='Removal/context maintenance observes candidate stack count1CC and widget-removal exclusion list count2E4 at historic offsets. Semantic roles require the cited context flow, not numerical equality alone.'),
    ]
    # Bounded RIP-reference encodings; candidates must align in enclosing pdata.
    # The pattern includes loads/stores/tests as well as compare-byte, unlike
    # the initial narrower search. It cannot establish global absence.
    pattern=re.compile(rb'(?=([\x40-\x4f]?(?:\x0f[\xb6\xb7]|[\x8a\x8b\x80\x83\xf6\xf7\x84\x85\x38\x3a\x89\x88\xc6\xc7])[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]....))',re.S)
    gates={};alignment={};candidate_count=0
    for s in pe.sections:
        if not s['characteristics']&0x20000000:continue
        blob=data[s['raw_offset']:s['raw_offset']+s['raw_size']]
        for hit in pattern.finditer(blob):
            raw=hit[1];at=s['rva']+hit.start();disp=struct.unpack_from('<i',raw,len(raw)-4)[0]
            if not any(at+len(raw)+tail+disp==0xFBA39D0 for tail in (0,1,4)):continue
            verify=list(decoder.disasm(blob[hit.start():hit.start()+15],pe.base+at,count=1))
            if not verify or not any(o.type==CS_OP_MEM and o.mem.base==X86_REG_RIP and verify[0].address+verify[0].size+o.mem.disp-pe.base==0xFBA39D0 for o in verify[0].operands):continue
            candidate_count+=1;pdata=pe.function_range(at);aligned=None
            if pdata:
                begin=int(pdata['begin_rva'],16);end=int(pdata['end_rva'],16)
                require(end-begin<=32768,'GATE_FUNCTION_BOUND')
                if begin not in alignment:
                    off=pe.raw(begin,end-begin)
                    alignment[begin]={i.address-pe.base for i in decoder.disasm(data[off:off+end-begin],pe.base+begin)}
                aligned=at in alignment[begin]
                if not aligned:continue
            gates[at]=dict(instruction_rva=hexv(at),pdata=pdata,aligned_to_pdata_decode=aligned,
                access='write' if any(o.type==CS_OP_MEM and o.access&CS_AC_WRITE for o in verify[0].operands) else 'read')
    gates=[gates[k] for k in sorted(gates)]
    mode=dict(historical_rva='CE0110',new_standalone_rva=None,status='not_identified_as_standalone_function',
        context_getter_rva='5AB76E0',input_modifier_mask_rva='47ADA40',global_block_byte_rva='FBA39D0',gate_witnesses=gates,gate_raw_candidates=candidate_count,gate_scan='RIP MOV/MOVZX/CMP/TEST/store byte and dword encodings with optional REX; pdata-aligned where available',
        evidence='Manager press/release/invoke contain context lookup, input/modifier mask, managerA0 and selected model88 or10, global block and virtual80 then90 checks inline.',
        limitation='The targeted bounded RIP-reference encoding patterns is not an exhaustive proof that no standalone equivalent exists. Do not reuse C0DB CE0110 or substitute a similar helper. A production adapter still needs its own checked semantic contract.')
    snapshots=[]
    for path in [GHIDRA_DEFAULT,(Path.home() / 'AppData/Local/Temp/eu5-ghidra-static' / 'compat-db67-20261111-022116-563873bd347a4e2d9eb2c7a7ebcf73a8/targets.txt'),(Path.home() / 'AppData/Local/Temp/eu5-ghidra-static' / 'compat-db67-20261111-022451-a81bd7e792b84001a2882e021f0e8cd7/targets.txt')]+args.ghidra:
        if path.exists():snapshots.append(dict(path=str(path),sha256=sha_bytes(path.read_bytes())))
    after=args.exe.stat();require((before.st_size,before.st_mtime_ns)==(after.st_size,after.st_mtime_ns),'EXE_METADATA_CHANGED')
    require(sha_bytes(args.exe.read_bytes())==EXPECTED,'EXE_CHANGED_AFTER')
    report=dict(kind='CompatibilityAction20261111',created_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        exe_path=str(args.exe),exe_sha256=EXPECTED,exe_hash_confirmed_before_after=True,script_sha256=sha_bytes(Path(__file__).read_bytes()),
        source='bounded Capstone, exact PE RTTI/vtables and separately cited transient Ghidra interpretation',
        historical_sources=[dict(path=x,sha256=sha_bytes((ROOT/x).read_bytes())) for x in OLD_SOURCES],ghidra_sources=snapshots,
        functions=records,button_slots=[dict(offset=hexv(k),target=hexv(v)) for k,v in slot_targets.items()],
        model_rtti=model,model_slots=[dict(offset=hexv(k),target=hexv(v)) for k,v in model_slots.items()],
        observations=observations,mode=mode,
        button_field_map=dict(manager=dict(old='A00',new='9F8'),state=dict(old='8F8',new='8F0'),primary_mask=dict(old='8F0',new='8E8'),
            action_lists=[dict(old=hexv(x),new=hexv(x-8)) for x in [0x470,0x2D0,0x510,0x2F0,0x3D0,0x310]],
            note='Per-Button trailing layout shift, corroborated by handler/list flow. This is not a general object-layout delta.'),
        outstanding=['Rect/picker and context witnesses are interpreted with independent complete Ghidra reports supplied by the parent agent; runtime remains unmeasured.',
            'Mode CE0110 standalone replacement is unresolved; observed inline flow is not an automatically authorized replacement.',
            'Action manager exact RTTI is unresolved; do not confuse it with unrelated CTooltipManager. Validate bound models and their owner.',
            'No live GUI identity, picker outcome, action ACK, thread contract or NVDA result has been measured for DB67 in this tool.'],
        game_started=False,process_reads=0,native_calls=0,game_copy_bytes=0,code_body_export_bytes=0)
    args.out.parent.mkdir(parents=True,exist_ok=True);args.out.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('REPORT='+str(args.out));print('FUNCTIONS='+str(len(records))+' MODEL=CCEE658 MODE=unresolved_standalone')

if __name__=='__main__':main()