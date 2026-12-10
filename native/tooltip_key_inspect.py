"""Hash-pinned bounded instruction check for the Alt+T binding contract.

Reads the installed EXE in place; no launch, memory access or game copy.
Output stays in the existing Ghidra TEMP, separately from decompilation.
"""
import hashlib
import pathlib
import struct
import sys

task = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(task / "build/tools/capstone-local"))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

exe = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
data = exe.read_bytes()
digest = hashlib.sha256(data).hexdigest().upper()
if digest != "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF":
    raise SystemExit("UNSUPPORTED_EXE")
pe = struct.unpack_from("<I", data, 0x3C)[0]
base = struct.unpack_from("<Q", data, pe + 48)[0]
sections = []
for i in range(struct.unpack_from("<H", data, pe + 6)[0]):
    at = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0] + i * 40
    _, va, size, raw_at = struct.unpack_from("<IIII", data, at + 8)
    sections.append((va, size, raw_at))


def raw(rva):
    for va, size, at in sections:
        if va <= rva < va + size:
            return at + rva - va
    raise ValueError(hex(rva))


pdata, size = struct.unpack_from("<II", data, pe + 24 + 112 + 3 * 8)
ranges = [struct.unpack_from("<III", data, raw(pdata) + i)[:2] for i in range(0, size, 12)]
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
imports = {}
imports_rva = struct.unpack_from("<I", data, pe + 24 + 112 + 8)[0]
descriptor = raw(imports_rva)
while any(struct.unpack_from("<IIIII", data, descriptor)):
    original, _, _, dll_rva, iat = struct.unpack_from("<IIIII", data, descriptor)
    dll_at = raw(dll_rva)
    dll = data[dll_at:data.index(b"\0", dll_at)].decode("ascii")
    names = raw(original or iat)
    for n in range(10000):
        value = struct.unpack_from("<Q", data, names + n * 8)[0]
        if not value:
            break
        if value >> 63:
            name = f"ordinal:{value & 0xFFFF}"
        else:
            name_at = raw(value) + 2
            name = data[name_at:data.index(b"\0", name_at)].decode("ascii")
        imports[iat + n * 8] = (dll, name)
    else:
        raise SystemExit("UNSUPPORTED_IMPORT_COUNT")
    descriptor += 20
delay_rva = struct.unpack_from("<I", data, pe + 24 + 112 + 13 * 8)[0]
if delay_rva:
    descriptor = raw(delay_rva)
    while any(struct.unpack_from("<IIIIIIII", data, descriptor)):
        flags, dll_rva, _, iat, names_rva, _, _, _ = struct.unpack_from("<IIIIIIII", data, descriptor)
        if flags != 1:
            raise SystemExit("UNSUPPORTED_DELAY_VA")
        dll_at = raw(dll_rva)
        dll = data[dll_at:data.index(b"\0", dll_at)].decode("ascii")
        names = raw(names_rva)
        for n in range(10000):
            value = struct.unpack_from("<Q", data, names + n * 8)[0]
            if not value:
                break
            if value >> 63:
                name = f"ordinal:{value & 0xFFFF}"
            else:
                name_at = raw(value) + 2
                name = data[name_at:data.index(b"\0", name_at)].decode("ascii")
            imports[iat + n * 8] = (dll, name)
        else:
            raise SystemExit("UNSUPPORTED_DELAY_COUNT")
        descriptor += 32
lines = ["SOURCE=Capstone instructions; independent of Ghidra", f"EXE_SHA256={digest}"]
for target in (0x350DF90, 0x350D910, 0x3135A40, 0x59825F0, 0x5982560):
    matches = [(start, end) for start, end in ranges if start == target]
    if not matches and target in (0x59825F0, 0x5982560):
        instructions = list(md.disasm(data[raw(target):raw(target) + 16], base + target))
        if not instructions or instructions[0].mnemonic != "jmp":
            raise SystemExit(f"UNSUPPORTED_THUNK={target:X}")
        lines.append(f"IMPORT_THUNK={target:X}")
        lines.append(f"{target:08X} {instructions[0].mnemonic:8} {instructions[0].op_str}")
        op = instructions[0].operands[0]
        iat_rva = target + instructions[0].size + op.mem.disp
        if iat_rva in imports:
            lines.append(f"IAT={iat_rva:X} DLL={imports[iat_rva][0]} NAME={imports[iat_rva][1]}")
        else:
            lines.append(f"INDIRECT_TARGET_RVA={iat_rva:X} NAME_UNRESOLVED=1")
        continue
    if len(matches) != 1 or matches[0][1] - target > 0x4000:
        raise SystemExit(f"UNSUPPORTED_BOUND={target:X}")
    start, end = matches[0]
    lines.append(f"RVA={target:X} END={end:X}")
    lines.extend(f"{ins.address-base:08X} {ins.mnemonic:8} {ins.op_str}"
                 for ins in md.disasm(data[raw(start):raw(start) + end - start], base + start))
report = pathlib.Path.home() / "AppData/Local/Temp/eu5-ghidra-static/tooltip-alt-t-binding-instructions-20261007.txt"
report.write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"INSTRUCTION_REPORT={report}")
