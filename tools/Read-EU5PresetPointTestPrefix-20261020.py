"""Observe at most64 static bytes at one already verified VT method.

This is a diagnostic prefix, NOT a function-bound discovery or a decompile
permission. Stop at the first branch/call/return. Instructions stay in TEMP;
the new workspace JSON contains numeric offsets and provenance only.
"""
import argparse
import hashlib
import json
import os
import pathlib
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
METADATA = PROJECT / "build/reports/preset-pick-geometry-metadata-20261020.json"
METADATA_HASH = "BCD3F66C78B80D52487BBFD1F995623E90C9109C3080567BA35AE676EBBA84BB"
OUTPUT = PROJECT / "build/reports/preset-point-test-prefix-20261020.json"
RVA = 0xDBAB20
REGION = 64

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

parser = argparse.ArgumentParser()
parser.add_argument("--temporary-output", type=pathlib.Path, required=True)
args = parser.parse_args()
temporary = args.temporary_output.resolve()
scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
if (not temporary.is_dir() or temporary.parent != scratch or
        not temporary.name.startswith("preset-pick-geometry-20261020-") or
        not temporary.name.endswith(".run") or temporary.is_relative_to(PROJECT.resolve())):
    raise SystemExit("PREFIX_REQUIRES_NEW_TEMP_RUN_DIRECTORY")
instruction_path = temporary / "point-test-prefix-instructions.txt"
if OUTPUT.exists() or instruction_path.exists():
    raise SystemExit("PREFIX_OUTPUT_EXISTS")
if digest(METADATA) != METADATA_HASH:
    raise SystemExit("EXISTING_METADATA_CHANGED")
metadata = json.loads(METADATA.read_text(encoding="utf-8"))
if metadata.get("exe_sha256") != EXPECTED or metadata.get("kind") != "PresetPickGeometryStatic20261020":
    raise SystemExit("EXISTING_METADATA_PROFILE_MISMATCH")
slots = {item["vtable_rva"]: item for item in metadata["point_test_slots"]}
for vt in ("6315CE8", "630FE00", "630F7E0", "6566B50"):
    if slots.get(vt, {}).get("method_rva") != "DBAB20" or slots[vt]["slot"] != "58":
        raise SystemExit("PREFIX_NOT_KNOWN_VT_METHOD")

sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
import capstone
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM
capstone_path = pathlib.Path(capstone.__file__).resolve()
capstone_hash = digest(capstone_path)
if capstone_hash != metadata["capstone_module_sha256"]:
    raise SystemExit("CAPSTONE_MODULE_CHANGED")
script_hash = digest(pathlib.Path(__file__))
data = SOURCE.read_bytes()
if hashlib.sha256(data).hexdigest().upper() != EXPECTED:
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
optional = pe+24
if data[:2] != b"MZ" or data[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", data, optional)[0] != 0x20B:
    raise SystemExit("INVALID_PE_PROFILE")
base = struct.unpack_from("<Q", data, optional+24)[0]
optional_size = struct.unpack_from("<H", data, pe+20)[0]
sections = []
for index in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = optional+optional_size+index*40
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    unused, va, size, raw = struct.unpack_from("<IIII", data, at+8)
    if raw+size > len(data):
        raise SystemExit("INVALID_PE_SECTION")
    sections.append((name, va, size, raw))

def offset(rva, length):
    for name, va, size, raw in sections:
        if va <= rva and 0 < length <= size-(rva-va):
            return raw+rva-va, name
    raise ValueError("PREFIX_OUTSIDE_RAW_SECTION")

for vt in (0x6315CE8, 0x630FE00, 0x630F7E0, 0x6566B50):
    at, unused = offset(vt+0x58, 8)
    if struct.unpack_from("<Q", data, at)[0] != base+RVA:
        raise SystemExit("CURRENT_STATIC_VT_SLOT_CHANGED")
at, section = offset(RVA, REGION)
if section != ".text":
    raise SystemExit("PREFIX_NOT_TEXT")
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
lines = ["SOURCE=independent_Capstone_not_Ghidra_or_runtime", "EXE_SHA256="+EXPECTED,
         "REGION_RVA=DBAB20 REGION_READ_BYTES=64 FUNCTION_BOUNDS_PROOF=0"]
observed = 0
count = 0
terminal_kind = 5  #0unknown,1ret,2jmp,3conditional,4call,5limit,6gap,7othertransfer
terminal_rva = 0
target_rva = 0
for instruction in decoder.disasm(data[at:at+REGION], base+RVA):
    if count == 16:
        break
    if instruction.address != base+RVA+observed:
        terminal_kind = 6
        break
    count += 1
    observed += instruction.size
    lines.append(f"{instruction.address-base:08X} {instruction.mnemonic} {instruction.op_str}")
    mnemonic = instruction.mnemonic
    kind = 1 if mnemonic.startswith("ret") else 2 if mnemonic == "jmp" else 3 if mnemonic.startswith(("j", "loop")) else 4 if mnemonic == "call" else 7 if mnemonic.startswith(("int", "sys", "iret")) else 0
    if kind:
        terminal_kind = kind
        terminal_rva = instruction.address-base
        if len(instruction.operands) == 1 and instruction.operands[0].type == CS_OP_IMM:
            target_rva = instruction.operands[0].imm-base
            if not 0 <= target_rva < 144310272:
                target_rva = 0
        break
if not count:
    terminal_kind = 6
if (digest(SOURCE) != EXPECTED or digest(METADATA) != METADATA_HASH or
        digest(pathlib.Path(__file__)) != script_hash or digest(capstone_path) != capstone_hash):
    raise SystemExit("PREFIX_INPUT_CHANGED")
with instruction_path.open("x", encoding="utf-8") as handle:
    handle.write("\n".join(lines)+"\n")
report = {"kind": "PresetPointTestPrefix20261020", "exe_sha256": EXPECTED,
          "script_sha256": script_hash, "existing_metadata_sha256": METADATA_HASH,
          "capstone_module_sha256": capstone_hash, "region_rva": RVA, "region_bytes": REGION,
          "instructions": count, "observed_prefix_bytes": observed, "terminal_kind": terminal_kind,
          "terminal_rva": terminal_rva, "terminal_offset": terminal_rva-RVA if terminal_rva else 0,
          "branch_target_rva": target_rva, "function_bounds_proof": 0,
          "decompilation_permission": 0, "game_calls": 0, "process_reads": 0,
          "code_export_workspace": 0, "instruction_report_temp": str(instruction_path)}
with OUTPUT.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
print(f"PICK_POINT_PREFIX region=DBAB20 bytes=64 instructions={count} observed_bytes={observed} terminal_kind={terminal_kind} terminal_rva={terminal_rva:X} target_rva={target_rva:X} function_bounds_proof=0")
print("PICK_POINT_PREFIX_REPORT "+str(OUTPUT))
print("PICK_POINT_PREFIX_INSTRUCTIONS_TEMP "+str(instruction_path))
