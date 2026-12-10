"""One exact container method: PE slot/pdata and independent instructions.

No process or native call. Code stays in existing TEMP; workspace receives
only numeric metadata and hashes. This does not authorize a game action.
"""
import hashlib
import json
import os
import pathlib
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
RVA, LENGTH, VT = 0x312F780, 0x1C4, 0x656D6E8
SCRATCH = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
GHIDRA = SCRATCH / "tooltip-container-apply-e18c-20261020-312f780-a9428c31.txt"
INSTRUCTIONS = SCRATCH / "tooltip-container-apply-instructions-20261020-a9428c31.txt"
REPORT = PROJECT / "build/reports/tooltip-container-apply-static-20261020.json"


def require(value, reason):
    if not value:
        raise ValueError(reason)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


require(SCRATCH.is_dir() and not SCRATCH.is_relative_to(PROJECT.resolve()), "TEMP_ONLY")
require(not REPORT.exists() and not INSTRUCTIONS.exists(), "OUTPUT_EXISTS")
ghidra = GHIDRA.read_text(encoding="utf-8")
require("GHIDRA_VERSION=12.1.4" in ghidra and EXPECTED.lower() in ghidra and
        "FUNCTION RVA=312F780 NAME=TooltipContainerApply" in ghidra, "GHIDRA_PROVENANCE")
data = EXE.read_bytes()
require(hashlib.sha256(data).hexdigest().upper() == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE_HEADER")
optional = pe + 24
require(struct.unpack_from("<H", data, optional)[0] == 0x20B, "PE32_PLUS")
base = struct.unpack_from("<Q", data, optional+24)[0]
section_start = optional + struct.unpack_from("<H", data, pe+20)[0]
count = struct.unpack_from("<H", data, pe+6)[0]
require(0 < count <= 96, "SECTION_COUNT")
sections = []
for i in range(count):
    at = section_start + i*40
    virtual, size, raw = struct.unpack_from("<III", data, at+12)
    require(raw+size <= len(data), "SECTION_BOUND")
    sections.append((virtual, size, raw))


def offset(rva, size):
    matches = [raw+rva-va for va, length, raw in sections
               if va <= rva and 0 < size <= length-(rva-va)]
    require(len(matches) == 1, "RVA_BOUND")
    return matches[0]


for slot, method in ((0x70, 0x30E1E90), (0x78, RVA), (0xC8, 0xAE3000)):
    require(struct.unpack_from("<Q", data, offset(VT+slot, 8))[0] == base+method, "VT_SLOT")
pdata, size = struct.unpack_from("<II", data, optional+112+24)
require(size % 12 == 0, "PDATA_SIZE")
at = offset(pdata, size)
bounds = [(start, end) for start, end, unwind in struct.iter_unpack("<III", data[at:at+size]) if start == RVA]
require(bounds == [(RVA, RVA+LENGTH)], "PDATA_EXACT_BOUND")

sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
import capstone
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
code = list(decoder.disasm(data[offset(RVA, LENGTH):offset(RVA, LENGTH)+LENGTH], base+RVA))
require(0 < len(code) <= 200 and sum(i.size for i in code) == LENGTH, "CONTIGUOUS_METHOD")
transfers = [i.address-base for i in code if i.mnemonic in ("jmp", "call") and
             len(i.operands) == 1 and i.operands[0].type == CS_OP_IMM and
             i.operands[0].imm == base+0x30E1EB0]
require(len(transfers) == 1, "COMMON_WIDGET_FALLBACK")
constants = {o.imm for i in code if i.mnemonic == "cmp" for o in i.operands if o.type == CS_OP_IMM}
require({0x2F, 0x3CA}.issubset(constants), "CONTAINER_PROPERTY_BRANCHES")
lines = ["SOURCE=PE_pdata_Capstone_independent_of_Ghidra_runtime", "EXE_SHA256="+EXPECTED]
lines += [f"{i.address-base:08X} {i.bytes.hex()} {i.mnemonic} {i.op_str}" for i in code]
with INSTRUCTIONS.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
require(sha(EXE) == EXPECTED, "EXE_CHANGED_AFTER")
report = dict(exe_sha256=EXPECTED, script_sha256=sha(pathlib.Path(__file__)),
              kind="TooltipContainerApplyStatic20261020", vtable_rva=VT, method_rva=RVA,
              length=LENGTH, span_source="PE_pdata_exact_start", instruction_count=len(code),
              fallback_rva=0x30E1EB0, fallback_transfer_rva=transfers[0],
              property_ids=[0x2F, 0x3CA], ghidra_report=str(GHIDRA), ghidra_sha256=sha(GHIDRA),
              instruction_report=str(INSTRUCTIONS), instruction_sha256=sha(INSTRUCTIONS),
              capstone_module_sha256=sha(pathlib.Path(capstone.__file__)),
              process_reads=0, native_calls=0, game_copy=0, code_export_workspace=0)
with REPORT.open("x", encoding="utf-8") as stream:
    json.dump(report, stream, indent=2)
print("CONTAINER_APPLY_STATIC_PASS report="+str(REPORT))
