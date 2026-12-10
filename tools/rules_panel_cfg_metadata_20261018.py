"""Bounded reachable CFG metadata of three exact-EXE leaves; no code export.

Up to0x100 bytes/64 operations per target. Calls record callee pdata bounds
and continue; internal direct branches are followed, external unconditional
tail jumps and indirect jumps are explicit terminals. No instructions/bytes,
decompiled bodies, process reads or game calls are saved.
"""
import argparse
import bisect
import hashlib
import json
import pathlib
import struct
import sys

project = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(project / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM, CS_OP_MEM
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--profile", choices=("rules-panel", "lobbyspfixed", "lobbyobserver", "lobbysort"), default="rules-panel")
options = parser.parse_args()
source = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
if options.profile == "lobbyspfixed":
    targets = (("ClearPreSelected", 0xDCABD0), ("HasSelectedPlayable", 0x2364D60))
    output = project / "build/reports/lobby-sp-fixed-cfg-metadata-20261018.json"
elif options.profile == "lobbyobserver":
    targets = (("ObserverCallbackA", 0xE64020), ("ObserverCallbackB", 0xE64060))
    output = project / "build/reports/lobby-observer-cfg-metadata-20261018.json"
elif options.profile == "lobbysort":
    targets = (("SortKeySortModel", 0xA19800), ("IsSortedByModel", 0xA198F0),
               ("IsSortedDescendingModel", 0xA19950), ("SortKeyDefaultDirection", 0xA19E50))
    output = project / "build/reports/lobby-sort-cfg-metadata-20261018.json"
else:
    targets = (("SetPresetSaveName", 0x1E33790), ("OnSelectPreset", 0x1E33B90),
               ("IsIronmanAvailable", 0x6F2CE0))
    output = project / "build/reports/rules-panel-cfg-metadata-20261018.json"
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
pdata, length = struct.unpack_from("<II", data, pe+24+112+3*8)
ranges = [struct.unpack_from("<III", data, offset(pdata)+at)[:2] for at in range(0, length, 12)]
starts = [low for low, unused in ranges]
def bounds(address):
    index = bisect.bisect_right(starts, address)-1
    if index >= 0 and address < ranges[index][1]:
        low, high = ranges[index]
        return {"start": f"{low:X}", "length": f"{high-low:X}", "exact_start": address == low}
    return None
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
results = []
for name, start in targets:
    limit = start+0x100
    pending, visited, terminals, calls, branches = [start], {}, [], [], []
    memory_operands = []
    refusal = None
    while pending and not refusal:
        address = pending.pop()
        while address not in visited:
            if not start <= address < limit:
                refusal = "flow_outside_bound"
                break
            if any(at < address < at+size for at, size in visited.items()):
                refusal = "branch_into_instruction"
                break
            if len(visited) >= 64:
                refusal = "operation_limit"
                break
            instruction = next(decoder.disasm(data[offset(address):offset(address)+min(15, limit-address)], base+address, count=1), None)
            if instruction is None:
                refusal = "decode_failed"
                break
            visited[address] = instruction.size
            if options.profile == "lobbysort":
                for operand in instruction.operands:
                    if operand.type == CS_OP_MEM:
                        memory_operands.append({"at": f"{address:X}", "size": operand.size,
                            "base": instruction.reg_name(operand.mem.base),
                            "index": instruction.reg_name(operand.mem.index),
                            "displacement": operand.mem.disp, "access": operand.access})
            after = address+instruction.size
            if instruction.mnemonic in ("ret", "retf"):
                terminals.append({"at": f"{address:X}", "kind": "return", "end": f"{after:X}"})
                break
            if instruction.mnemonic == "call":
                target = instruction.operands[0].imm-base if instruction.operands[0].type == CS_OP_IMM else None
                calls.append({"at": f"{address:X}", "direct": target is not None,
                              "target": f"{target:X}" if target is not None else None,
                              "bounds": bounds(target) if target is not None else None})
            elif instruction.mnemonic == "jmp":
                if instruction.operands[0].type != CS_OP_IMM:
                    terminals.append({"at": f"{address:X}", "kind": "indirect_jump", "end": f"{after:X}"})
                    break
                target = instruction.operands[0].imm-base
                if not start <= target < limit:
                    terminals.append({"at": f"{address:X}", "kind": "external_tail_jump",
                                      "target": f"{target:X}", "bounds": bounds(target), "end": f"{after:X}"})
                    break
                branches.append({"at": f"{address:X}", "target": f"{target:X}", "conditional": False})
                pending.append(target)
                break
            elif instruction.mnemonic.startswith("j") or instruction.mnemonic.startswith("loop"):
                if instruction.operands[0].type != CS_OP_IMM:
                    refusal = "indirect_conditional_branch"
                    break
                target = instruction.operands[0].imm-base
                if not start <= target < limit:
                    refusal = "conditional_branch_outside_bound"
                    break
                branches.append({"at": f"{address:X}", "target": f"{target:X}", "conditional": True})
                pending.append(target)
            address = after
    # A late branch target must never have caused two overlapping decodings.
    ordered = sorted(visited)
    if any(a+visited[a] > b for a, b in zip(ordered, ordered[1:])):
        refusal = "overlapping_instruction_decoding"
    high = max((address+size for address, size in visited.items()), default=start)
    accepted = not refusal and bool(terminals)
    entry = {"name": name, "rva": f"{start:X}", "accepted_reachable_cfg": accepted,
             "span": f"{high-start:X}" if accepted else None,
             "span_is": "reachable_CFG_extent_not_pdata_function_boundary", "refusal": refusal,
             "max_bytes": 256, "max_operations": 64, "decoded_operations": len(visited),
             "terminals": terminals, "calls": calls, "branches": branches}
    if options.profile == "lobbysort":
        entry["memory_operand_metadata"] = memory_operands
    results.append(entry)
    print(f"CFG {name} {start:X}:{entry['span'] or 'unknown'} accepted={int(accepted)} refusal={refusal or 'none'} calls={json.dumps(calls, separators=(',', ':'))} terminals={json.dumps(terminals, separators=(',', ':'))}")
with output.open("x", encoding="utf-8") as handle:
    json.dump({"source": "bounded_PE_Capstone_CFG_metadata_not_Ghidra_or_runtime", "profile": options.profile, "exe_sha256": digest,
               "targets": results, "code_export": 0, "game_calls": 0, "process_reads": 0}, handle, indent=2)
    handle.write("\n")
print(f"RULES_PANEL_CFG_METADATA_REPORT {output}")
