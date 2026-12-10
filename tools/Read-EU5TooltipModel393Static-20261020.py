"""Resolve the measured tooltip model393 descriptor and getter bounds.

Metadata only: no process access, instructions, native call, launch or game copy.
The result identifies static types/slots, never a live keyboard recipient.
"""
import datetime
import hashlib
import json
import pathlib
import struct
import uuid

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"


def require(value, reason):
    if not value:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


data = EXE.read_bytes()
require(sha(data) == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE")
opt = pe+24
require(struct.unpack_from("<H", data, opt)[0] == 0x20B, "PE64")
base = struct.unpack_from("<Q", data, opt+24)[0]
section_at = opt+struct.unpack_from("<H", data, pe+20)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = section_at+i*40
    va, size, raw = struct.unpack_from("<III", data, at+12)
    flags = struct.unpack_from("<I", data, at+36)[0]
    require(raw <= len(data) and size <= len(data)-raw, "SECTION_BOUND")
    sections.append((va, size, raw, flags))


def offset(rva, size):
    candidates = [raw+rva-va for va, length, raw, _ in sections
                  if va <= rva and 0 < size <= length-(rva-va)]
    require(len(candidates) == 1, "RVA_BOUND")
    return candidates[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


def executable(rva):
    return any(va <= rva < va+size and flags & 0x20000000
               for va, size, _, flags in sections)


def name(td):
    start = offset(td+16, 1)
    end = data.find(b"\0", start, start+512)
    require(end > start, "TYPE_NAME_BOUND")
    offset(td+16, end-start+1)
    value = data[start:end].decode("ascii")
    require(value.startswith(".?A"), "RTTI_NAME")
    return value


vt = 0x6325760
col = fields(vt-8, "<Q")[0]-base
sig, object_offset, cd, td, chd, own = fields(col, "<IIIIII")
require(sig == 1 and own == col, "COL")
pd, size = struct.unpack_from("<II", data, opt+112+24)
rows = list(struct.iter_unpack("<III", data[offset(pd,size):offset(pd,size)+size]))
targets = []
for rva,label in ((0xEB33C0,"Model393Extract"),(0xEDB980,"Model393Descriptor")):
    found = [(a,b,u) for a,b,u in rows if a == rva]
    require(len(found) == 1, "TARGET_BOUND")
    a,b,u = found[0]
    targets.append(dict(rva=f"{a:X}", length=f"{b-a:X}", unwind_rva=f"{u:X}", label=label))
result = dict(kind="TooltipModel393Static20261020",exe_sha256=EXPECTED,
    script_sha256=sha(pathlib.Path(__file__).read_bytes()),descriptor_rva="75EE000",
    descriptor_vtable_rva=f"{vt:X}",descriptor_type=name(td),object_offset=object_offset,
    targets=targets,process_reads=0,native_calls=0,game_copy=0,activation_proof=False)
stamp=datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
report=ROOT/"build/reports"/("tooltip-model393-static-"+stamp+".json")
require(sha(EXE.read_bytes()) == EXPECTED,"EXE_CHANGED")
with report.open("x",encoding="utf-8") as stream:json.dump(result,stream,indent=2)
print("MODEL393_STATIC_REPORT="+str(report))
print("MODEL393_DESCRIPTOR_TYPE="+result["descriptor_type"])
for target in targets:print("TARGET="+target["rva"]+":"+target["length"]+":"+target["label"])
