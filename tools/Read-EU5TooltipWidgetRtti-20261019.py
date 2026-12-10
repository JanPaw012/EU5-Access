"""Exact-EXE RTTI metadata for a possible non-button tooltip root variant.

No process, game calls, executable bytes, instructions or bodies are exported.
The output is an immutable own report, not permission to extend runtime guards.
"""
import datetime
import hashlib
import json
import pathlib
import struct
import uuid

PROJECT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
TARGETS = {"vbox": 0x630FE00, "hbox": 0x630F7E0, "uber_widget": 0x6315CE8,
           "text_baseline": 0x630BC60, "button_control": 0x631BF20}
WIDGET_TD, BUTTON_TD = 0x764EC08, 0x7690410


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def digest(path):
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(chunk)
    return result.hexdigest().upper()


data = EXE.read_bytes()
require(hashlib.sha256(data).hexdigest().upper() == EXPECTED, "EXE_HASH_MISMATCH")
require(data[:2] == b"MZ", "DOS_HEADER")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(64 <= pe < len(data) - 256 and data[pe:pe + 4] == b"PE\0\0", "PE_HEADER")
require(struct.unpack_from("<H", data, pe + 4)[0] == 0x8664, "PE_X64")
optional_size = struct.unpack_from("<H", data, pe + 20)[0]
require(112 <= optional_size <= 4096, "OPTIONAL_HEADER_SIZE")
optional = pe + 24
require(struct.unpack_from("<H", data, optional)[0] == 0x20B, "PE32_PLUS")
image_base = struct.unpack_from("<Q", data, optional + 24)[0]
section_count = struct.unpack_from("<H", data, pe + 6)[0]
require(1 <= section_count <= 96, "SECTION_COUNT")
sections = []
for index in range(section_count):
    at = optional + optional_size + index * 40
    require(at <= len(data) - 40, "SECTION_HEADER_BOUND")
    va, size, offset = struct.unpack_from("<III", data, at + 12)
    flags = struct.unpack_from("<I", data, at + 36)[0]
    require(offset <= len(data) and size <= len(data) - offset, "SECTION_RAW_BOUND")
    sections.append((va, size, offset, flags))


def raw(rva, size):
    matches = [offset + rva - va for va, length, offset, unused in sections
               if va <= rva and size <= length and rva - va <= length - size]
    require(len(matches) == 1, "RVA_BOUND_OR_AMBIGUITY")
    return matches[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, raw(rva, struct.calcsize(fmt)))


def type_name(td):
    start = raw(td + 16, 1)
    limit = min(len(data), start + 512)
    end = data.find(b"\0", start, limit)
    require(end > start, "RTTI_NAME_BOUND")
    raw(td + 16, end - start + 1)
    return data[start:end].decode("ascii")


rows = []
for label, vt in TARGETS.items():
    col = fields(vt - 8, "<Q")[0] - image_base
    signature, object_offset, cd_offset, td, chd, own_rva = fields(col, "<IIIIII")
    require(signature == 1 and own_rva == col, "RTTI_COL_IDENTITY")
    hierarchy_signature, attributes, count, array = fields(chd, "<IIII")
    require(hierarchy_signature == 0 and 1 <= count <= 64, "RTTI_HIERARCHY_BOUND")
    bases = []
    for index in range(count):
        descriptor = fields(array + 4 * index, "<I")[0]
        base_td, contained, mdisp, pdisp, vdisp, base_attributes = fields(descriptor, "<IIiiiI")
        require(contained < count, "RTTI_CONTAINED_BOUND")
        bases.append({"type_descriptor_rva": f"{base_td:X}", "name": type_name(base_td),
                      "contained_bases": contained, "pmd": [mdisp, pdisp, vdisp],
                      "attributes": base_attributes})
    target = fields(vt + 0x190, "<Q")[0] - image_base
    require(any(va <= target < va + size and flags & 0x20000000
                for va, size, unused, flags in sections), "VT190_NOT_EXECUTABLE")
    widget_count = sum(int(row["type_descriptor_rva"], 16) == WIDGET_TD for row in bases)
    pushbutton_count = sum(int(row["type_descriptor_rva"], 16) == BUTTON_TD for row in bases)
    rows.append({"label": label, "vtable_rva": f"{vt:X}", "col_rva": f"{col:X}",
                 "object_offset": object_offset, "constructor_displacement_offset": cd_offset,
                 "type_descriptor_rva": f"{td:X}", "name": type_name(td),
                 "hierarchy_rva": f"{chd:X}", "hierarchy_attributes": attributes,
                 "hierarchy_complete": True, "bases": bases, "widget_base_count": widget_count,
                 "pushbutton_base_count": pushbutton_count, "virtual_190_rva": f"{target:X}",
                 "nonbutton_candidate": object_offset == 0 and cd_offset == 0 and
                                         widget_count == 1 and pushbutton_count == 0})

pdata, pdata_size = struct.unpack_from("<II", data, optional + 112 + 3 * 8)
require(pdata_size % 12 == 0 and pdata_size <= 16 * 1024 * 1024, "PDATA_BOUND")
resolver = 0x31427D0
resolver_matches = []
for offset in range(0, pdata_size, 12):
    low, high, unused = fields(pdata + offset, "<III")
    if low <= resolver < high:
        resolver_matches.append({"requested_rva": f"{resolver:X}", "start_rva": f"{low:X}",
                                 "end_rva": f"{high:X}", "length_hex": f"{high - low:X}",
                                 "exact_start": low == resolver})
require(len(resolver_matches) <= 1, "RESOLVER_BOUND_AMBIGUITY")
require(digest(EXE) == EXPECTED, "EXE_CHANGED_DURING_READ")
report = {"source": "exact_PE_RTTI_and_pdata_not_Ghidra_or_runtime", "exe_sha256": EXPECTED,
          "source_sha256": digest(pathlib.Path(__file__).resolve()), "rows": rows,
          "ui_action_resolver_bounds": resolver_matches, "process_reads": 0,
          "native_game_calls": 0, "input": 0, "target_writes": 0,
          "code_export": False, "runtime_guard_extension_authorized": False}
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%H%M%S-%f")
path = PROJECT / "build/reports" / f"tooltip-widget-rtti-20261019-{stamp}-{uuid.uuid4().hex[:8]}.json"
with path.open("x", encoding="utf-8") as stream:
    json.dump(report, stream, indent=2)
    stream.write("\n")
print(f"TOOLTIP_WIDGET_RTTI_REPORT {path}; code_export=0 process_reads=0")
