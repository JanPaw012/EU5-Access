"""Exact-image static RTTI/slot subset for settings enum models; no process reads."""
import hashlib
import pathlib
import re
import struct

root = pathlib.Path(__file__).resolve().parents[1]
exe = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
data = exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
assert digest == "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
pe = struct.unpack_from("<I", data, 60)[0]
opt = pe + 24
base = struct.unpack_from("<Q", data, opt + 24)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe + 6)[0]):
    at = opt + struct.unpack_from("<H", data, pe + 20)[0] + 40 * i
    _, va, size, raw = struct.unpack_from("<IIII", data, at + 8)
    sections.append((va, size, raw))

def rva(at):
    for va, size, raw in sections:
        if raw <= at < raw + size:
            return va + at - raw
    raise ValueError(at)

def off(at):
    for va, size, raw in sections:
        if va <= at < va + size:
            return raw + at - va
    raise ValueError(at)

names = {}
for match in re.finditer(rb"\.\?AV[^\x00]{1,300}\x00", data):
    names[rva(match.start() - 16)] = match.group()[:-1].decode("ascii")
enum_td = next(at for at, name in names.items() if name == ".?AVCPdxEnumSetting@@")
lines = ["STATIC_ONLY process_reads=0 game_calls=0", "EXE_SHA256=" + digest,
         "Accepted means RTTI includes zero-offset CPdxEnumSetting plus exact SetPendingIndex/SetPendingString slots, not live visibility."]
accepted = []
for td, name in sorted(names.items()):
    if not (name in (".?AVCPdxEnumSetting@@", ".?AVCPdxCompoundSetting@@", ".?AVCPdxLanguageSetting@@") or name.startswith(".?AV?$CPdxEnumValueSetting@")):
        continue
    for match in re.finditer(re.escape(struct.pack("<I", td)), data):
        col = match.start() - 12
        if col < 0 or struct.unpack_from("<I", data, col)[0] != 1:
            continue
        col_rva = rva(col)
        if struct.unpack_from("<I", data, col + 20)[0] != col_rva or struct.unpack_from("<I", data, col + 4)[0] != 0:
            continue
        chd = off(struct.unpack_from("<I", data, col + 16)[0])
        count, array = struct.unpack_from("<II", data, chd + 8)
        if not 0 < count <= 64:
            continue
        inherits = False
        for i in range(count):
            bcd = off(struct.unpack_from("<I", data, off(array) + 4 * i)[0])
            if struct.unpack_from("<I", data, bcd)[0] == enum_td and struct.unpack_from("<i", data, bcd + 8)[0] == 0:
                inherits = True
        for link in re.finditer(re.escape(struct.pack("<Q", base + col_rva)), data):
            vt = rva(link.start() + 8)
            slot80 = struct.unpack_from("<Q", data, off(vt + 0x80))[0] - base
            slot90 = struct.unpack_from("<Q", data, off(vt + 0x90))[0] - base
            good = inherits and slot80 == 0x36CDBE0 and slot90 == 0x36CDE50
            lines.append(f"ENUM_VTABLE vt={vt:X} inherited_zero_offset={int(inherits)} slot80={slot80:X} slot90={slot90:X} accepted={int(good)} name={name}")
            if good:
                accepted.append(vt)
lines.append("STRICT_VTABLES=" + ",".join(f"{vt:X}" for vt in sorted(set(accepted))))
report = root / "build/reports/settings-enum-whitelist-20261003.txt"
report.write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"REPORT={report} accepted_count={len(set(accepted))}")

# Vtables recorded by the parent probe, looked up only in the matching disk EXE.
targets = (0x62BA178, 0x62E08A8, 0x62F3EE0, 0x62F44A8, 0x62F8C00,
           0x6328DA8, 0x64854D8, 0x6534B60, 0x65413B8, 0x65418B8,
           0x6541A10, 0x6542418, 0x6542B78, 0x6543940, 0x6544600,
           0x6544890, 0x654D350, 0x6574830, 0x6577910, 0x65C01A8,
           0x65C0570, 0x65C0630, 0x65C0828)
lines = ["STATIC_ONLY process_reads=0 game_calls=0", "EXE_SHA256=" + digest,
         "Vtable inputs are from settings-audio-graph-1568-20261003.txt; class names and slots are disk RTTI, not an ABI proof."]
for vt in targets:
    col_va = struct.unpack_from("<Q", data, off(vt - 8))[0]
    col = off(col_va - base)
    assert struct.unpack_from("<I", data, col)[0] == 1
    td = struct.unpack_from("<I", data, col + 12)[0]
    name = names.get(td, "UNKNOWN_TYPE_DESCRIPTOR")
    chd = off(struct.unpack_from("<I", data, col + 16)[0])
    count, array = struct.unpack_from("<II", data, chd + 8)
    assert 0 < count <= 64
    inherits = False
    for i in range(count):
        bcd = off(struct.unpack_from("<I", data, off(array) + 4 * i)[0])
        if struct.unpack_from("<I", data, bcd)[0] == enum_td and struct.unpack_from("<i", data, bcd + 8)[0] == 0:
            inherits = True
    slots = ",".join(f"{slot:X}:{struct.unpack_from('<Q', data, off(vt + slot))[0] - base:X}" for slot in (0x50, 0x58, 0x60, 0x68, 0x80, 0x90))
    lines.append(f"OBSERVED_VT vt={vt:X} enum_base={int(inherits)} slots={slots} name={name}")
report = root / "build/reports/settings-live-types-static-20261003.txt"
report.write_text("\n".join(lines) + "\n", encoding="utf-8")
print("REPORT=" + str(report))

lines = ["STATIC_ONLY process_reads=0 game_calls=0", "EXE_SHA256=" + digest]
for at in (0x6518D38, 0x650AF08, 0x650AF18, 0x650AF60, 0x650AF70, 0x650B0A1, 0x650ACC9):
    value = data[off(at):off(at) + 128].split(b"\0", 1)[0].decode("ascii")
    lines.append(f"PUBLIC_STATIC_LITERAL rva={at:X} value={value}")
report = root / "build/reports/settings-static-public-literals-20261003.txt"
report.write_text("\n".join(lines) + "\n", encoding="utf-8")
print("REPORT=" + str(report))
