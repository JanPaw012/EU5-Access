"""Pinned PE/RTTI and instruction metadata for two observed DB67 materials."""
from pathlib import Path
import hashlib,json,sys
from compat_pe_20261111 import PE,EXE,EXPECTED,ROOT,require,sha_bytes

def main():
    data=EXE.read_bytes();require(sha_bytes(data)==EXPECTED,'EXE_HASH');pe=PE(data)
    local=ROOT/'build/tools/capstone-local';sys.path.insert(0,str(local))
    import capstone
    require(Path(capstone.__file__).resolve().is_relative_to(local.resolve()),'CAPSTONE_ORIGIN')
    types=[]
    for vt,name in ((0xD010818,'.?AVCPdxGuiGfxTypeFramedPushButton@@'),(0xD010798,'.?AVCPdxGuiGfxTypePushButton@@')):
        col=pe.fields(vt-8,'<Q')[0]-pe.base
        signature,offset,cd,td,hierarchy,own=pe.fields(col,'<IIIIII')
        require(signature==1 and offset==0 and own==col and pe.type_name(td)==name,'EXACT_COL')
        method=pe.fields(vt+0x30,'<Q')[0]-pe.base;require(method==0xA435880,'EXACT_METHOD')
        types.append(dict(vtable_rva=f'{vt:X}',name=name,col_rva=f'{col:X}',object_offset=offset,
                          type_descriptor_rva=f'{td:X}',hierarchy=pe.hierarchy(hierarchy),slot30_rva=f'{method:X}'))
    bounds=pe.function_range(0xA435880);end=int(bounds['end_rva'],16);start=pe.raw(0xA435880,end-0xA435880)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
    ins=list(decoder.disasm(data[start:start+end-0xA435880],pe.base+0xA435880))
    require(sum(i.size for i in ins)==end-0xA435880,'COMPLETE_DECODE')
    require(sha_bytes(EXE.read_bytes())==EXPECTED,'FINAL_HASH')
    runtime=ROOT/'build/reports/compat-native-preflight-probe-runtime-20261111-menu-041947-0178732.json'
    report=dict(exe_sha256=EXPECTED,proof='PE_RTTI_and_Capstone_not_Ghidra_or_native_admission',types=types,
      method=bounds,instruction_count=len(ins),abi=dict(receiver='material RCX',point='unchanged local float[2] pointer RDX',result='bool AL'),
      minimal_path=dict(pointer_offset='238',null_branch_at='A43588F',true_return_at='A435973',required_value=0,
                        other_object_fields_read=False,native_calls=0,point_dereferenced=False,object_writes=False),
      nonnull_path=dict(material_dependencies=['A0 -> 130','A8 transform'],helper=pe.function_range(0xA09F950),
                        normalized_range=[0,1],mask_fields=['18 width uint32','1C height uint32','20 buffer pointer'],
                        blocks='4x4 pixels per uint16, stride ceil(width/4)',buffer_bounds_proven=False,
                        admitted=False),
      runtime_report=str(runtime.relative_to(ROOT)),runtime_report_sha256=hashlib.sha256(runtime.read_bytes()).hexdigest().upper(),
      runtime_mask238_measured=False,game_calls=0,process_reads=0,bodies_in_workspace=False)
    destination=ROOT/'build/reports/compat-material-20261111.json'
    destination.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'result':'STATIC_METADATA_WRITTEN','path':str(destination),'types':len(types),'mask_runtime_measured':False}))
if __name__=='__main__':main()
