"""Exact-EXE PE/Capstone metadata for Rules panel APIs; never runs EU5.

Reuses the bounded string-reference/pdata method of survey_gui_api.py and
login_static_bounds.py. Output contains only public API names and numeric
function/call/address bounds, no instructions, executable bytes or decompiled
bodies. It neither opens a process nor edits game/configuration files.
"""
import argparse
import bisect
import hashlib
import json
import pathlib
import struct
import sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
API_NAMES = (
    "ToggleIronmanStatus", "WouldBeIronman", "IsIronmanAvailable", "IsIronman",
    "GetIronmanToolTip", "CanGetAchievements", "GetAchievementsTooltipContent",
    "ResetAllToDefaults", "OnSelectPreset", "GetRulePresets",
    "GetSelectedPresetIndex", "HasValidPresetSelected", "ShowPresetWindow",
    "HidePresetWindow", "IsPresetWindowShown", "SetPresetSaveName",
    "GetPresetSaveName", "OnPresetSaveNameEdit", "OnPresetSaveNameChange",
    "SavePreset", "HasPresetWithName", "DeletePresetAtIndex", "DeletePresetWithName",
)
KNOWN = {
    "ToggleIronmanStatus_wrapper": 0x7920D0,
    "ResetAllToDefaults_wrapper": 0x1E34D00,
    "ShowPresetWindow_wrapper": 0x1E356A0,
    "SetPresetSaveName_wrapper": 0x1E34F20,
    "DeletePresetAtIndex_wrapper": 0x1E34DC0,
    "ApplySettingsAndIronman_wrapper": 0x787610,
    "ApplySettingsAndIronman_body": 0x6F36F0,
    "GetSelectedPresetIndex_wrapper": 0x1E35580,
}
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--profile", choices=("rules-panel", "lobby-sp", "lobby-confirm", "lobby-sort", "lobby-sort-state"), default="rules-panel")
parser.add_argument("--out", type=pathlib.Path)
args = parser.parse_args()
if args.profile == "lobby-sp":
    API_NAMES = ("SetRandomPlayableObserverCharacter", "CanToggleObserve", "ToggleObserve",
                 "ToggleObserveTT", "IsObserver", "ClearPreSelected", "HasSelectedPlayable",
                 "GetSelectedPlayable")
    KNOWN = {}
elif args.profile == "lobby-confirm":
    API_NAMES = ()
    KNOWN = {"ObserverMessageInitialize": 0x2C25180, "ObserverMessageCopy": 0x2B923A0,
             "ObserverCallbackA": 0xE64020, "ObserverCallbackB": 0xE64060}
elif args.profile == "lobby-sort":
    API_NAMES = ("GetSortKeyButton", "GetSortKeys", "GetSortKey", "IsSortedBy", "IsSortedInDescending")
    KNOWN = {"SortKeySortWrapper": 0xA2AC10, "FilteredSortedListToggleAllWrapper": 0xA2B590,
             "CountriesSortSearchGetter": 0xB07470, "CountriesGetterWrapper": 0x148CB60}
elif args.profile == "lobby-sort-state":
    API_NAMES = ()
    KNOWN = {"CountriesSortApply": 0x148B2B0, "SortKeyDefaultDirection": 0xA19E50,
             "SortKeyButtonLookup": 0xA19DB0}
out = (args.out or PROJECT / f"build/reports/{args.profile}-targets-20261018.json").resolve()
report_directory = (PROJECT / "build/reports").resolve()
if out.parent != report_directory or out.exists():
    raise SystemExit("REPORT_PATH_MUST_BE_NEW_FILE_IN_BUILD_REPORTS")
