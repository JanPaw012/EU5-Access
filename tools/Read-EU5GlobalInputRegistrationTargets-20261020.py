"""Own exact-PE metadata only: locate public global-input parser references.

This does not open a process, call game code, change Ghidra or copy code into
the workspace. Only public string and instruction addresses plus PE bounds
are reported. They select the next targeted existing-TEMP Ghidra operation.
"""
import bisect
import hashlib
import json
import pathlib
import re
import struct

PROJECT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
OUTPUT = PROJECT / "build/reports/global-input-registration-targets-20261020.json"
if OUTPUT.exists():
    raise SystemExit("REPORT_ALREADY_EXISTS")
data = SOURCE.read_bytes()
if hashlib.sha256(data).hexdigest().upper() != EXPECTED:
    raise SystemExit("EXE_MISMATCH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
if data[:2] != b"MZ" or data[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", data, pe+4)[0] != 0x8664:
    raise SystemExit("PE_MISMATCH")
optional = pe+24
if struct.unpack_from("<H", data, optional)[0] != 0x20B:
    raise SystemExit("OPTIONAL_HEADER_MISMATCH")
base = struct.unpack_from("<Q", data, optional+24)[0]
sections = []
for index in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = optional+struct.unpack_from("<H", data, pe+20)[0]+40*index
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    virtual, size, raw = struct.unpack_from("<III", data, at+12)
    if raw+size > len(data):
        raise SystemExit("SECTION_OUTSIDE_FILE")
    sections.append((name, virtual, size, raw))

def offset(rva, length):
    for _, va, size, raw in sections:
        if va <= rva and 0 < length <= size-(rva-va):
            return raw+rva-va
    raise ValueError("RVA_OUTSIDE_SECTION")

pdata, length = struct.unpack_from("<II", data, optional+112+3*8)
if not length or length % 12:
    raise SystemExit("PDATA_MISMATCH")
at = offset(pdata, length)
ranges = [struct.unpack_from("<III", data, at+i)[:2] for i in range(0, length, 12)]
starts = [start for start, _ in ranges]
if starts != sorted(starts):
    raise SystemExit("PDATA_ORDER")

def span(rva):
    index = bisect.bisect_right(starts, rva)-1
    if index >= 0 and rva < ranges[index][1]:
        start, end = ranges[index]
        return {"start": f"{start:X}", "end": f"{end:X}", "length": f"{end-start:X}"}
    return None

# Search only these fixed public parser identifiers. No private strings are
# materialized or exported. References are syntactic RIP LEAs, not call proof.
identifiers = (b"use_global_input_instance\0", b"input_action\0", b"close_window\0")
targets = {}
for name, va, size, raw in sections:
    if name != ".rdata":
        continue
    block = data[raw:raw+size]
    for identifier in identifiers:
        for match in re.finditer(re.escape(identifier), block):
            rva = va+match.start()
            targets[rva] = identifier[:-1].decode("ascii")
    # Public string descriptors may be referenced rather than the text.
    direct = list(targets.items())
    for rva, identifier in direct:
        for match in re.finditer(re.escape(struct.pack("<Q", base+rva)), block):
            targets[va+match.start()] = identifier+":pointer_slot"

references = []
for name, va, size, raw in sections:
    if name != ".text":
        continue
    block = data[raw:raw+size]
    for match in re.finditer(rb"[\x48\x4C]\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]", block):
        start = match.start()
        if start+7 > size:
            continue
        target = va+start+7+struct.unpack_from("<i", block, start+3)[0]
        if target in targets:
            references.append({"at": f"{va+start:X}", "target": f"{target:X}",
                               "public_identifier": targets[target], "pdata": span(va+start)})
if len(targets) > 128 or len(references) > 128:
    raise SystemExit("TARGET_LIMIT")
if hashlib.sha256(SOURCE.read_bytes()).hexdigest().upper() != EXPECTED:
    raise SystemExit("SOURCE_CHANGED")
report = {"kind": "GlobalInputRegistrationTargets20261020", "exe_sha256": EXPECTED,
          "source": "PE_and_syntactic_RIP_LEA_not_Ghidra_or_runtime",
          "script_sha256": hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest().upper(),
          "public_targets": [{"rva": f"{at:X}", "identifier": identifier} for at, identifier in sorted(targets.items())],
          "references": references, "process_reads": 0, "native_calls": 0, "code_export": 0}
with OUTPUT.open("x", encoding="utf-8") as handle:
    json.dump(report, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
for reference in references:
    print(json.dumps(reference, separators=(",", ":")))
print("REPORT", OUTPUT)
