"""Bounded static references of the measured TitleDescTooltip model.
Metadata only; no game process, body export, input or native call.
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
sys.path.insert(0, str(ROOT / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM
from capstone.x86_const import X86_REG_RIP
decoder = Cs(CS_ARCH_X86, CS_MODE_64);decoder.detail=True
wanted = {0xEB33C0:"extractor",0xEDB980:"descriptor_getter",0x75EE000:"descriptor"}
found=[]
for va,size,raw in sections:
    if not (va <= 0xEB33C0 < va+size):continue
    cursor=raw
    while True:
        cursor=data.find(b"\x8d",cursor,raw+size-5)
        if cursor<0:break
        if cursor>raw and data[cursor-1] in (0x48,0x4c) and data[cursor+1]&0xc7 == 5:
            site=va+cursor-raw-1
            dest=site+7+struct.unpack_from("<i",data,cursor+2)[0]
            if dest in wanted:
                records=[e for e in bounds if e[0] <= site and site+7 <= e[1]]
                if len(records)==1:
                    a,b,u=records[0];block=data[offset(a,b-a):offset(a,b-a)+b-a]
                    code=list(decoder.disasm(block,base+a))
                    match=[i for i in code if i.address==base+site and i.mnemonic=="lea" and i.size==7 and
                        any(o.type==CS_OP_MEM and o.mem.base==X86_REG_RIP and i.address+i.size+o.mem.disp==base+dest for o in i.operands)]
                    if len(match)==1:
                        root=roots[records[0]]
                        spans=sorted(e for e in bounds if roots[e]==root)
                        found.append(dict(site_rva=f"{site:X}",target_rva=f"{dest:X}",kind=wanted[dest],
                            owner_rva=f"{root[0]:X}",spans=[dict(start=f"{a:X}",end=f"{b:X}",unwind=f"{u:X}") for a,b,u in spans]))
        cursor+=1
require(len(found)<=64,"XREF_LIMIT")
require(sha(EXE.read_bytes())==EXPECTED,"EXE_CHANGED")
stamp=datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
report=ROOT/"build/reports"/("tooltip-model393-xrefs-"+stamp+".json")
with report.open("x",encoding="utf-8") as stream:
    json.dump(dict(kind="Model393StaticXrefs20261020",exe_sha256=EXPECTED,script_sha256=sha(pathlib.Path(__file__).read_bytes()),
        references=found,source="PE_RIP_references_validated_Capstone_not_Ghidra",process_reads=0,native_calls=0,game_copy=0),stream,indent=2)
print("MODEL393_XREF_REPORT="+str(report))
for row in found:print(json.dumps(row,separators=(",",":")))
