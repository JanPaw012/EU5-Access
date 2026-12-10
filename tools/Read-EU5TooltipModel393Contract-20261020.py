"""Exact model393 function instructions in existing TEMP; own metadata only.
No process, native call, game copy or decompiled body in workspace.
"""
import datetime
import hashlib
import json
import os
import pathlib
import struct
import sys
import uuid

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"



def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
require((scratch / "EU5Static.gpr").is_file() and
        not scratch.is_relative_to(ROOT.resolve()), "EXISTING_TEMP_ONLY")
data = EXE.read_bytes()
require(sha(data) == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE")
opt = pe+24
require(struct.unpack_from("<H", data, opt)[0] == 0x20B, "PE32_PLUS")
base = struct.unpack_from("<Q", data, opt+24)[0]
section_at = opt+struct.unpack_from("<H", data, pe+20)[0]
sections = [struct.unpack_from("<III", data, section_at+i*40+12)
            for i in range(struct.unpack_from("<H", data, pe+6)[0])]


def offset(rva, size):
    found = [raw+rva-va for va, length, raw in sections
             if va <= rva and 0 < size <= length-(rva-va) and raw+length <= len(data)]
    require(len(found) == 1, "RVA_BOUND")
    return found[0]


pdata, length = struct.unpack_from("<II", data, opt+112+24)
require(length % 12 == 0, "PDATA")
at = offset(pdata, length)
bounds = list(struct.iter_unpack("<III", data[at:at+length]))
bound_set = set(bounds)


def unwind_root(record):
    seen = set()
    for _ in range(16):
        start, end, unwind = record
        require(unwind not in seen, "UNWIND_CYCLE")
        seen.add(unwind)
        pos = offset(unwind, 4)
        flags, count = data[pos] >> 3, data[pos+2]
        if not (flags & 4):
            return record
        chain = unwind+4+((count+1) & ~1)*2
        record = struct.unpack_from("<III", data, offset(chain, 12))
        require(record in bound_set, "UNWIND_PARENT")
    raise ValueError("UNWIND_DEPTH")


roots = {record: unwind_root(record) for record in bounds}
sys.path.insert(0,str(ROOT/"build/tools/capstone-local"))
from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_IMM
decoder=Cs(CS_ARCH_X86,CS_MODE_64);decoder.detail=True
identity=datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
instructions=scratch/("tooltip-model393-instructions-"+identity+".txt")
lines=["SOURCE=PE_pdata_unwind_Capstone","EXE_SHA256="+EXPECTED];targets=[]
for rva,label in ((0xEB33C0,"TitleDescModelExtract"),(0xEDB980,"TitleDescModelDescriptor"),(0x1259E0,"TitleDescModelRegistration")):
    records=[e for e in bounds if e[0]==rva];require(len(records)==1,"TARGET_START")
    root=roots[records[0]];spans=sorted(e for e in bounds if roots[e]==root)
    require(root[0]==rva and all(spans[i-1][1]==spans[i][0] for i in range(1,len(spans))),"TARGET_SPANS")
    end=spans[-1][1];require(0<end-rva<=0x1000,"TARGET_LIMIT")
    block=data[offset(rva,end-rva):offset(rva,end-rva)+end-rva]
    code=list(decoder.disasm(block,base+rva));require(sum(i.size for i in code)==len(block),"COMPLETE_DECODE")
    calls=[i.operands[0].imm-base for i in code if i.mnemonic=="call" and len(i.operands)==1 and i.operands[0].type==CS_OP_IMM]
    targets.append(dict(rva=f"{rva:X}",length=f"{end-rva:X}",label=label,instructions=len(code),calls=[f"{v:X}" for v in calls],spans=[dict(start=f"{a:X}",end=f"{b:X}",unwind=f"{u:X}") for a,b,u in spans]))
    lines.append("TARGET="+label)
    lines.extend(f"{i.address-base:08X} {i.mnemonic} {i.op_str}" for i in code)
with instructions.open("x",encoding="utf-8") as stream:stream.write("\n".join(lines)+"\n")
require(sha(EXE.read_bytes())==EXPECTED,"EXE_CHANGED")
report=ROOT/"build/reports"/("tooltip-model393-instructions-"+identity+".json")
with report.open("x",encoding="utf-8") as stream:
    json.dump(dict(kind="TooltipModel393CompleteInstructions20261020",exe_sha256=EXPECTED,script_sha256=sha(pathlib.Path(__file__).read_bytes()),targets=targets,
        instructions=str(instructions),instructions_sha256=sha(instructions.read_bytes()),process_reads=0,native_calls=0,game_copy=0),stream,indent=2)
print("MODEL393_INSTRUCTIONS_METADATA="+str(report))
