"""Bounded, acyclic static CFG of the one measured container point-test.

This is independent instruction evidence, not Ghidra, runtime or permission to
call the function. No target process or text is read. Instructions remain in a
fresh TEMP report; only numeric CFG/provenance metadata enters the workspace.
"""
import datetime
import hashlib
import json
import os
import pathlib
import struct
import sys
import uuid

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
METADATA = PROJECT / "build/reports/preset-pick-geometry-metadata-20261020.json"
METADATA_HASH = "BCD3F66C78B80D52487BBFD1F995623E90C9109C3080567BA35AE676EBBA84BB"
PREFIX = PROJECT / "build/reports/preset-point-test-prefix-20261020.json"
PREFIX_HASH = "047C135087840F49B57522BD3BAB227C3304A7E36728F7C4F60ECAC5DD668355"
OUTPUT = PROJECT / "build/reports/preset-point-test-cfg-20261020.json"
RVA, REGION, OPERATIONS = 0xDBAB20, 256, 128

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

if len(sys.argv) != 1:
    raise SystemExit("NO_ARGUMENTS_ACCEPTED")
if OUTPUT.exists():
    raise SystemExit("CFG_REPORT_ALREADY_EXISTS")
if digest(METADATA) != METADATA_HASH or digest(PREFIX) != PREFIX_HASH:
    raise SystemExit("CFG_EXISTING_EVIDENCE_CHANGED")
metadata = json.loads(METADATA.read_text(encoding="utf-8"))
prefix = json.loads(PREFIX.read_text(encoding="utf-8"))
if (metadata.get("exe_sha256") != EXPECTED or prefix.get("exe_sha256") != EXPECTED or
        prefix.get("region_rva") != RVA or prefix.get("region_bytes") != 64 or
        prefix.get("terminal_kind") != 3 or prefix.get("terminal_rva") != 0xDBAB4B or
        prefix.get("branch_target_rva") != 0xDBAB74 or prefix.get("function_bounds_proof") != 0):
    raise SystemExit("CFG_BRANCH_JUSTIFICATION_MISMATCH")
scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
if not (scratch / "EU5Static.gpr").is_file() or scratch.is_relative_to(PROJECT.resolve()):
    raise SystemExit("CFG_EXISTING_TEMP_PROJECT_REQUIRED")
sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
import capstone
from capstone import (Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM,
                      CS_GRP_CALL, CS_GRP_JUMP, CS_GRP_RET, CS_GRP_IRET, CS_GRP_INT)
capstone_path = pathlib.Path(capstone.__file__).resolve()
capstone_hash = digest(capstone_path)
if capstone_hash != metadata["capstone_module_sha256"]:
    raise SystemExit("CFG_CAPSTONE_CHANGED")
