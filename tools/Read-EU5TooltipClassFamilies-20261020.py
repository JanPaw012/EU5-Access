"""Aggregate passive-reader class audit for the exact EU5 EXE.

The old RTTI inventory supplies classes with overridden dispatch; an independent
bounded .rdata search adds tables sharing the common dispatch. Export metadata
only, never code, game resources, document text or a runtime admission list.
"""
import collections
import datetime
import hashlib
import json
import pathlib
import re
import struct
import uuid

PROJECT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
SEED = PROJECT / "build/reports/20260926-210454-319-offline.json"
READER = PROJECT / "native/tooltip_natural_read.inc"
COMMON, WIDGET_TD, TEXT = 0x30E1E90, 0x764EC08, 0x630BC60


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


data = EXE.read_bytes()
require(hashlib.sha256(data).hexdigest().upper() == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE_HEADER")
optional = pe + 24
require(struct.unpack_from("<H", data, optional)[0] == 0x20B, "PE32_PLUS")
base = struct.unpack_from("<Q", data, optional+24)[0]
section_start = optional + struct.unpack_from("<H", data, pe+20)[0]
count = struct.unpack_from("<H", data, pe+6)[0]
require(0 < count <= 96, "SECTION_COUNT")
sections = []
for i in range(count):
    at = section_start + i*40
    name = data[at:at+8].split(b"\0")[0].decode("ascii")
    va, size, raw = struct.unpack_from("<III", data, at+12)
    flags = struct.unpack_from("<I", data, at+36)[0]
    require(raw+size <= len(data), "SECTION_BOUND")
    sections.append((name, va, size, raw, flags))


def raw(rva, size):
    matches = [offset+rva-va for unused, va, length, offset, flags in sections
               if va <= rva and 0 < size <= length-(rva-va)]
    require(len(matches) == 1, "RVA_BOUND")
    return matches[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, raw(rva, struct.calcsize(fmt)))


def type_name(td):
    start = raw(td+16, 1)
    end = data.find(b"\0", start, start+512)
    require(end > start, "RTTI_NAME_BOUND")
    raw(td+16, end-start+1)
    return data[start:end].decode("ascii")


def executable(rva):
    return any(va <= rva < va+size and flags & 0x20000000
               for unused, va, size, offset, flags in sections)


def table(vt):
    col = fields(vt-8, "<Q")[0]-base
    sig, off, cd, td, chd, own = fields(col, "<IIIIII")
    require(sig == 1 and col == own, "COL_IDENTITY")
    sig, attributes, count, array = fields(chd, "<IIII")
    require(sig == 0 and 0 < count <= 128, "HIERARCHY_BOUND")
    bases = []
    for i in range(count):
        bcd = fields(array+4*i, "<I")[0]
        btd, contained, mdisp, pdisp, vdisp, battr = fields(bcd, "<IIiiiI")
        require(contained < count, "BASE_BOUND")
        bases.append({"td": f"{btd:X}", "name": type_name(btd),
                      "pmd": [mdisp, pdisp, vdisp], "attributes": battr})
    require(sum(int(b["td"], 16) == WIDGET_TD for b in bases) == 1, "NOT_SINGLE_WIDGET")
    require(off == 0 and cd == 0, "NOT_PRIMARY_OBJECT")
    slots = [fields(vt+s, "<Q")[0]-base for s in (0x70, 0x78, 0xC8)]
    require(all(executable(s) for s in slots), "SLOT_NOT_EXECUTABLE")
    return {"vtable": f"{vt:X}", "name": type_name(td), "bases": bases,
            "dispatch": f"{slots[0]:X}", "apply": f"{slots[1]:X}",
            "flush": f"{slots[2]:X}", "rtti_complete": True}


reader = READER.read_text(encoding="utf-8")
group = re.search(r"static const uint32_t apply_rva\[\]=\{([^}]+)\}", reader)
require(group is not None, "READER_APPLY_LIST")
known_apply = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)u", group[1])}
require(len(known_apply) == 13, "READER_APPLY_LIST_CHANGED_REVIEW_TOOL")
require("vt==base+0x656D6E8u && apply==base+0x312F780u" in reader,
        "READER_EXACT_CONTAINER_PAIR_CHANGED_REVIEW_TOOL")


def route_reason(vt, dispatch, apply, flush):
    if dispatch != COMMON:
        return "dispatch_contract_missing"
    if flush not in (0xAE3000, 0x322A970):
        return "flush_contract_missing"
    if apply not in known_apply and (vt, apply) != (0x656D6E8, 0x312F780):
        return "apply_contract_missing"
    if (vt == TEXT) != (apply in (0xE0DA10, 0x3237E40)):
        return "text_identity_mismatch"
    return "method_route_known_not_runtime_admission"


