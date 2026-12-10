"""One read-only, exact-session query of two retained ROOT model headers.

Fills the missing category/relation model clause after AD9C refusals. Only
identity, model type/tag/final, descriptor and getter metadata; no model
payload, text, editor, expression evaluation, input or native game method.
The hidden cache is NOT an actor snapshot or a live-visibility proof.
"""
import ctypes as c
from ctypes import wintypes as w
import datetime
import hashlib
import json
import pathlib
import struct
import time
import uuid

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
FILES = {"Core": "EU5AccessCore.dll", "Proxy": "VERSION.dll",
         "Controller": "nvdaControllerClient.dll", "License": "EU5Access-NVDA-license.txt"}
HASHES = {"Core": "AD9C3D7C076E6AB6662ACED87D7525E5FABFCDE53CB4E95542B3F4F4D287551B",
          "Proxy": "3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554",
          "Controller": "598B7EC3DC469814F571275929F676CE73834C469FBDB359A06FD4DB4E0FC866",
          "License": "36B6D3FA47916943FD5FEC313C584784946047EC1337A78B440E5992CB595F89"}
GAME_HASH = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
PID, CREATION = 7088, 134369989602564875
BASE, CORE_BASE, CORE_SIZE = 140700125233152, 140713952804864, 9822208
CONTEXT = 0x396B7D1A100
TARGETS = ((4479, 0x39961586C00, 0x6315CE8, 0x39961732400),
           (5423, 0x399615C4B00, 0x656D6E8, 0x39961799C00))


class Refused(Exception):
    pass


def require(ok, reason):
    if not ok:
        raise Refused(reason)


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest().upper()


def files():
    manifest_path = ROOT / "build/inprocess-install.json"
    manifest_hash = digest(manifest_path)
    manifest = json.loads(manifest_path.read_text(encoding="utf-8-sig"))
    require(manifest["Mode"] == "Active" and manifest["ExeHash"] == GAME_HASH and
            manifest["Files"] == HASHES, "MANIFEST")
    require(digest(EXE) == GAME_HASH, "EXE_HASH")
    for key, filename in FILES.items():
        require(digest(EXE.parent / filename) == HASHES[key], "OWN_FILE_HASH")
    return manifest_hash


def same_path(a, b):
    return str(pathlib.Path(a).resolve()).casefold() == str(pathlib.Path(b).resolve()).casefold()


