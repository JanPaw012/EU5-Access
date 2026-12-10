"""Own bounded PE RTTI metadata survey; no native/runtime calls or copied bodies."""
import hashlib
import pathlib
import struct

exe = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
data = exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF":
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
base = struct.unpack_from("<Q", data, pe + 48)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe + 6)[0]):
    at = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0] + 40 * i
    _, va, size, offset = struct.unpack_from("<IIII", data, at + 8)
    flags = struct.unpack_from("<I", data, at + 36)[0]
    sections.append((va, size, offset, flags))


def raw(rva):
    for va, size, offset, _ in sections:
        if va <= rva < va + size:
            return offset + rva - va
    raise ValueError(hex(rva))


def fields(rva, fmt):
    return struct.unpack_from(fmt, data, raw(rva))


def typename(td):
    start = raw(td + 16)
    end = data.find(b"\0", start, start + 2048)
    if end < 0:
        raise ValueError("RTTI_NAME_LIMIT")
    return data[start:end].decode("ascii")


def executable(rva):
    return any(va <= rva < va + size and flags & 0x20000000
               for va, size, _, flags in sections)


lines = ["SOURCE=exact PE RTTI metadata; no Ghidra/runtime", "EXE=" + str(exe),
         "EXE_SHA256=" + digest]
for vt in (0x62F0648, 0x642D7C0, 0x642DB60):
    col = fields(vt - 8, "<Q")[0] - base
    signature, offset, cd_offset, td, chd, self_rva = fields(col, "<IIIIII")
    assert signature == 1 and self_rva == col
    lines.append(f"VTABLE={vt:X} COL={col:X} NAME={typename(td)} OBJECT_OFFSET={offset:X} CD_OFFSET={cd_offset:X}")
    sig, attrs, count, array = fields(chd, "<IIII")
    assert count <= 32
    lines.append(f"HIERARCHY={chd:X} SIGNATURE={sig:X} ATTRIBUTES={attrs:X} COUNT={count}")
    for i in range(count):
        bcd = fields(array + 4 * i, "<I")[0]
        btd, contained, mdisp, pdisp, vdisp, battrs = fields(bcd, "<IIiiiI")
        lines.append(f"BASE[{i}] DESC={bcd:X} NAME={typename(btd)} CONTAINED={contained} PMD={mdisp},{pdisp},{vdisp} ATTRIBUTES={battrs:X}")
    for i in range(32):
        target = fields(vt + 8 * i, "<Q")[0] - base
        if not executable(target):
            lines.append(f"SLOTS={i} END_NEXT_QWORD_RVA={target:X}")
            break
        lines.append(f"SLOT[{i}] OFFSET={i*8:X} FUNCTION_RVA={target:X}")
    else:
        raise ValueError("VTABLE_SLOT_LIMIT")

report = pathlib.Path("build/reports/tooltip-manager-rtti-metadata-20261008.txt")
report.write_text("\n".join(lines) + "\n", encoding="utf-8")
print("\n".join(lines))
