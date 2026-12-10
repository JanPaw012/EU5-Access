"""Pinned75CC own PE only. Listing and four RIP references identify the job."""
import hashlib,pathlib,struct,sys
sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
from capstone.x86_const import X86_OP_MEM,X86_REG_RIP
data=pathlib.Path('build/EU5AccessCore.75CC-four-map-areas.dll').read_bytes()
expected='75CC10C1957F53824F38F4C51A5DF8B19459D13E1C7E7B7200B6076A3F774396'
assert hashlib.sha256(data).hexdigest().upper()==expected
pe=struct.unpack_from('<I',data,60)[0]
number=struct.unpack_from('<H',data,pe+6)[0]
optional=struct.unpack_from('<H',data,pe+20)[0]
sections=[]
for i in range(number):
    at=pe+24+optional+i*40
    name=data[at:at+8].rstrip(b'\0').decode('ascii')
    size,rva,raw_size,raw=struct.unpack_from('<IIII',data,at+8)
    sections.append((name,rva,size,raw,raw_size))
def read_rva(rva,count):
    for _,start,_,raw,size in sections:
        if start<=rva and rva+count<=start+size:
            return data[raw+rva-start:raw+rva-start+count]
    raise ValueError('RVA outside own stored sections')
decoder=Cs(CS_ARCH_X86,CS_MODE_64);decoder.detail=True
pdata=next(s for s in sections if s[0]=='.pdata');candidates=[]
for at in range(pdata[3],pdata[3]+pdata[4]-11,12):
    start,end,_=struct.unpack_from('<III',data,at)
    if not start or end<=start:continue
    instructions=list(decoder.disasm(read_rva(start,min(end-start,480)),start))
    if not any(x.mnemonic=='cmp' and '0xafa0]' in x.op_str for x in instructions):continue
    if not any(x.mnemonic=='mov' and '0xafb0]' in x.op_str for x in instructions):continue
    refs=[]
    for x in instructions:
        for op in x.operands:
            if op.type==X86_OP_MEM and op.mem.base==X86_REG_RIP:
                refs.append((x.address,x.mnemonic,x.op_str,x.address+x.size+op.mem.disp))
    for serial in [r for r in refs if r[1]=='cmp']:
        base=serial[3]-41024
        if not all(any(r[3]==base+n for r in refs) for n in (13224,41032,41036,41048)):continue
        assert any(s[1]<=base and base+41056<=s[1]+s[2] for s in sections if s[0]=='.data')
        candidates.append((start,base,refs))
assert len(candidates)==1,f'Expected one verified own job, got {len(candidates)}'
start,base,refs=candidates[0]
print(f'OWN_CORE_SHA256={expected}')
print(f'OWN_READ_FUNCTION_RVA=0x{start:X} OWN_COUNTRY_MAILBOX_RVA=0x{base:X} SIZE=41056')
for at,mnemonic,operands,address in refs:
    print(f'{at:X} {mnemonic} {operands} -> ownRVA {address:X}')
