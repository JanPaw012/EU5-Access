"""Own PE metadata for two public input properties; no process or native calls."""
import bisect
import hashlib
import json
import pathlib
import re
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
import capstone

SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
data = SOURCE.read_bytes()
if hashlib.sha256(data).hexdigest().upper() != EXPECTED:
    raise SystemExit("EXE_MISMATCH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
opt = pe + 24
base = struct.unpack_from("<Q", data, opt + 24)[0]
sections = []
for n in range(struct.unpack_from("<H", data, pe + 6)[0]):
    at = opt + struct.unpack_from("<H", data, pe + 20)[0] + 40*n
    va, size, raw = struct.unpack_from("<III", data, at + 12)
    sections.append((data[at:at+8].split(b"\0")[0].decode(), va, size, raw))
def offset(rva, size=1):
    for _, va, length, raw in sections:
        if va <= rva and 0 < size <= length-(rva-va):
            return raw+rva-va
    raise ValueError("RVA_RANGE")
pdata, length = struct.unpack_from("<II", data, opt+112+3*8)
at = offset(pdata, length)
ranges = [struct.unpack_from("<III", data, at+n)[:2] for n in range(0,length,12)]
starts = [a for a,_ in ranges]
def span(rva):
    i = bisect.bisect_right(starts,rva)-1
    if i >= 0 and rva < ranges[i][1]:
        a,b=ranges[i]
        return f"{a:X}:{b-a:X}"
    return None
targets = {0x66DDAC8:"use_global_input_instance descriptor",0x66DD0A8:"input_action descriptor"}
for target,name in list(targets.items()):
    print(json.dumps({"property":name,"descriptor":f"{target:X}","qwords":[f"{struct.unpack_from('<Q',data,offset(target+i,8))[0]:X}" for i in range(-24,64,8)]}))
    for section,va,size,raw in sections:
        if section != ".rdata": continue
        for m in re.finditer(re.escape(struct.pack("<Q",base+target)),data[raw:raw+size]):
            targets[va+m.start()]=name+" pointer"
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
md.detail=True
refs=[]
for section,va,size,raw in sections:
    if section != ".text": continue
    block=data[raw:raw+size]
    # Candidate RIP displacements only; each candidate must decode and target
    # an exact public descriptor. This is metadata, not control-flow proof.
    for candidate in re.finditer(rb"[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]",block):
            n=candidate.start()+1
            if n < 4 or n+4 > len(block): continue
            disp=struct.unpack_from("<i",block,n)[0]
            target=va+n+4+disp
            if target not in targets: continue
            for prefix in (2,3,4):
                begin=n-prefix
                if begin < 0: continue
                ins=next(md.disasm(block[begin:begin+15],base+va+begin,count=1),None)
                if not ins or ins.address+ins.size != base+va+n+4: continue
                if any(o.type==capstone.x86.X86_OP_MEM and o.mem.base==capstone.x86.X86_REG_RIP and ins.address+ins.size+o.mem.disp==base+target for o in ins.operands):
                    entry=(va+begin,target,ins.mnemonic,span(va+begin))
                    if entry not in refs: refs.append(entry)
for at,target,op,bounds in refs:
    print(json.dumps({"at":f"{at:X}","target":f"{target:X}","op":op,"pdata":bounds}))
# Two known public-token values only. Decode each containing .pdata range
# before reporting the exact numeric compare/move; do not export code.
checked=set()
for section,va,size,raw in sections:
    if section != ".text": continue
    block=data[raw:raw+size]
    for token in (0xA9F,0xA68):
        for match in re.finditer(re.escape(struct.pack("<I",token)),block):
            candidate=va+match.start()
            i=bisect.bisect_right(starts,candidate)-1
            if i<0 or candidate>=ranges[i][1]: continue
            a,b=ranges[i]
            if b-a>0x10000 or (a,token) in checked: continue
            checked.add((a,token))
            instructions=list(md.disasm(data[offset(a,b-a):offset(a,b-a)+b-a],base+a))
            complete=bool(instructions) and sum(x.size for x in instructions)==b-a
            if not complete: continue
            for ins in instructions:
                if any(o.type==capstone.x86.X86_OP_IMM and o.imm==token for o in ins.operands):
                    print(json.dumps({"token":f"{token:X}","at":f"{ins.address-base:X}","op":ins.mnemonic,"pdata":f"{a:X}:{b-a:X}","decoded_full_pdata":True}))
if hashlib.sha256(SOURCE.read_bytes()).hexdigest().upper()!=EXPECTED:
    raise SystemExit("SOURCE_CHANGED")
print("METADATA_COMPLETE",len(refs),"process_reads=0 native_calls=0 code_export=0")
