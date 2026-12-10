"""Resolve only the model/property routes measured in session53.

Exact PE, bounded pdata/unwind and Capstone; instructions stay in existing
Ghidra TEMP. Workspace receives own numeric/RTTI metadata, no game bodies.
No process access, evaluator, native call, input or game launch.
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
EVIDENCE = ROOT / "build/reports/tooltip-read-cost-evidence-32352-134370039017618506-20261020-211830-5296646-c7a728a2acd948e4ad291a6470c85254.txt"
EVIDENCE_HASH = "F43CA0395EB004F8DD0F462896399E6177585CDEC194EE47BDF5CEA64A96E823"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


require(sha(EVIDENCE.read_bytes()) == EVIDENCE_HASH, "EVIDENCE_HASH")
scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
require((scratch / "EU5Static.gpr").is_file() and not scratch.is_relative_to(ROOT), "EXISTING_TEMP_ONLY")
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


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


def rtti(vt):
    col = fields(vt-8, "<Q")[0]-base
    sig, obj, cd, td, chd, own = fields(col, "<IIIIII")
    require(sig == 1 and own == col, "COL")
    start = offset(td+16, 1)
    end = data.find(b"\0", start, start+512)
    require(end > start, "RTTI_LENGTH")
    offset(td+16, end-start+1)
    name = data[start:end].decode("ascii")
    require(name.startswith(".?A"), "RTTI_NAME")
    return dict(vtable=f"{vt:X}", type=name, object_offset=obj)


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
        record = fields(chain, "<III")
        require(record in bound_set, "UNWIND_PARENT")
    raise ValueError("UNWIND_DEPTH")


roots = {record: unwind_root(record) for record in bounds}
sys.path.insert(0, str(ROOT/"build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
descriptor = 0x75ED540
descriptor_vt = fields(descriptor, "<Q")[0]-base
widget_vt = 0x6315CE8
apply = fields(widget_vt+0x78, "<Q")[0]-base
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
instructions = scratch/("tooltip-session53-instructions-"+stamp+".txt")
lines = ["SOURCE=PE_pdata_unwind_Capstone", "EXE_SHA256="+EXPECTED]
targets = []
for rva, label in ((0x41AD770, "Religion86ModelExtract"), (0xB46AF0, "ReligionRefDescriptor"),
                   (0x943F50, "ReligionRefResolve"), (apply, "MeasuredDiplomacyRootApply"),
                   (0xE25690, "MeasuredRootStringConsumer"), (0x54DD20, "ReligionModelRegistration"),
                   (0xDBBB50, "MeasuredPropertyDeclaration")):
    records = [e for e in bounds if e[0] == rva]
    require(len(records) == 1, "TARGET_START")
    root = roots[records[0]]
    spans = sorted(e for e in bounds if roots[e] == root)
    require(root[0] == rva and all(spans[i-1][1] == spans[i][0] for i in range(1, len(spans))), "TARGET_SPANS")
    end = spans[-1][1]
    require(0 < end-rva <= 0x8000, "TARGET_LIMIT")
    block = data[offset(rva, end-rva):offset(rva, end-rva)+end-rva]
    code = list(decoder.disasm(block, base+rva))
    require(sum(i.size for i in code) == len(block), "COMPLETE_DECODE")
    calls = [i.operands[0].imm-base for i in code if i.mnemonic == "call" and
             len(i.operands) == 1 and i.operands[0].type == CS_OP_IMM]
    refs = sorted({i.address+i.size+o.mem.disp-base for i in code for o in i.operands
                   if o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP})
    targets.append(dict(rva=f"{rva:X}", length=f"{end-rva:X}", label=label,
                        instructions=len(code), calls=[f"{v:X}" for v in calls],
                        rip_references=[f"{v:X}" for v in refs],
                        spans=[dict(start=f"{a:X}", end=f"{b:X}", unwind=f"{u:X}") for a,b,u in spans]))
    lines.append("TARGET="+label)
    lines.extend(f"{i.address-base:08X} {i.mnemonic} {i.op_str}" for i in code)
with instructions.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
# Discover registrations only through bounded, instruction-validated RIP LEAs.
# These candidates still require full Ghidra/instruction confirmation.
wanted = {0x41AD770, 0xB46AF0, descriptor, 0xE25690}
references = []
property_references = []
for va, size, raw in sections:
    if not va <= 0x41AD770 < va+size:
        continue
    cursor = raw
    while True:
        cursor = data.find(b"\x8d", cursor, raw+size-5)
        if cursor < 0:
            break
        if cursor > raw and data[cursor-1] in (0x48, 0x4c) and data[cursor+1]&0xc7 == 5:
            site = va+cursor-raw-1
            dest = site+7+struct.unpack_from("<i", data, cursor+2)[0]
            if dest in wanted:
                rows = [e for e in bounds if e[0] <= site and site+7 <= e[1]]
                if len(rows) == 1:
                    a, b, u = rows[0]
                    block = data[offset(a, b-a):offset(a, b-a)+b-a]
                    code = list(decoder.disasm(block, base+a))
                    match = [i for i in code if i.address == base+site and i.mnemonic == "lea" and i.size == 7 and
                             any(o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP and
                                 i.address+i.size+o.mem.disp == base+dest for o in i.operands)]
                    if len(match) == 1:
                        root = roots[rows[0]]
                        references.append(dict(site=f"{site:X}", target=f"{dest:X}",
                                               function=f"{root[0]:X}", length=f"{root[1]-root[0]:X}"))
                        require(len(references) <= 64, "REFERENCE_LIMIT")
        cursor += 1
    cursor = raw
    needle = struct.pack("<I", 0x3A2F)
    while True:
        cursor = data.find(needle, cursor, raw+size)
        if cursor < 0:
            break
        site = va+cursor-raw
        rows = [e for e in bounds if e[0] <= site and site+4 <= e[1]]
        if len(rows) == 1 and rows[0][1]-rows[0][0] <= 0x10000:
            a, b, u = rows[0]
            block = data[offset(a, b-a):offset(a, b-a)+b-a]
            code = list(decoder.disasm(block, base+a))
            match = [i for i in code if i.address <= base+site and base+site+4 <= i.address+i.size and
                     any(o.type == CS_OP_IMM and o.imm == 0x3A2F for o in i.operands)]
            if len(match) == 1:
                root = roots[rows[0]]
                property_references.append(dict(site=f"{site:X}", function=f"{root[0]:X}", length=f"{root[1]-root[0]:X}"))
                require(len(property_references) <= 64, "PROPERTY_REFERENCE_LIMIT")
        cursor += 1
require(sha(EXE.read_bytes()) == EXPECTED, "EXE_CHANGED")
report = ROOT/"build/reports"/("tooltip-session53-static-"+stamp+".json")
result = dict(kind="TooltipSession53Static20261020", exe_sha256=EXPECTED,
              evidence=str(EVIDENCE), evidence_sha256=EVIDENCE_HASH,
              script_sha256=sha(pathlib.Path(__file__).read_bytes()),
              descriptor_rva=f"{descriptor:X}", descriptor=rtti(descriptor_vt),
              widget=rtti(widget_vt), targets=targets, references=references,
              property_references=property_references, instructions=str(instructions),
              instructions_sha256=sha(instructions.read_bytes()), process_reads=0,
              native_calls=0, input=0, launch=0, game_copy=0)
with report.open("x", encoding="utf-8") as stream:
    json.dump(result, stream, indent=2)
print("SESSION53_STATIC_METADATA="+str(report))
print("MODEL_DESCRIPTOR="+json.dumps(result["descriptor"]))
for target in targets:
    print("TARGET="+target["rva"]+":"+target["length"]+":"+target["label"])
for row in references:
    print("REFERENCE="+json.dumps(row, separators=(",", ":")))
for row in property_references:
    print("PROPERTY_REFERENCE="+json.dumps(row, separators=(",", ":")))
