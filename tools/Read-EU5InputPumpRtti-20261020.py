"""Resolve the already measured input-pump pointer to bounded PE RTTI.

Metadata only: no process access, instructions, native call, launch or game copy.
The result identifies static types/slots, never a live keyboard recipient.
"""
import datetime
import hashlib
import json
import pathlib
import struct
import uuid

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
REFERENCE = 0x65A2560
PUMP = 0x3509290


def require(value, reason):
    if not value:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


data = EXE.read_bytes()
require(sha(data) == EXPECTED, "EXE_HASH")
pe = struct.unpack_from("<I", data, 0x3C)[0]
require(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0", "PE")
opt = pe+24
require(struct.unpack_from("<H", data, opt)[0] == 0x20B, "PE64")
base = struct.unpack_from("<Q", data, opt+24)[0]
section_at = opt+struct.unpack_from("<H", data, pe+20)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe+6)[0]):
    at = section_at+i*40
    va, size, raw = struct.unpack_from("<III", data, at+12)
    flags = struct.unpack_from("<I", data, at+36)[0]
    require(raw <= len(data) and size <= len(data)-raw, "SECTION_BOUND")
    sections.append((va, size, raw, flags))


def offset(rva, size):
    candidates = [raw+rva-va for va, length, raw, _ in sections
                  if va <= rva and 0 < size <= length-(rva-va)]
    require(len(candidates) == 1, "RVA_BOUND")
    return candidates[0]


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, offset(rva, struct.calcsize(fmt)))


def executable(rva):
    return any(va <= rva < va+size and flags & 0x20000000
               for va, size, _, flags in sections)


def name(td):
    start = offset(td+16, 1)
    end = data.find(b"\0", start, start+512)
    require(end > start, "TYPE_NAME_BOUND")
    offset(td+16, end-start+1)
    value = data[start:end].decode("ascii")
    require(value.startswith(".?A"), "RTTI_NAME")
    return value


require(fields(REFERENCE, "<Q")[0]-base == PUMP, "PUMP_REFERENCE")
matches = []
for distance in range(0, 0x100, 8):
    vt = REFERENCE-distance
    col = fields(vt-8, "<Q")[0]-base
    try:
        signature, object_offset, cd_offset, td, chd, own = fields(col, "<IIIIII")
        if signature != 1 or own != col:
            continue
        signature, attributes, count, array = fields(chd, "<IIII")
        require(signature == 0 and 1 <= count <= 64, "BASE_COUNT")
        bases = []
        for i in range(count):
            descriptor = fields(array+i*4, "<I")[0]
            btd, contained, mdisp, pdisp, vdisp, battrs = fields(descriptor, "<IIiiiI")
            require(contained < count, "BASE_BOUND")
            bases.append(dict(name=name(btd), pmd=[mdisp, pdisp, vdisp], attributes=battrs))
        slots = []
        for slot in range(64):
            target = fields(vt+slot*8, "<Q")[0]-base
            if not executable(target):
                break
            slots.append(dict(offset=f"{slot*8:X}", rva=f"{target:X}"))
        else:
            raise ValueError("VT_SLOT_LIMIT")
        require(distance//8 < len(slots), "REFERENCE_OUTSIDE_VTABLE")
        matches.append(dict(vtable_rva=f"{vt:X}", pump_slot=f"{distance:X}",
                            name=name(td), object_offset=object_offset,
                            constructor_displacement_offset=cd_offset, bases=bases, slots=slots))
    except (ValueError, UnicodeError):
        continue
require(len(matches) == 1, "VTABLE_MISSING_OR_AMBIGUOUS")
require(sha(EXE.read_bytes()) == EXPECTED, "EXE_CHANGED")
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
report = ROOT / "build/reports" / ("input-pump-rtti-"+stamp+".json")
with report.open("x", encoding="utf-8") as stream:
    json.dump(dict(kind="InputPumpStaticRtti20261020", exe_sha256=EXPECTED,
                   script_sha256=sha(pathlib.Path(__file__).read_bytes()), reference_rva=f"{REFERENCE:X}",
                   pump_rva=f"{PUMP:X}", vtable=matches[0], process_reads=0,
                   native_calls=0, game_copy=0, live_recipient_proof=False), stream, indent=2)
print("INPUT_PUMP_RTTI_REPORT="+str(report))
print("TYPE="+matches[0]["name"]+" VT="+matches[0]["vtable_rva"]+" SLOT="+matches[0]["pump_slot"])
