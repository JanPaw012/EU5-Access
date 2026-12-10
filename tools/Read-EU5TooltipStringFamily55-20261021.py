"""Exact VBox route measured in both session55 mechanisms; passive class-family audit.
Complete pdata/unwind spans and instructions in existing Ghidra TEMP only.
No process reads, game copy, native calls, input or launch.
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
EVIDENCE = ROOT/"build/reports/tooltip-read-cost-evidence-31324-134370092305257690-20261020-224153-4008422-7289f02f2f04441b9f5123dd142e53f7.txt"
EVIDENCE_HASH = "29807B7C0D809008D5FD840BF066EAAF12AA9F988CE37897C3EBAB9A031CA9DD"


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


def offset(rva, length):
    matches = [raw+rva-va for va, size, raw in sections
               if va <= rva and 0 < length <= size-(rva-va) and raw+size <= len(data)]
    require(len(matches) == 1, "RVA_BOUND")
    return matches[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


vt = 0x630fe00
require(fields(vt+0x78, "<Q")[0] == base+0xe10470, "MEASURED_SLOT")
col = fields(vt-8, "<Q")[0]-base
sig, object_offset, cd, td, chd, own = fields(col, "<IIIIII")
require(sig == 1 and own == col, "COL")
start = offset(td+16, 1)
end = data.find(b"\0", start, start+512)
require(end > start, "RTTI_LENGTH")
offset(td+16, end-start+1)
name = data[start:end].decode("ascii")
require(name.startswith(".?A"), "RTTI_NAME")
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
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
instructions = scratch/("tooltip-string-family55-instructions-"+stamp+".txt")
lines = ["SOURCE=PE_pdata_unwind_Capstone", "EXE_SHA256="+EXPECTED]
targets = []
for rva, label in ((0xe10470, "UberVBoxApply"), (0xe10df0, "UberHBoxApply"),
                   (0xe09de0, "UberWidgetApply"), (0xe26310, "UberBoxStringApplied")):
    rows = [row for row in bounds if row[0] == rva]
    require(len(rows) == 1, "TARGET_START")
    root = roots[rows[0]]
    spans = sorted(row for row in bounds if roots[row] == root)
    require(root[0] == rva and all(spans[i-1][1] == spans[i][0] for i in range(1, len(spans))), "TARGET_SPANS")
    end = spans[-1][1]
    require(0 < end-rva <= 0x8000, "TARGET_LIMIT")
    block = data[offset(rva, end-rva):offset(rva, end-rva)+end-rva]
    code = list(decoder.disasm(block, base+rva))
    decoded = sum(i.size for i in code)
    # pdata also covers literal/jump tables. Never call an undecoded tail a
    # complete instruction proof. Ghidra must resolve the actual control flow.
    transfers = [(i.mnemonic, i.operands[0].imm-base) for i in code
                 if (i.mnemonic == "call" or i.mnemonic.startswith("j")) and len(i.operands) == 1 and i.operands[0].type == CS_OP_IMM]
    targets.append(dict(rva=f"{rva:X}", length=f"{end-rva:X}", label=label,
                        instructions=len(code), linear_decode_complete=decoded==len(block),
                        decoded_bytes=decoded, undecoded_from=f"{rva+decoded:X}" if decoded<len(block) else None,
                        calls=[f"{v:X}" for op,v in transfers if op == "call"],
                        exits=[f"{v:X}" for op,v in transfers if op != "call" and not rva <= v < end],
                        spans=[dict(start=f"{a:X}", end=f"{b:X}", unwind=f"{u:X}") for a,b,u in spans]))
    lines.append("TARGET="+label)
    lines.extend(f"{i.address-base:08X} {i.mnemonic} {i.op_str}" for i in code)
    if(decoded<len(block)):
        lines.append(f"LINEAR_DECODE_INCOMPLETE from={rva+decoded:X} remaining={len(block)-decoded:X} GHIDRA_FLOW_REQUIRED=1")
with instructions.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
require(sha(EXE.read_bytes()) == EXPECTED, "EXE_CHANGED")
report = ROOT/"build/reports"/("tooltip-string-family55-static-"+stamp+".json")
result = dict(kind="TooltipStringFamily55Static20261021", exe_sha256=EXPECTED,
              evidence=str(EVIDENCE), evidence_sha256=EVIDENCE_HASH,
              script_sha256=sha(pathlib.Path(__file__).read_bytes()),
              vtable=f"{vt:X}", type=name, object_offset=object_offset, targets=targets,
              instructions=str(instructions), instructions_sha256=sha(instructions.read_bytes()),
              process_reads=0, native_calls=0, input=0, launch=0, game_copy=0)
with report.open("x", encoding="utf-8") as stream:
    json.dump(result, stream, indent=2)
print("STRING_FAMILY55_STATIC_REPORT="+str(report))
print("STRING_FAMILY55_TYPE="+name)
for target in targets:
    print("TARGET="+target["rva"]+":"+target["length"]+":"+target["label"])
    print("EXITS="+",".join(target["exits"]))
