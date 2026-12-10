"""Match the measured public widget-id hash against installed GUI resources.

Static bounded .gui read, no process access, input, full file export or action.
An identifier match alone does not prove modality/loading or safe activation.
"""
import datetime
import hashlib
import json
import pathlib
import re
import uuid

ROOT = pathlib.Path(__file__).resolve().parent.parent
GAME = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V")
EXE = GAME / "binaries/eu5.exe"
GUI_ROOTS = tuple(GAME / name for name in (
    "game/in_game/gui", "game/main_menu/gui", "game/loading_screen/gui",
    "jomini/in_game/gui", "jomini/main_menu/gui", "jomini/loading_screen/gui",
    "clausewitz/in_game/gui", "clausewitz/main_menu/gui",
    "clausewitz/loading_screen/gui"))
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
TARGET = 0x5747EB9EACC15EBB
LENGTH = 16


def digest(data):
    return hashlib.sha256(data).hexdigest().upper()


def public_id(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte)*1099511628211) & ((1 << 64)-1)
    return value


if digest(EXE.read_bytes()) != EXPECTED:
    raise ValueError("EXE_HASH")
roots = tuple(path.resolve() for path in GUI_ROOTS if path.is_dir())
files = sorted({path for root in roots for path in root.rglob("*.gui")})
if not 0 < len(files) <= 10000:
    raise ValueError("GUI_FILE_LIMIT")
total, candidates, matches = 0, 0, []
for path in files:
    if path.stat().st_size > 4*1024*1024 or not any(path.resolve().is_relative_to(root) for root in roots):
        raise ValueError("GUI_FILE_BOUND")
    body = path.read_bytes()
    total += len(body)
    if total > 256*1024*1024:
        raise ValueError("GUI_TOTAL_LIMIT")
    for match in re.finditer(rb"(?<![A-Za-z0-9_])[A-Za-z_][A-Za-z0-9_]{15}(?![A-Za-z0-9_])", body):
        candidates += 1
        if public_id(match[0]) == TARGET:
            matches.append(dict(path=str(path.relative_to(GAME)), line=body.count(b"\n", 0, match.start())+1,
                                public_identifier=match[0].decode("ascii"), file_hash=digest(body)))
if digest(EXE.read_bytes()) != EXPECTED:
    raise ValueError("EXE_CHANGED")
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
report = ROOT / "build/reports" / ("measured-popup60-resource-"+stamp+".json")
with report.open("x", encoding="utf-8") as stream:
    json.dump(dict(kind="MeasuredPopup60PublicIdStatic20261024", exe_hash=EXPECTED,
                   script_hash=digest(pathlib.Path(__file__).read_bytes()), public_id=f"{TARGET:016X}",
                   identifier_length=LENGTH, roots=[str(path.relative_to(GAME)) for path in roots],
                   files=len(files), bytes=total, candidates=candidates,
                   matches=matches, process_reads=0, input=0, native_calls=0,
                   modality_or_loading_proof=False), stream, indent=2)
print("POPUP_RESOURCE_REPORT="+str(report))
for match in matches:
    print(json.dumps(match, separators=(",", ":")))
