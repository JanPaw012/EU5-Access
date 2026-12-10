"""Bounded static formatter literals and SDK export names; no process access."""
import argparse
import hashlib
import pathlib
import re
import struct

p = argparse.ArgumentParser()
p.add_argument("--out", type=pathlib.Path, required=True)
a = p.parse_args()
root = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries")
expected = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"

def image(path):
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest().upper()
    pe = struct.unpack_from("<I", data, 60)[0]
    opt = pe + 24
    sections = []
    for i in range(struct.unpack_from("<H", data, pe + 6)[0]):
        off = opt + struct.unpack_from("<H", data, pe + 20)[0] + 40 * i
        _, va, size, raw = struct.unpack_from("<IIII", data, off + 8)
        sections.append((va, size, raw))
    def offset(rva):
        for va, size, raw in sections:
            if va <= rva < va + size:
                return raw + rva - va
        raise ValueError(hex(rva))
    return data, digest, opt, offset

data, digest, _, offset = image(root / "eu5.exe")
assert digest == expected
lines = ["STATIC_ONLY game_calls=0 process_reads=0", "EXE_SHA256=" + digest]
for rva in (0x650B578, 0x650B588, 0x650B5B0, 0x650B5F8):
    at = offset(rva)
    value = data[at:at + 160].split(b"\0", 1)[0].decode("ascii")
    lines.append(f"FORMAT_LITERAL RVA={rva:X} value={value}")

sdk, digest, opt, offset = image(root / "PDXSDK.dll")
lines.append("SDK_SHA256=" + digest)
export_rva, export_size = struct.unpack_from("<II", sdk, opt + 112)
export_at = offset(export_rva)
names_count, names_rva = struct.unpack_from("<II", sdk, export_at + 24)[0], struct.unpack_from("<I", sdk, export_at + 32)[0]
assert names_count <= 10000
lines.append(f"SDK_EXPORTS count={names_count}")
names_at = offset(names_rva)
relevant = []
for i in range(names_count):
    name_at = offset(struct.unpack_from("<I", sdk, names_at + 4 * i)[0])
    name = sdk[name_at:name_at + 512].split(b"\0", 1)[0].decode("ascii")
    if re.search(r"ErrorCode|ErrorMessage|CreateProfile|RenameProfile|ProfileResult|Error.*String|String.*Error", name):
        relevant.append(name)
lines.extend("SDK_EXPORT " + name for name in relevant)
lines.append(f"SDK_RELEVANT_EXPORTS count={len(relevant)}")
a.out.write_text("\n".join(lines) + "\n", encoding="utf-8")
print("\n".join(lines))
