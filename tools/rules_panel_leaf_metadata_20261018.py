"""Read <=0x80 per known Rules leaf; numeric contract metadata, no code export.

Capstone/PE evidence only, not Ghidra or runtime. Reject a candidate length
when any branch/call is encountered before the first return. No game launch,
process access, executable copy, instruction text or decompiled body output.
"""
import hashlib
import json
import pathlib
import struct
import sys

project = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(project / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM, CS_OP_REG
from capstone.x86_const import X86_REG_RIP

source = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
output = project / "build/reports/rules-panel-leaf-metadata-20261018.json"
if output.exists():
    raise SystemExit("REPORT_ALREADY_EXISTS")
data = source.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF":
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
opt = struct.unpack_from("<H", data, pe+20)[0]
base = struct.unpack_from("<Q", data, pe+48)[0]
sections = []
for index in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = pe+24+opt+index*40
    unused, rva, size, raw = struct.unpack_from("<IIII", data, at+8)
    sections.append((rva, size, raw))
def offset(rva):
    return next(raw+rva-begin for begin, size, raw in sections if begin <= rva < begin+size)

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
results = []
for name, address in (("ShowPresetWindow", 0x1E32750), ("HidePresetWindow", 0x1E32760),
                      ("IsPresetWindowShown", 0x1E32770), ("SetPresetSaveName", 0x1E33790),
                      ("OnSelectPreset", 0x1E33B90), ("IsIronmanAvailable", 0x6F2CE0)):
    entry = {"name": name, "rva": f"{address:X}", "max_bytes": 128,
             "accepted_linear_return": False, "length": None, "field_accesses": []}
    count = 0
    for instruction in decoder.disasm(data[offset(address):offset(address)+128], base+address):
        count += 1
        if count > 24:
            entry["refusal"] = "operation_limit"
            break
        if instruction.mnemonic.startswith("j") or instruction.mnemonic.startswith("loop") or instruction.mnemonic == "call":
            entry["refusal"] = "branch_or_call"
            entry["refusal_rva"] = f"{instruction.address-base:X}"
            break
        if instruction.mnemonic in ("ret", "retf"):
            entry["accepted_linear_return"] = True
            entry["length"] = f"{instruction.address+instruction.size-base-address:X}"
            break
        for index, operand in enumerate(instruction.operands):
            if operand.type == CS_OP_MEM:
                field = {"operation": instruction.mnemonic, "operand": index,
                         "base_register": instruction.reg_name(operand.mem.base),
                         "index_register": instruction.reg_name(operand.mem.index),
                         "offset": operand.mem.disp, "width_bytes": operand.size,
                         "read": bool(operand.access & 1), "write": bool(operand.access & 2)}
                if operand.mem.base == X86_REG_RIP:
                    field["global_rva"] = f"{instruction.address+instruction.size+operand.mem.disp-base:X}"
                if len(instruction.operands) == 2:
                    other = instruction.operands[1-index]
                    if other.type == CS_OP_IMM:
                        field["other_immediate"] = other.imm
                    elif other.type == CS_OP_REG:
                        field["other_register"] = instruction.reg_name(other.reg)
                entry["field_accesses"].append(field)
    if not entry["accepted_linear_return"] and "refusal" not in entry:
        entry["refusal"] = "no_return_within_bound"
    entry["decoded_operations"] = count
    results.append(entry)
    print(f"LEAF {name} {address:X}:{entry['length'] or 'unknown'} accepted={int(entry['accepted_linear_return'])} refusal={entry.get('refusal', 'none')} fields={json.dumps(entry['field_accesses'], separators=(',', ':'))}")
with output.open("x", encoding="utf-8") as handle:
    json.dump({"source": "bounded_PE_Capstone_metadata_not_Ghidra_or_runtime", "exe_sha256": digest,
               "leaves": results, "code_export": 0, "game_calls": 0, "process_reads": 0}, handle, indent=2)
    handle.write("\n")
print(f"RULES_PANEL_LEAF_METADATA_REPORT {output}")
