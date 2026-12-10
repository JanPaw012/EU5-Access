"""Exact PE metadata for three measured GUI record extractors, not runtime.

No game process, invocation, instruction listing, bytes or decompiled body is
exported. Pdata supplies exact function bounds; a missing pdata entry may use
only a unique straight-line return within128 bytes/24 operations. Otherwise
the length is refused. Output is an immutable new own metadata report.
"""
import bisect
import hashlib
import json
import pathlib
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
OUTPUT = PROJECT / "build/reports/diplomacy-source-record-getters-metadata-20261019.json"
if OUTPUT.exists():
    raise SystemExit("REPORT_ALREADY_EXISTS")
sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM
from capstone.x86_const import X86_REG_RIP

script_hash = hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest().upper()
data = SOURCE.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != EXPECTED:
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
opt_size = struct.unpack_from("<H", data, pe+20)[0]
base = struct.unpack_from("<Q", data, pe+48)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = pe+24+opt_size+i*40
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    unused, va, size, raw = struct.unpack_from("<IIII", data, at+8)
    sections.append((name, va, size, raw))

def offset(rva, length=1):
    for unused, va, size, raw in sections:
        if va <= rva and length <= size-(rva-va):
            return raw+rva-va
    raise ValueError("RVA_RANGE_OUTSIDE_RAW_SECTION")

def in_text(rva):
    return any(name == ".text" and va <= rva < va+size for name, va, size, unused in sections)

pv, psz = struct.unpack_from("<II", data, pe+24+112+3*8)
if psz % 12:
    raise SystemExit("INVALID_PDATA_SIZE")
ranges = [struct.unpack_from("<III", data, offset(pv)+i)[:2] for i in range(0, psz, 12)]
starts = [s for s, unused in ranges]

def pdata(rva):
    index = bisect.bisect_right(starts, rva)-1
    if index >= 0 and rva < ranges[index][1]:
        begin, end = ranges[index]
        return {"start": f"{begin:X}", "end": f"{end:X}", "length": f"{end-begin:X}", "exact_start": begin == rva}
    return None

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
results = []
for name, rva in (("RelationTypeRecord", 0x13BD5F0), ("RelationDescRecord", 0x13BD510),
                  ("InternationalOrganizationRecord", 0x3B6B0C0)):
    entry = {"name": name, "rva": f"{rva:X}", "pdata": pdata(rva), "length": None,
             "span_source": None, "memory_fields": [], "global_rvas": [], "calls": []}
    if not in_text(rva):
        raise SystemExit("KNOWN_EXTRACTOR_NOT_IN_TEXT")
    span = entry["pdata"]
    if span and not span["exact_start"]:
        entry["refusal"] = "not_exact_pdata_start"
        results.append(entry)
        continue
    size = int(span["length"], 16) if span else 128
    if not 0 < size <= 4096:
        entry["refusal"] = "function_size_limit"
        results.append(entry)
        continue
    at = offset(rva, size)
    instructions = list(decoder.disasm(data[at:at+size], base+rva))
    accepted = bool(span)
    selected = []
    for number, inst in enumerate(instructions, 1):
        if not span and (number > 24 or inst.mnemonic.startswith(("j", "loop")) or inst.mnemonic == "call"):
            entry["refusal"] = "nonlinear_or_operation_limit"
            break
        selected.append(inst)
        if not span and inst.mnemonic in ("ret", "retf"):
            accepted = True
            size = inst.address+inst.size-(base+rva)
            break
    if not accepted:
        entry.setdefault("refusal", "no_linear_return_within_bound")
    else:
        entry["length"] = f"{size:X}"
        entry["span_source"] = "PE_pdata" if span else "bounded_linear_return_not_CFG"
    for inst in selected:
        for operand in inst.operands:
            if operand.type == CS_OP_MEM:
                field = {"at": f"{inst.address-base:X}", "base": inst.reg_name(operand.mem.base),
                         "index": inst.reg_name(operand.mem.index), "offset": operand.mem.disp,
                         "width": operand.size, "read": bool(operand.access & 1), "write": bool(operand.access & 2)}
                if operand.mem.base == X86_REG_RIP:
                    target = inst.address+inst.size+operand.mem.disp-base
                    field["rva"] = f"{target:X}"
                    if field["rva"] not in entry["global_rvas"]:
                        entry["global_rvas"].append(field["rva"])
                entry["memory_fields"].append(field)
            if inst.mnemonic in ("call", "jmp") and operand.type == CS_OP_IMM:
                target = operand.imm-base
                if in_text(target):
                    entry["calls"].append({"at": f"{inst.address-base:X}", "rva": f"{target:X}", "pdata": pdata(target)})
    if len(entry["memory_fields"]) > 512 or len(entry["calls"]) > 64:
        raise SystemExit("METADATA_LIMIT")
    results.append(entry)
if hashlib.sha256(SOURCE.read_bytes()).hexdigest().upper() != EXPECTED:
    raise SystemExit("EXE_CHANGED")
if hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest().upper() != script_hash:
    raise SystemExit("SCRIPT_CHANGED")
report = {"source": "PE_pdata_and_bounded_Capstone_metadata_not_Ghidra_or_runtime",
          "exe_sha256": digest, "script_sha256": script_hash, "extractors": results,
          "game_calls": 0, "process_reads": 0, "code_export": 0, "decompiled_bodies": 0}
with OUTPUT.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
for entry in results:
    print(f"EXTRACTOR {entry['name']} {entry['rva']}:{entry['length'] or 'unknown'} source={entry['span_source']} refusal={entry.get('refusal', 'none')}")
print(f"DIPLOMACY_RECORD_GETTERS_METADATA_REPORT {OUTPUT}")
