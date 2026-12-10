"""Resolve the exact model399 measured after synchronization in session56.
PE/pdata/unwind/Capstone metadata; instructions stay in existing Ghidra TEMP.
No game process, calls, input, launch or game bodies in the workspace.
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
EVIDENCE = ROOT/"build/reports/tooltip-read-cost-evidence-48772-134370117128222623-20261020-232045-6095754-b8458efbf1d6475ea79c8084efebbe89.txt"
EVIDENCE_HASH = "35B2F8CF6EF3B2D2ADDD5CDDF9F494E10A5D78F0FFBC53332152277CCC1074AF"


def require(okay, reason):
    if not okay:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


require(sha(EVIDENCE.read_bytes()) == EVIDENCE_HASH, "EVIDENCE_HASH")
scratch = (pathlib.Path(os.environ["TEMP"])/"eu5-ghidra-static").resolve()
require((scratch/"EU5Static.gpr").is_file() and not scratch.is_relative_to(ROOT), "EXISTING_TEMP_ONLY")
data = EXE.read_bytes()
require(sha(data) == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3c)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE")
opt = pe+24
require(struct.unpack_from("<H", data, opt)[0] == 0x20b, "PE32_PLUS")
base = struct.unpack_from("<Q", data, opt+24)[0]
section_at = opt+struct.unpack_from("<H", data, pe+20)[0]
sections = [struct.unpack_from("<III", data, section_at+i*40+12)
            for i in range(struct.unpack_from("<H", data, pe+6)[0])]


def offset(rva, size):
    rows = [raw+rva-va for va, length, raw in sections
            if va <= rva and 0 < size <= length-(rva-va) and raw+length <= len(data)]
    require(len(rows) == 1, "RVA_BOUND")
    return rows[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


descriptor, extractor = 0x75ee0e8, 0xeb3120
vt = fields(descriptor, "<Q")[0]-base
col = fields(vt-8, "<Q")[0]-base
sig, obj, cd, td, chd, own = fields(col, "<IIIIII")
require(sig == 1 and own == col, "COL")
start = offset(td+16, 1)
end = data.find(b"\0", start, start+512)
require(end > start, "RTTI_LENGTH")
offset(td+16, end-start+1)
type_name = data[start:end].decode("ascii")
require(type_name.startswith(".?A"), "RTTI_NAME")
slots = [fields(vt+i*8, "<Q")[0]-base for i in range(3)]
pdata, length = struct.unpack_from("<II", data, opt+112+24)
require(length % 12 == 0, "PDATA")
at = offset(pdata, length)
bounds = list(struct.iter_unpack("<III", data[at:at+length]))
bound_set = set(bounds)


def unwind_root(row):
    seen = set()
    for _ in range(16):
        a, b, unwind = row
        require(unwind not in seen, "UNWIND_CYCLE")
        seen.add(unwind)
        pos = offset(unwind, 4)
        flags, count = data[pos] >> 3, data[pos+2]
        if not flags & 4:
            return row
        row = fields(unwind+4+((count+1) & ~1)*2, "<III")
        require(row in bound_set, "UNWIND_PARENT")
    raise ValueError("UNWIND_DEPTH")


roots = {row: unwind_root(row) for row in bounds}
sys.path.insert(0, str(ROOT/"build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
wanted = {extractor: "extractor", descriptor: "descriptor"}
references = []
for va, size, raw in sections:
    if not va <= extractor < va+size:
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
                owners = [r for r in bounds if r[0] <= site and site+7 <= r[1]]
                if len(owners) == 1:
                    a, b, u = owners[0]
                    code = list(decoder.disasm(data[offset(a, b-a):offset(a, b-a)+b-a], base+a))
                    matches = [i for i in code if i.address == base+site and i.mnemonic == "lea" and
                               i.size == 7 and any(o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP and
                               i.address+i.size+o.mem.disp == base+dest for o in i.operands)]
                    if len(matches) == 1:
                        references.append(dict(site=f"{site:X}", target=f"{dest:X}", kind=wanted[dest],
                                               owner=f"{roots[owners[0]][0]:X}"))
        cursor += 1
require(0 < len(references) <= 32, "XREF_LIMIT")
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
instructions = scratch/("tooltip-model56-instructions-"+stamp+".txt")
lines = ["SOURCE=PE_pdata_unwind_Capstone", "EXE_SHA256="+EXPECTED]
targets = []
target_rvas = {extractor} | {int(r["owner"], 16) for r in references}
for rva in sorted(target_rvas):
    rows = [row for row in bounds if row[0] == rva]
    require(len(rows) == 1, "TARGET_START")
    root = roots[rows[0]]
    spans = sorted(row for row in bounds if roots[row] == root)
    require(root[0] == rva and all(spans[i-1][1] == spans[i][0] for i in range(1, len(spans))), "TARGET_SPANS")
    end = spans[-1][1]
    require(0 < end-rva <= 0x4000, "TARGET_LIMIT")
    block = data[offset(rva, end-rva):offset(rva, end-rva)+end-rva]
    code = list(decoder.disasm(block, base+rva))
    complete = sum(i.size for i in code) == len(block)
    calls = [i.operands[0].imm-base for i in code if i.mnemonic == "call" and
             len(i.operands) == 1 and i.operands[0].type == CS_OP_IMM]
    refs = sorted({i.address+i.size+o.mem.disp-base for i in code for o in i.operands
                   if o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP})
    targets.append(dict(rva=f"{rva:X}", length=f"{end-rva:X}", complete_decode=complete,
                        calls=[f"{v:X}" for v in calls], rip_references=[f"{v:X}" for v in refs]))
    lines.append(f"TARGET={rva:X}:{end-rva:X}")
    lines.extend(f"{i.address-base:08X} {i.mnemonic} {i.op_str}" for i in code)
with instructions.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
require(sha(EXE.read_bytes()) == EXPECTED, "EXE_CHANGED")
report = ROOT/"build/reports"/("tooltip-model56-static-"+stamp+".json")
result = dict(kind="TooltipModel56Static20261021", exe_sha256=EXPECTED,
              evidence=str(EVIDENCE), evidence_sha256=EVIDENCE_HASH,
              script_sha256=sha(pathlib.Path(__file__).read_bytes()), descriptor=f"{descriptor:X}",
              vtable=f"{vt:X}", descriptor_type=type_name, slots=[f"{v:X}" for v in slots],
              references=references, targets=targets, instructions=str(instructions),
              instructions_sha256=sha(instructions.read_bytes()), process_reads=0, native_calls=0, game_copy=0)
with report.open("x", encoding="utf-8") as stream:
    json.dump(result, stream, indent=2)
print("MODEL56_STATIC_REPORT="+str(report))
print("MODEL56_DESCRIPTOR="+type_name)
for target in targets:
    print("TARGET="+target["rva"]+":"+target["length"])