sys.path.insert(0, str(PROJECT / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM
from capstone.x86_const import X86_REG_RIP

data = EXE.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != EXPECTED:
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
optional_size = struct.unpack_from("<H", data, pe + 20)[0]
base = struct.unpack_from("<Q", data, pe + 48)[0]
sections = []
for index in range(struct.unpack_from("<H", data, pe + 6)[0]):
    at = pe + 24 + optional_size + index * 40
    name = data[at:at + 8].split(b"\0")[0].decode("ascii")
    unused, va, size, offset = struct.unpack_from("<IIII", data, at + 8)
    sections.append((name, va, size, offset))

def raw(rva):
    return next(offset + rva - va for unused, va, size, offset in sections
                if va <= rva < va + size)

def rva(raw_offset):
    return next(va + raw_offset - offset for unused, va, size, offset in sections
                if offset <= raw_offset < offset + size)

pdata, length = struct.unpack_from("<II", data, pe + 24 + 112 + 3 * 8)
ranges = [struct.unpack_from("<III", data, raw(pdata) + at)[:2]
          for at in range(0, length, 12)]
starts = [low for low, unused in ranges]

def bounds(address):
    index = bisect.bisect_right(starts, address) - 1
    if index >= 0 and address < ranges[index][1]:
        low, high = ranges[index]
        return {"start": f"{low:X}", "length": f"{high-low:X}", "end": f"{high:X}",
                "exact_start": address == low}
    return None

def in_text(address):
    return any(name == ".text" and va <= address < va + size
               for name, va, size, unused in sections)

decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True
instruction_cache = {}

def instructions(address):
    span = bounds(address)
    if span is None:
        return []
    low, length = int(span["start"], 16), int(span["length"], 16)
    if length > 30000:
        return []
    if low not in instruction_cache:
        instruction_cache[low] = list(decoder.disasm(data[raw(low):raw(low)+length], base+low))
    return instruction_cache[low]

targets, names = {}, {}
for name in API_NAMES:
    needle, locations = name.encode("ascii") + b"\0", []
    position = data.find(needle)
    while position >= 0:
        if position == 0 or data[position-1] == 0:
            location = rva(position)
            locations.append(location)
            targets.setdefault(location, []).append(name)
        position = data.find(needle, position + len(needle))
    names[name] = {"strings": [f"{x:X}" for x in locations], "references": []}

for name, va, size, offset in sections:
    if name != ".text":
        continue
    for opcode in (b"\x48\x8d", b"\x4c\x8d", b"\x48\x8b", b"\x4c\x8b"):
        position = data.find(opcode, offset, offset+size)
        while position >= 0:
            if position+7 <= offset+size and data[position+2] & 0xC7 == 5:
                address = va + position - offset
                target = address+7+struct.unpack_from("<i", data, position+3)[0]
                if target in targets:
                    for inst in instructions(address):
                        if inst.address != base + address:
                            continue
                        if any(op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP
                               and inst.address + inst.size + op.mem.disp == base+target
                               for op in inst.operands):
                            for api in targets[target]:
                                refs = names[api]["references"]
                                if len(refs) >= 8:
                                    raise SystemExit("PUBLIC_API_REFERENCE_LIMIT")
                                refs.append({"instruction": f"{address:X}", "function": bounds(address)})
                        break
            position = data.find(opcode, position+2, offset+size)

def function_metadata(address):
    calls, code_addresses = [], []
    for inst in instructions(address):
        for operand in inst.operands:
            if inst.mnemonic in ("call", "jmp") and operand.type == CS_OP_IMM:
                target = operand.imm-base
                if in_text(target):
                    entry = {"at": f"{inst.address-base:X}", "target": f"{target:X}", "bounds": bounds(target)}
                    if entry not in calls:
                        calls.append(entry)
            if inst.mnemonic == "lea" and operand.type == CS_OP_MEM and operand.mem.base == X86_REG_RIP:
                target = inst.address+inst.size+operand.mem.disp-base
                if in_text(target):
                    entry = {"at": f"{inst.address-base:X}", "target": f"{target:X}", "bounds": bounds(target)}
                    if entry not in code_addresses:
                        code_addresses.append(entry)
    return {"requested": f"{address:X}", "bounds": bounds(address),
            "calls": calls[:64], "code_addresses": code_addresses[:64]}

functions = {name: function_metadata(address) for name, address in KNOWN.items()}
registrations = {}
for entry in names.values():
    for reference in entry["references"]:
        low = int(reference["function"]["start"], 16)
        registrations.setdefault(f"{low:X}", function_metadata(low))
# One metadata-only pointer level exposes wrapper/body candidates for exact
# targeted Ghidra. It does not recursively explore or export code.
candidates = {}
for entry in list(registrations.values()) + list(functions.values()):
    for target in entry["code_addresses"]:
        address = int(target["target"], 16)
        if target["bounds"] and target["bounds"]["exact_start"]:
            candidates.setdefault(f"{address:X}", function_metadata(address))
vtable_targets = {}
if args.profile == "lobby-confirm":
    for name, address in (("ObserverCallbackB", 0x631D8A0), ("ObserverCallbackA", 0x631D768)):
        target = struct.unpack_from("<Q", data, raw(address + 0x10))[0] - base
        if not in_text(target):
            raise SystemExit("OBSERVER_CALLBACK_NOT_IN_TEXT")
        vtable_targets[name] = {"vtable_rva": f"{address:X}", "slot": "10",
                               "target": f"{target:X}", "bounds": bounds(target)}
report = {"source": "PE_pdata_and_Capstone_numeric_metadata_not_Ghidra_or_runtime", "profile": args.profile,
          "exe_sha256": digest, "names": names, "known": functions,
          "registrations": registrations, "wrapper_candidates": candidates, "vtable_targets": vtable_targets,
          "game_calls": 0, "process_reads": 0, "code_export": 0, "decompiled_bodies": 0}
with out.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
for name, entry in functions.items():
    span = entry["bounds"]
    print(f"KNOWN {name} {entry['requested']} bounds={span['start']+':'+span['length'] if span else 'unknown'} lea_code={','.join(x['target'] for x in entry['code_addresses'])}")
for name, entry in names.items():
    print(f"API {name} refs={len(entry['references'])} functions={','.join(x['function']['start']+':'+x['function']['length'] for x in entry['references'])}")
print(f"RULES_PANEL_TARGETS_REPORT {out}; code_export=0 game_calls=0 process_reads=0")
