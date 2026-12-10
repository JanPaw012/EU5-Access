"""Exact static PE inventory for the unresolved preset point/anchor contract.

No process is opened and no game function is called. The public metadata goes
to a new own JSON report. Independent instructions, when requested by the
reviewed wrapper, go only to its new directory in the existing TEMP project.
Neither instructions nor a game/decompiler body are copied into the workspace.
"""
import argparse
import bisect
import hashlib
import json
import os
import pathlib
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
OUTPUT = PROJECT / "build/reports/preset-pick-geometry-metadata-20261020.json"
VTABLES = (("Button", 0x631BF20), ("Window", 0x6565C10),
           ("UberWidget", 0x6315CE8), ("VBox", 0x630FE00),
           ("HBox", 0x630F7E0), ("LayerRoot", 0x6566B50))
KNOWN_POINT_TEST = 0x30EA0C0

parser = argparse.ArgumentParser()
parser.add_argument("--temporary-instructions", type=pathlib.Path, required=True)
args = parser.parse_args()
temporary = args.temporary_instructions.resolve()
scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
if (not temporary.is_dir() or temporary.parent != scratch or
        not temporary.name.startswith("preset-pick-geometry-20261020-") or
        not temporary.name.endswith(".run") or
        temporary.is_relative_to(PROJECT.resolve())):
    raise SystemExit("INSTRUCTIONS_MUST_STAY_IN_NEW_TEMP_RUN_DIRECTORY")
if OUTPUT.exists():
    raise SystemExit("METADATA_REPORT_ALREADY_EXISTS")
instructions_path = temporary / "independent-instructions.txt"
if instructions_path.exists():
    raise SystemExit("INSTRUCTION_REPORT_ALREADY_EXISTS")

sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
import capstone
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

script_hash = digest(pathlib.Path(__file__))
capstone_path = pathlib.Path(capstone.__file__).resolve()
capstone_hash = digest(capstone_path)
data = SOURCE.read_bytes()
exe_hash = hashlib.sha256(data).hexdigest().upper()
if exe_hash != EXPECTED:
    raise SystemExit("UNSUPPORTED_EXE")
if data[:2] != b"MZ":
    raise SystemExit("INVALID_DOS_HEADER")
