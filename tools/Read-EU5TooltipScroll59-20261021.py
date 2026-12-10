"""Targeted ScrollVBox metadata after CLASS refusal in session59.
Fresh PE/RTTI/pdata/unwind and independent Capstone; code only in existing
Ghidra TEMP. No process, evaluator, game input, launch or installation.
"""
import argparse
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
REPORT = ROOT / "build/reports/tooltip-read-cost-evidence-16420-134370188531554442-20261021-012315-3388439-c5979040a963461bb2fa07b2c102bc60.txt"
REPORT_HASH = "599A51FF11F526AC696B803F070FEE59DA7E7D350FE7E1AAC2AE367F1AFD745A"
AUDIT = ROOT / "build/reports/tooltip-class-families-20261020-181506-748317-10e842ad.json"
AUDIT_HASH = "BCF1F3533F38B3CA09DC5176A33AD20DFE79C33360F0550357B0201ED2C33278"


def require(okay, reason):
    if not okay:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


parser = argparse.ArgumentParser()
parser.add_argument("--targets", nargs="+", default=["DB2240"])
args = parser.parse_args()
targets = list(dict.fromkeys(int(value, 16) for value in args.targets))
require(0 < len(targets) <= 12, "TARGET_LIMIT")
require(sha(REPORT.read_bytes()) == REPORT_HASH, "EVIDENCE_HASH")
require(sha(AUDIT.read_bytes()) == AUDIT_HASH, "AUDIT_HASH")
scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
require((scratch / "EU5Static.gpr").is_file() and not scratch.is_relative_to(ROOT), "EXISTING_TEMP_ONLY")
data = EXE.read_bytes()
require(sha(data) == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE_HEADER")
opt = pe + 24
require(struct.unpack_from("<H", data, opt)[0] == 0x20B, "PE32_PLUS")
base = struct.unpack_from("<Q", data, opt+24)[0]
section_at = opt + struct.unpack_from("<H", data, pe+20)[0]
sections = [struct.unpack_from("<III", data, section_at+i*40+12)
            for i in range(struct.unpack_from("<H", data, pe+6)[0])]


def offset(rva, size):
    rows = [raw+rva-va for va, length, raw in sections
            if va <= rva and 0 < size <= length-(rva-va) and raw+length <= len(data)]
    require(len(rows) == 1, "RVA_BOUND")
    return rows[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


vt = 0x630CA38
col = fields(vt-8, "<Q")[0] - base
signature, unused, displacement, td, hierarchy, own = fields(col, "<IIIIII")
require(signature == 1 and own == col, "RTTI_COL")
name_at = offset(td+16, 1)
name_end = data.find(b"\0", name_at, name_at+512)
require(name_end > name_at, "RTTI_LENGTH")
name = data[name_at:name_end].decode("ascii")
require(name == ".?AVCPdxGuiScrollVBoxLayout@@", "RTTI_CLASS")
slots = {label: fields(vt+slot, "<Q")[0]-base
         for label, slot in (("dispatch", 0x70), ("apply", 0x78), ("flush", 0xC8))}
require(slots == {"dispatch": 0x30E1E90, "apply": 0xDB2240, "flush": 0xAE3000}, "CLASS_SLOTS")
inventory = json.loads(AUDIT.read_text(encoding="utf-8-sig"))
family = [row["vtable"] for row in inventory["rows"] if row["apply"] == "DB2240"]
pdata, size = struct.unpack_from("<II", data, opt+112+24)
require(size % 12 == 0, "PDATA")
at = offset(pdata, size)
bounds = list(struct.iter_unpack("<III", data[at:at+size]))
bound_set = set(bounds)


def unwind_root(row):
    seen = set()
    for unused in range(16):
        begin, end, unwind = row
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
sys.path.insert(0, str(ROOT / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
lines = ["SOURCE=PE_RTTI_pdata_unwind_Capstone_not_Ghidra", "EXE_SHA256="+EXPECTED]
functions = []
for target in targets:
    matches = [row for row in bounds if row[0] == target]
    require(len(matches) == 1, "TARGET_ENTRY_BOUND")
    root = roots[matches[0]]
    spans = sorted(row for row in bounds if roots[row] == root)
    require(sum(end-begin for begin, end, unwind in spans) <= 0x10000, "FUNCTION_SIZE")
    edges = []
    for begin, end, unwind in spans:
        position = offset(begin, end-begin)
        instructions = list(decoder.disasm(data[position:position+end-begin], base+begin))
        require(sum(item.size for item in instructions) == end-begin, "INSTRUCTION_COVERAGE")
        lines.append(f"FUNCTION_ROOT={root[0]:X} SPAN={begin:X}:{end-begin:X}")
        for item in instructions:
            lines.append(f"{item.address-base:08X} {item.mnemonic} {item.op_str}")
            if item.mnemonic == "call" or item.mnemonic.startswith("j"):
                for operand in item.operands:
                    if operand.type == CS_OP_IMM:
                        destination = operand.imm-base
                        if not any(a <= destination < b for a, b, u in spans):
                            edges.append({"at": f"{item.address-base:X}", "kind": item.mnemonic,
                                          "target": f"{destination:X}"})
    functions.append({"requested": f"{target:X}", "root": f"{root[0]:X}",
                      "spans": [{"rva": f"{a:X}", "length": f"{b-a:X}"} for a, b, u in spans],
                      "ghidra_target": f"{root[0]:X}:{root[1]-root[0]:X}" if len(spans) == 1 else None,
                      "external_edges": edges})
identity = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:8]
instruction_path = scratch / ("tooltip-scroll59-instructions-"+identity+".txt")
with instruction_path.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
result = {"source": "PE_RTTI_pdata_unwind_Capstone_not_Ghidra", "exe_sha256": EXPECTED,
          "script_sha256": sha(pathlib.Path(__file__).read_bytes()), "evidence_sha256": REPORT_HASH,
          "audit_sha256": AUDIT_HASH, "class": name, "vtable": f"{vt:X}",
          "slots": {key: f"{value:X}" for key, value in slots.items()}, "same_apply_vtables": family,
          "functions": functions, "instruction_path": str(instruction_path),
          "instruction_sha256": sha(instruction_path.read_bytes()), "process_reads": 0,
          "native_calls": 0, "code_export_to_project": False}
destination = ROOT / "build/reports" / ("tooltip-scroll59-static-"+identity+".json")
with destination.open("x", encoding="utf-8") as stream:
    json.dump(result, stream, indent=2)
print(json.dumps({"report": str(destination), **result}, indent=2))