def main():
    require(c.sizeof(c.c_void_p) == 8, "PYTHON_X64")
    manifest_hash = files()
    k, ps = c.WinDLL("kernel32", use_last_error=True), c.WinDLL("psapi", use_last_error=True)
    k.OpenProcess.argtypes, k.OpenProcess.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
    k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
    k.ReadProcessMemory.restype = w.BOOL
    k.GetProcessTimes.argtypes = [w.HANDLE] + [c.POINTER(w.FILETIME)] * 4
    k.GetProcessTimes.restype = w.BOOL
    k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
    k.QueryFullProcessImageNameW.restype = w.BOOL
    k.GetExitCodeProcess.argtypes, k.GetExitCodeProcess.restype = [w.HANDLE, c.POINTER(w.DWORD)], w.BOOL
    k.CloseHandle.argtypes, k.CloseHandle.restype = [w.HANDLE], w.BOOL
    ps.EnumProcessModulesEx.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD), w.DWORD]
    ps.EnumProcessModulesEx.restype = w.BOOL
    ps.GetModuleFileNameExW.argtypes = [w.HANDLE, c.c_void_p, w.LPWSTR, w.DWORD]
    ps.GetModuleFileNameExW.restype = w.DWORD
    class ModuleInfo(c.Structure):
        _fields_ = [("base", c.c_void_p), ("size", w.DWORD), ("entry", c.c_void_p)]
    ps.GetModuleInformation.argtypes = [w.HANDLE, c.c_void_p, c.POINTER(ModuleInfo), w.DWORD]
    ps.GetModuleInformation.restype = w.BOOL
    process = k.OpenProcess(0x410, False, PID)
    require(bool(process), "OPEN_PROCESS_READ_QUERY")
    started, reads, byte_count = time.monotonic(), 0, 0
    report = dict(kind="TooltipModelGap52", pid=PID, creation=CREATION, core_hash=HASHES["Core"],
                  exe_hash=GAME_HASH, script_hash=digest(pathlib.Path(__file__)),
                  actor_snapshot=False, text_reads=0, model_payload_reads=0,
                  input=0, writes=0, native_game_calls=0, results=[])

    def session():
        times = [w.FILETIME() for _ in range(4)]
        require(k.GetProcessTimes(process, *[c.byref(t) for t in times]), "PROCESS_TIMES")
        require(times[0].dwLowDateTime+(times[0].dwHighDateTime << 32) == CREATION, "CREATION")
        path, length, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
        require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(length)) and same_path(path.value, EXE), "IMAGE_PATH")
        require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, "EXITED")
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3) and
                0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, "MODULES")
        found = {}
        for module in modules[:needed.value//8]:
            buf = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, module, buf, len(buf)) < len(buf), "MODULE_PATH")
            if same_path(buf.value, EXE) or same_path(buf.value, EXE.parent / FILES["Core"]):
                key = "exe" if same_path(buf.value, EXE) else "core"
                info = ModuleInfo()
                require(key not in found and ps.GetModuleInformation(process, module, c.byref(info), c.sizeof(info)), "MODULE_INFO")
                found[key] = (int(info.base), info.size)
        require(found == {"exe": (BASE, 144310272), "core": (CORE_BASE, CORE_SIZE)}, "LOADED_MODULES")

    def read(at, size, dependencies):
        nonlocal reads, byte_count
        require(0x10000 <= at <= 0x7FFFFFFFFFFF-size and 0 < size <= 16, "READ_RANGE")
        require(not (at < CORE_BASE+CORE_SIZE and CORE_BASE < at+size), "NO_CORE_MEMORY")
        require(reads < 4096 and byte_count+size <= 65536 and time.monotonic()-started < 10, "READ_BUDGET")
        data, got = c.create_string_buffer(size), c.c_size_t()
        require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, "RPM")
        reads += 1
        byte_count += size
        if dependencies is not None:
            previous = dependencies.setdefault((at, size), data.raw)
            require(previous == data.raw, "DEPENDENCY_CHANGED")
        return data.raw

    def scalar(at, fmt, dep):
        return struct.unpack(fmt, read(at, struct.calcsize(fmt), dep))[0]

    def sample(target):
        serial, source, source_vt, prefab = target
        dep = {}
        q = lambda at: scalar(at, "<Q", dep)
        u = lambda at: scalar(at, "<I", dep)
        b = lambda at: scalar(at, "<B", dep)
        frame = read(CONTEXT+0x4C4, 2, None)
        require(not b(CONTEXT+0x168) & 8, "FRAME_BUSY")
        require(q(source) == BASE+source_vt and q(source+0xE0) == CONTEXT, "SOURCE_IDENTITY")
        definition = q(source+0x1D8)
        require(definition >= 0x10000 and q(definition+0x58) == prefab, "RETAINED_CACHE")
        require(q(prefab) == BASE+0x6315CE8 and q(prefab+0xE0) == CONTEXT, "PREFAB_IDENTITY")
        supply = q(prefab+0xE8)
        require(supply >= 0x10000 and q(supply+0xF8) == source, "PREFAB_BINDING")
        require(u(prefab+0xD8) & 0x18 == 0x18 and u(CONTEXT+0x1CC) == 0, "HIDDEN_NO_CANDIDATE")
        header = read(supply+0x90, 16, dep)
        array, capacity, count = struct.unpack("<Qii", header)
        require(0 <= count <= 64 and count <= capacity <= 4096 and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF-count*64), "MODEL_VECTOR")
        rows = []
        for index in range(count):
            record = array+index*64
            tag, final, type_id = b(record+0x30), b(record+0x3C), u(record+0x38)
            row = dict(index=index, type=type_id, tag=tag, final=final)
            if tag in (2, 3):
                descriptor, getter = q(record), q(record+0x28)
                require(BASE <= descriptor & ~1 < BASE+144310272 and BASE <= getter < BASE+144310272, "MODEL_CODE_METADATA")
                row.update(descriptor_rva=f"{(descriptor & ~1)-BASE:X}", indirect=descriptor & 1,
                           getter_rva=f"{getter-BASE:X}")
            rows.append(row)
        for _ in range(2):
            for (at, size), expected in dep.items():
                require(read(at, size, None) == expected, "FINAL_DEPENDENCY")
            require(read(CONTEXT+0x4C4, 2, None) == frame, "FINAL_FRAME")
        return dict(request_serial=serial, models=rows)

    try:
        session()
        for target in TARGETS:
            try:
                first, second = sample(target), sample(target)
                require(first == second, "SAMPLES_CHANGED")
                report["results"].append(dict(complete=True, stable_samples=2, final_checks=2, **second))
            except Refused as error:
                report["results"].append(dict(request_serial=target[0], complete=False, reason=str(error)))
        session()
        require(files() == manifest_hash, "FILES_CHANGED")
        report.update(session_pre_post=True, files_pre_post=True)
    except Refused as error:
        report.update(session_pre_post=False, refusal=str(error))
    finally:
        k.CloseHandle(process)
    report.update(reads=reads, bytes=byte_count, elapsed_ms=round((time.monotonic()-started)*1000))
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
    path = ROOT / "build/reports" / ("tooltip-model-gap-"+stamp+".json")
    with path.open("x", encoding="utf-8") as stream:
        json.dump(report, stream, indent=2)
    print("TOOLTIP_MODEL_GAP_REPORT="+str(path))
    for result in report["results"]:
        print(json.dumps(result, separators=(",", ":")))
    return 0 if report.get("session_pre_post") and all(r["complete"] for r in report["results"]) else 2


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (Refused, OSError, KeyError, ValueError):
        print("TOOLTIP_MODEL_GAP_REFUSED preflight_or_os=1 memory_writes=0 input=0 native_game_calls=0")
        raise SystemExit(2)