script_hash = digest(pathlib.Path(__file__))
data = SOURCE.read_bytes()
if hashlib.sha256(data).hexdigest().upper() != EXPECTED:
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
optional = pe+24
if data[:2] != b"MZ" or data[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", data, optional)[0] != 0x20B:
    raise SystemExit("CFG_INVALID_PE")
base = struct.unpack_from("<Q", data, optional+24)[0]
optional_size = struct.unpack_from("<H", data, pe+20)[0]
sections = []
for index in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = optional+optional_size+index*40
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    unused, va, size, raw = struct.unpack_from("<IIII", data, at+8)
    if raw+size > len(data):
        raise SystemExit("CFG_INVALID_SECTION")
    sections.append((name, va, size, raw))

def offset(rva, size):
    for name, va, length, raw in sections:
        if va <= rva and 0 < size <= length-(rva-va):
            return raw+rva-va, name
    raise ValueError("CFG_OUTSIDE_RAW_SECTION")

for vt in (0x6315CE8, 0x630FE00, 0x630F7E0, 0x6566B50):
    at, unused = offset(vt+0x58, 8)
    if struct.unpack_from("<Q", data, at)[0] != base+RVA:
        raise SystemExit("CFG_VT_SLOT_MISMATCH")
region_at, section = offset(RVA, REGION)
if section != ".text":
    raise SystemExit("CFG_REGION_NOT_TEXT")
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
instructions = {}
states = {}
edges = []
returns = []
failure = 0  #1range,2decode,3overlap,4call,5indirect,6cycle,7count,8othertransfer
failure_rva = 0

class Refusal(Exception):
    pass

def refuse(reason, at):
    global failure, failure_rva
    failure, failure_rva = reason, at
    raise Refusal()

def walk(at):
    if not RVA <= at < RVA+REGION:
        refuse(1, at)
    if states.get(at) == 1:
        refuse(6, at)
    if states.get(at) == 2:
        return
    if len(instructions) >= OPERATIONS:
        refuse(7, at)
    for prior, item in instructions.items():
        if prior < at < prior+item.size:
            refuse(3, at)
    local = at-RVA
    instruction = next(decoder.disasm(data[region_at+local:region_at+min(REGION, local+15)], base+at, count=1), None)
    if instruction is None or instruction.address != base+at or not instruction.size:
        refuse(2, at)
    end = at+instruction.size
    if end > RVA+REGION:
        refuse(1, at)
    for prior, item in instructions.items():
        if at < prior+item.size and prior < end:
            refuse(3, at)
    instructions[at] = instruction
    states[at] = 1
    if instruction.group(CS_GRP_CALL):
        refuse(4, at)
    if instruction.group(CS_GRP_RET):
        returns.append(at)
    elif instruction.group(CS_GRP_IRET) or instruction.group(CS_GRP_INT) or instruction.mnemonic.startswith(("sys", "hlt", "ud")):
        refuse(8, at)
    elif instruction.group(CS_GRP_JUMP):
        if len(instruction.operands) != 1 or instruction.operands[0].type != CS_OP_IMM:
            refuse(5, at)
        target = instruction.operands[0].imm-base
        edges.append({"from_rva": at, "to_rva": target, "branch": 1})
        walk(target)
        if instruction.mnemonic != "jmp":
            edges.append({"from_rva": at, "to_rva": end, "branch": 0})
            walk(end)
    else:
        edges.append({"from_rva": at, "to_rva": end, "branch": 0})
        walk(end)
    states[at] = 2

try:
    walk(RVA)
except Refusal:
    pass
complete = not failure and bool(returns) and all(value == 2 for value in states.values())
ordered = sorted(instructions)
blocks = []
for at in ordered:
    end = at+instructions[at].size
    if blocks and blocks[-1][1] == at:
        blocks[-1][1] = end
    else:
        blocks.append([at, end])
if (digest(SOURCE) != EXPECTED or digest(METADATA) != METADATA_HASH or digest(PREFIX) != PREFIX_HASH or
        digest(pathlib.Path(__file__)) != script_hash or digest(capstone_path) != capstone_hash):
    raise SystemExit("CFG_INPUT_CHANGED")
identity = datetime.datetime.now(datetime.timezone.utc).strftime("%H%M%S-%f")+"-"+uuid.uuid4().hex
temporary = scratch / ("preset-point-test-cfg-20261020-"+identity+".run")
temporary.mkdir(exist_ok=False)
instruction_path = temporary / "independent-reachable-instructions.txt"
with instruction_path.open("x", encoding="utf-8") as handle:
    handle.write("SOURCE=bounded_acyclic_Capstone_CFG_not_Ghidra_or_runtime\nEXE_SHA256="+EXPECTED+"\n")
    handle.write(f"ENTRY_RVA=DBAB20 REGION_LIMIT=256 OPERATION_LIMIT=128 COMPLETE_REACHABLE_CFG={int(complete)} PE_PDATA_PROOF=0\n")
    for at in ordered:
        item = instructions[at]
        handle.write(f"{at:08X} {item.mnemonic} {item.op_str}\n")
report = {"kind": "PresetPointTestBoundedCfg20261020", "exe_sha256": EXPECTED,
          "script_sha256": script_hash, "metadata_sha256": METADATA_HASH, "prefix_sha256": PREFIX_HASH,
          "capstone_module_sha256": capstone_hash, "entry_rva": RVA,
          "region_limit": REGION, "operation_limit": OPERATIONS, "instructions": len(instructions),
          "complete_reachable_cfg": int(complete), "failure": failure, "failure_rva": failure_rva,
          "returns": returns, "edges": edges, "reachable_ranges": blocks,
          "reachable_bytes": sum(end-start for start, end in blocks),
          "span_bytes": blocks[-1][1]-RVA if blocks else 0, "contiguous": int(len(blocks) == 1),
          "pe_pdata_proof": 0, "native_call_permission": 0, "game_calls": 0, "process_reads": 0,
          "code_export_workspace": 0, "instructions_temp": str(instruction_path)}
with OUTPUT.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
print(f"PICK_POINT_CFG entry=DBAB20 complete={int(complete)} failure={failure} failure_rva={failure_rva:X} instructions={len(instructions)} returns={len(returns)} span={report['span_bytes']:X} contiguous={int(len(blocks)==1)} pdata=0 native_permission=0")
print("PICK_POINT_CFG_REPORT "+str(OUTPUT))
print("PICK_POINT_CFG_INSTRUCTIONS_TEMP "+str(instruction_path))
