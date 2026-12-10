"""Exact PE bounds/instructions of the missing input-context gates.

Static only. Instructions stay in existing TEMP; workspace gets metadata.
No process access, input, native call or game copy.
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
TARGETS = {
    0x35159C0: "AfterStackGate",
    0x3515A20: "AfterStackContextId",
    0x3515A90: "BeforeStackContextId",
    0x3515B00: "ContextEventActions",
}
if "--extended" in sys.argv:
    TARGETS = {
        0x350D870: "KeyboardSlotMatchesEvent",
        0x322D530: "GuiKeyFallbackSelector",
        0x322D870: "GuiKeyFocusScope",
        0x322DD70: "GuiKeyFallbackDispatch",
    }


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


scratch = (pathlib.Path(os.environ["TEMP"]) / "eu5-ghidra-static").resolve()
require((scratch / "EU5Static.gpr").is_file() and
        not scratch.is_relative_to(ROOT.resolve()), "EXISTING_TEMP_ONLY")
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
        record = struct.unpack_from("<III", data, offset(chain, 12))
        require(record in bound_set, "UNWIND_PARENT")
    raise ValueError("UNWIND_DEPTH")


roots = {record: unwind_root(record) for record in bounds}
pump_rva = 0x3509290 if "--outer-pump" in sys.argv else 0x35096A0
native_pump_entry = [entry for entry in bounds if entry[0] == pump_rva]
require(len(native_pump_entry) == 1, "PUMP_ENTRY")
native_pump_root = roots[native_pump_entry[0]][0]
def function_spans(rva):
    record = [entry for entry in bounds if entry[0] == rva]
    require(len(record) == 1, "EXACT_PDATA_START")
    root = roots[record[0]]
    return sorted(entry for entry in bounds if roots[entry] == root)


sys.path.insert(0, str(ROOT / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
# Resolve the event matcher from the actual virtual slot and locate only
# validated direct callers of the already reviewed native event pump.
matcher = struct.unpack_from("<Q", data, offset(0x65A2850, 8))[0]-base
require(0 < matcher < 144310272, "MATCHER_SLOT")
if "--extended" not in sys.argv:
    TARGETS[matcher] = "InputSlotMatchesEvent"
callers = []
pointer_refs = []
for va, size, raw in sections:
    cursor = raw
    needle = struct.pack("<Q", base+native_pump_root)
    while True:
        cursor = data.find(needle, cursor, raw+size)
        if cursor < 0:
            break
        pointer_refs.append(f"{va+cursor-raw:X}")
        cursor += len(needle)
    if not (va <= pump_rva < va+size):
        continue
    for opcode, mnemonic in ((b"\xe8", "call"), (b"\xe9", "jmp")):
        cursor = raw
        while True:
            cursor = data.find(opcode, cursor, raw+size-4)
            if cursor < 0:
                break
            site = va+cursor-raw
            if site+5+struct.unpack_from("<i", data, cursor+1)[0] == native_pump_root:
                spans = [entry for entry in bounds if entry[0] <= site and site+5 <= entry[1]]
                if len(spans) == 1:
                    begin, end, _ = spans[0]
                    block = data[offset(begin, end-begin):offset(begin, end-begin)+end-begin]
                    decoded = list(decoder.disasm(block, base+begin))
                    if sum(i.size for i in decoded) == len(block) and any(
                            i.address == base+site and i.mnemonic == mnemonic for i in decoded):
                        owner = roots[spans[0]][0]
                        callers.append(dict(caller_rva=f"{owner:X}", call_rva=f"{site:X}", kind=mnemonic))
                        TARGETS[owner] = "NativeInputPumpCaller"
            cursor += 1
identity = datetime.datetime.now(datetime.timezone.utc).strftime("%H%M%S")+"-"+uuid.uuid4().hex[:10]
instructions = scratch / ("close-route-instructions-20261020-"+identity+".txt")
lines = ["SOURCE=PE_pdata_Capstone", "EXE_SHA256="+EXPECTED]
targets = []
for rva, label in TARGETS.items():
    spans = function_spans(rva)
    require(spans[0][0] == rva, "TARGET_NOT_FUNCTION_ROOT")
    require(all(spans[i-1][1] == spans[i][0] for i in range(1, len(spans))),
            "NONCONTIGUOUS_FUNCTION")
    end, unwind = spans[-1][1], spans[0][2]
    require(0 < end-rva <= 0x5000, "FUNCTION_LIMIT")
    block = data[offset(rva, end-rva):offset(rva, end-rva)+(end-rva)]
    code = list(decoder.disasm(block, base+rva))
    require(sum(i.size for i in code) == len(block), "CONTIGUOUS_INSTRUCTIONS")
    calls = [i.operands[0].imm-base for i in code
             if i.mnemonic == "call" and len(i.operands) == 1 and i.operands[0].type == CS_OP_IMM]
    targets.append(dict(rva=f"{rva:X}", length=f"{end-rva:X}", label=label,
                        unwind_rva=unwind, instruction_count=len(code),
                        direct_calls=[f"{v:X}" for v in calls],
                        span_source="PE_pdata_exact_start_and_unwind_chain",
                        spans=[dict(start=f"{a:X}", end=f"{b:X}", unwind=f"{u:X}") for a, b, u in spans]))
    lines.append("TARGET="+label)
    lines.extend(f"{i.address-base:08X} {i.mnemonic} {i.op_str}" for i in code)
with instructions.open("x", encoding="utf-8") as stream:
    stream.write("\n".join(lines)+"\n")
require(sha(EXE.read_bytes()) == EXPECTED, "EXE_CHANGED")
report = ROOT / "build/reports" / ("close-route-metadata-20261020-"+identity+".json")
with report.open("x", encoding="utf-8") as stream:
    json.dump(dict(kind="CloseRouteStatic20261020", exe=str(EXE), exe_sha256=EXPECTED,
                   script_sha256=sha(pathlib.Path(__file__).read_bytes()), targets=targets, pump_callers=callers,
                   pump_pointer_references=pointer_refs, pump_unwind_root=f"{native_pump_root:X}",
                   instructions=str(instructions), instructions_sha256=sha(instructions.read_bytes()),
                   process_reads=0, native_calls=0, game_copy=0), stream, indent=2)
print("CLOSE_ROUTE_METADATA="+str(report))
for target in targets:
    print("TARGET="+target["rva"]+":"+target["length"]+":"+target["label"])