# Negative controls: a shared method alone does not admit another container;
# exact TEXT identity, dispatch and flush are independent restrictions.
checks = [
    (route_reason(0x656D6E8, COMMON, 0x312F780, 0xAE3000), "method_route_known_not_runtime_admission"),
    (route_reason(0x656C308, COMMON, 0x312F780, 0xAE3000), "apply_contract_missing"),
    (route_reason(TEXT, COMMON, 0xE0DA10, 0xAE3000), "method_route_known_not_runtime_admission"),
    (route_reason(0x1234, COMMON, 0xE0DA10, 0xAE3000), "text_identity_mismatch"),
    (route_reason(TEXT, COMMON+1, 0xE0DA10, 0xAE3000), "dispatch_contract_missing"),
    (route_reason(TEXT, COMMON, 0xE0DA10, 0xAE3001), "flush_contract_missing"),
]
require(all(a == b for a, b in checks), "ROUTE_NEGATIVE_CONTROLS")

seed = json.loads(SEED.read_text(encoding="utf-8-sig"))
require(any(EXPECTED.lower() in n.lower() for n in seed["Notes"]), "SEED_EXE_PROVENANCE")
candidates = collections.defaultdict(set)
for entry in seed["Entries"]:
    if entry["Area"] == "Klasy RTTI":
        match = re.search(r"RVA: 0x([0-9A-Fa-f]+)\.", entry["Details"])
        require(match is not None, "SEED_RVA")
        candidates[int(match[1], 16)].add("prior_RTTI_inventory_rechecked")
seed_count = len(candidates)
require(seed_count == 78, "SEED_INVENTORY_CHANGED")

needle = struct.pack("<Q", base+COMMON)
search_hits = 0
for name, va, size, offset, flags in sections:
    if name != ".rdata":
        continue
    pos = data.find(needle, offset, offset+size)
    while pos >= 0:
        search_hits += 1
        require(search_hits <= 4096, "COMMON_DISPATCH_SEARCH_BOUND")
        vt = va+pos-offset-0x70
        if vt % 8 == 0 and vt >= va+8 and vt+0xD0 <= va+size:
            candidates[vt].add("bounded_rdata_common_dispatch_search")
        pos = data.find(needle, pos+8, offset+size)

rows, rejected = [], collections.Counter()
for vt, origins in sorted(candidates.items()):
    try:
        row = table(vt)
    except (ValueError, UnicodeError, struct.error) as error:
        require("prior_RTTI_inventory_rechecked" not in origins, "SEED_VALIDATION_"+str(error))
        rejected[str(error)] += 1
        continue
    row["origins"] = sorted(origins)
    row["reader_method_route"] = route_reason(vt, *(int(row[k], 16) for k in ("dispatch", "apply", "flush")))
    rows.append(row)
require({0x630BC60, 0x6315CE8, 0x656D6E8, 0x657F3A8}.issubset(
    {int(row["vtable"], 16) for row in rows}), "REPRESENTATIVE_CLASS_MISSING")
families = collections.defaultdict(list)
for row in rows:
    families[(row["dispatch"], row["apply"], row["flush"], row["reader_method_route"])].append(row["vtable"])
require(sha(EXE) == EXPECTED, "EXE_CHANGED_AFTER")
report = {"kind": "TooltipClassFamilyAudit20261020", "source": "exact_PE_RTTI_slots_not_Ghidra_or_runtime",
          "exe_sha256": EXPECTED, "script_sha256": sha(pathlib.Path(__file__)),
          "reader_sha256": sha(READER), "seed_sha256": sha(SEED), "seed_count": seed_count,
          "common_dispatch_search_hits": search_hits, "rejected_search_candidates": dict(rejected),
          "negative_controls": len(checks), "class_count": len(rows), "method_family_count": len(families),
          "route_counts": dict(collections.Counter(row["reader_method_route"] for row in rows)),
          "families": [{"dispatch": k[0], "apply": k[1], "flush": k[2],
                        "reader_method_route": k[3], "vtables": v} for k, v in sorted(families.items())],
          "rows": rows, "process_reads": 0, "native_calls": 0, "code_export": 0,
          "runtime_guard_extension_authorized": False,
          "limitations": ["No proof these classes occur inside a tooltip or are currently visible.",
                          "Known method route still requires properties, models, source and two final checks.",
                          "Classes overriding dispatch outside the seed inventory may remain unenumerated."]}
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%H%M%S-%f")
out = PROJECT / "build/reports" / f"tooltip-class-families-20261020-{stamp}-{uuid.uuid4().hex[:8]}.json"
with out.open("x", encoding="utf-8") as stream:
    json.dump(report, stream, indent=2)
    stream.write("\n")
print("TOOLTIP_CLASS_FAMILY_AUDIT_PASS classes="+str(len(rows))+" families="+str(len(families))+" report="+str(out))