pe = struct.unpack_from("<I", data, 0x3C)[0]
if data[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", data, pe+4)[0] != 0x8664:
    raise SystemExit("UNSUPPORTED_PE")
optional = pe+24
optional_size = struct.unpack_from("<H", data, pe+20)[0]
if struct.unpack_from("<H", data, optional)[0] != 0x20B or optional_size < 112+4*8:
    raise SystemExit("UNSUPPORTED_OPTIONAL_HEADER")
base = struct.unpack_from("<Q", data, optional+24)[0]
sections = []
for number in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = optional+optional_size+number*40
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    unused, va, size, raw = struct.unpack_from("<IIII", data, at+8)
    if raw+size > len(data):
        raise SystemExit("INVALID_SECTION_RAW_RANGE")
    sections.append((name, va, size, raw))

def offset(rva, length=1):
    for unused, va, size, raw in sections:
        if va <= rva and 0 < length <= size-(rva-va):
            return raw+rva-va
    raise ValueError("RVA_OUTSIDE_RAW_SECTION")

def in_text(rva):
    return any(name == ".text" and va <= rva < va+size for name, va, size, unused in sections)

pdata_rva, pdata_size = struct.unpack_from("<II", data, optional+112+3*8)
if not pdata_size or pdata_size % 12:
    raise SystemExit("INVALID_PDATA_SIZE")
pdata_at = offset(pdata_rva, pdata_size)
ranges = [struct.unpack_from("<III", data, pdata_at+i)[:2] for i in range(0, pdata_size, 12)]
starts = [start for start, unused in ranges]
if starts != sorted(starts) or len(starts) != len(set(starts)):
    raise SystemExit("INVALID_PDATA_ORDER")

def pdata(rva):
    index = bisect.bisect_right(starts, rva)-1
    if index >= 0 and rva < ranges[index][1]:
        start, end = ranges[index]
        return start, end
    return None

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
slot_records = []
requested = [("PositionOriginAdjustment", 0x30DBAF0), ("PositionAnchorAdjustment", 0x30DBC50)]
for name, vt in VTABLES:
    method_va = struct.unpack_from("<Q", data, offset(vt+0x58, 8))[0]
    if method_va < base or not in_text(method_va-base):
        raise SystemExit("POINT_TEST_SLOT_OUTSIDE_TEXT")
    method = method_va-base
    slot_records.append({"class": name, "vtable_rva": f"{vt:X}", "slot": "58",
                         "method_rva": f"{method:X}", "existing_contract": method == KNOWN_POINT_TEST})
    if method != KNOWN_POINT_TEST and all(value != method for unused, value in requested):
        requested.append((name+"PointTest", method))
if len(requested) > 8:
    raise SystemExit("TARGET_COUNT_LIMIT")

targets = []
instruction_lines = ["SOURCE=independent_Capstone_not_Ghidra_or_runtime", "EXE_SHA256="+exe_hash]
for name, rva in requested:
    record = {"name": name, "rva": f"{rva:X}", "length": None,
              "span_source": None, "refusal": None, "calls": []}
    span = pdata(rva)
    size = 0
    if span:
        start, end = span
        record["pdata_start"] = f"{start:X}"
        record["pdata_end"] = f"{end:X}"
        if start != rva:
            record["refusal"] = "not_exact_pdata_start"
        elif not 0 < end-start <= 4096:
            record["refusal"] = "function_size_limit"
        else:
            size = end-start
            record["span_source"] = "PE_pdata_exact_start"
    else:
        # Only an actual VT method may use the tiny straight-line leaf rule.
        # Missing bounds of either anchor helper are refused, never guessed.
        if rva in (0x30DBAF0, 0x30DBC50):
            record["refusal"] = "anchor_helper_missing_pdata"
        else:
            at = offset(rva, 64)
            for count, instruction in enumerate(decoder.disasm(data[at:at+64], base+rva), 1):
                if count > 16 or instruction.mnemonic.startswith(("j", "loop")) or instruction.mnemonic == "call":
                    break
                if instruction.mnemonic == "ret":
                    size = instruction.address+instruction.size-(base+rva)
                    record["span_source"] = "bounded_linear_return_not_CFG"
                    break
            if not size:
                record["refusal"] = "unknown_leaf_bounds"
    if size:
        record["length"] = f"{size:X}"
        at = offset(rva, size)
        instructions = list(decoder.disasm(data[at:at+size], base+rva))
        if not instructions or sum(item.size for item in instructions) != size:
            raise SystemExit("INSTRUCTION_RANGE_NOT_FULLY_DECODED")
        instruction_lines.append(f"FUNCTION_RVA={rva:X} LENGTH={size:X} NAME={name} SOURCE={record['span_source']}")
        for item in instructions:
            instruction_lines.append(f"{item.address-base:08X} {item.mnemonic} {item.op_str}")
            if item.mnemonic in ("call", "jmp") and len(item.operands) == 1 and item.operands[0].type == CS_OP_IMM:
                target = item.operands[0].imm-base
                if in_text(target):
                    record["calls"].append({"at_rva": f"{item.address-base:X}", "target_rva": f"{target:X}"})
    targets.append(record)

if (digest(SOURCE) != EXPECTED or digest(pathlib.Path(__file__)) != script_hash or
        digest(capstone_path) != capstone_hash):
    raise SystemExit("RESEARCH_INPUT_CHANGED")
with instructions_path.open("x", encoding="utf-8") as handle:
    handle.write("\n".join(instruction_lines)+"\n")
report = {"kind": "PresetPickGeometryStatic20261020", "source": "PE_pdata_and_bounded_Capstone_not_Ghidra_or_runtime",
          "exe_sha256": exe_hash, "script_sha256": script_hash, "capstone_module_sha256": capstone_hash,
          "point_test_slots": slot_records, "targets": targets,
          "game_calls": 0, "process_reads": 0, "game_copy": 0,
          "code_export_workspace": 0, "instructions_temp": str(instructions_path)}
with OUTPUT.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
for record in slot_records:
    print(f"PICK_SLOT class={record['class']} vt={record['vtable_rva']} slot=58 method={record['method_rva']} known={int(record['existing_contract'])}")
for record in targets:
    print(f"PICK_TARGET {record['name']} {record['rva']}:{record['length'] or 'unknown'} refusal={record['refusal'] or 'none'}")
print("PICK_GEOMETRY_METADATA_REPORT "+str(OUTPUT))
print("PICK_GEOMETRY_INSTRUCTIONS_TEMP "+str(instructions_path))
