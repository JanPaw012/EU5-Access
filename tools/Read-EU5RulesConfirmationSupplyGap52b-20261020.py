"""One bounded supply-metadata read after real token29 Mode refusal.

Exact session52, global blocked1 and canonical CUIActionMessagePopup. Compare
only its public resource ID; no caption/text, payload, callback, action or write.
The supply gap is NOT a highest-layer or activation proof.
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
TARGETS = (29,)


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
    report = dict(kind="RulesConfirmationSupplyGap52V2", pid=PID, creation=CREATION, core_hash=HASHES["Core"],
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
        dep = {}
        q = lambda at: scalar(at, "<Q", dep)
        u = lambda at: scalar(at, "<I", dep)
        byte = lambda at: scalar(at, "<B", dep)
        def vt(at, rva, reason):
            require(q(at) == BASE+rva, reason)
        frame = read(CONTEXT+0x4C4, 2, None)
        require(not byte(CONTEXT+0x168) & 8, "FRAME_BUSY")
        root = q(CONTEXT+0xD8)
        require(root == 0x395DCA65700, "ROOT_CHANGED")
        vt(root, 0x6566B50, "ROOT_TYPE")
        require(byte(BASE+0x83570CC) == 1, "BLOCK_CLEARED")
        button = 0x397F798CC00
        vt(button, 0x631BF20, "REQUEST_BUTTON_TYPE")
        require(q(button+0xE0) == CONTEXT, "REQUEST_BUTTON_CONTEXT")
        request_manager = q(button+0xA00)
        vt(request_manager, 0x62FA988, "REQUEST_MANAGER_TYPE")
        idler = q(BASE+0x83823E0)
        vt(idler, 0x62DBCF0, "IDLER_TYPE")
        gfx = q(idler+0x10)
        vt(gfx, 0x62DEFB8, "GFX_TYPE")
        handler_raw = q(gfx+0x70)
        handler_vt = q(handler_raw)
        require(handler_vt in (BASE+0x62D21D8, BASE+0x62EB0D0), "HANDLER_TYPE")
        handler = handler_raw-(0x40 if handler_vt == BASE+0x62EB0D0 else 0)
        vt(handler, 0x62D21D8, "HANDLER_PRIMARY")
        vt(handler+0x40, 0x62EB0D0, "HANDLER_SECONDARY")
        require(u(handler+8) == 1, "LOBBY_PHASE")
        owner = q(gfx+0x40)
        models, capacity, count = struct.unpack("<Qii", read(owner+8, 16, dep))
        require(count == 1 and 1 <= capacity <= 4096, "OWNER_VECTOR")
        model = q(models)
        vt(model, 0x630A140, "POPUP_PRIMARY")
        vt(model+0x10, 0x62FD5D0, "POPUP_SECONDARY")
        vt(model+0x20, 0x62F5DA0, "POPUP_TERTIARY")
        require(q(model+0x70) == model and byte(model+0xC8) <= 1, "POPUP_SELF_DONE")
        manager = q(model+0x110)
        vt(manager, 0x62FA988, "POPUP_MANAGER")
        window = q(model+0x38)
        vt(window, 0x6565C10, "POPUP_WINDOW")
        require(q(window+0xE0) == CONTEXT, "POPUP_CONTEXT")
        wanted = b"basic_confirmation_popup\0"
        raw = read(window+0x198, 16, dep)
        text, length, capacity = struct.unpack("<QII", raw)
        require(raw[15] & 128 and length == len(wanted)-1 and
                length < (capacity & 0x7FFFFFFF) <= 4096, "POPUP_PUBLIC_NAME_HEADER")
        actual = b"".join(read(text+i, min(16, len(wanted)-i), dep) for i in range(0, len(wanted), 16))
        require(actual == wanted, "POPUP_PUBLIC_NAME")
        supply = q(window+0xE8)
        models, capacity, count = struct.unpack("<Qii", read(supply+0x90, 16, dep))
        require(0 <= count <= 32 and count <= capacity <= 4096, "WINDOW_MODEL_VECTOR")
        expected = u(BASE+0x8416C54)
        completed, window_flags = byte(model+0xC8), u(window+0xD8)
        rows = []
        for index in range(count):
            at = models+index*64
            type_id, tag, final = u(at+0x38), byte(at+0x30), byte(at+0x3C)
            row = dict(index=index, type=type_id, tag=tag, final=final,
                expected_type=(type_id == expected))
            if tag == 1 and type_id == expected:
                value = q(at)
                delta = value-model
                row.update(model_matches=(value == model),
                    known_model_part_offset=delta if delta in (0, 0x10, 0x20, 0x70) else None,
                    record_vtable_rva=f"{q(value)-BASE:X}" if 0x10000 <= value <= 0x7FFFFFFFFFF7 else None)
            rows.append(row)
        for _ in range(2):
            for (at, size), previous in dep.items():
                require(read(at, size, None) == previous, "FINAL_DEPENDENCY")
            require(read(CONTEXT+0x4C4, 2, None) == frame, "FINAL_FRAME")
        return dict(request_serial=target, blocked=1, completed=completed,
            popup_manager_matches_request=(manager == request_manager), expected_type=expected,
            window_flags=window_flags, model_count=count, models=rows,
            actor_snapshot=False, active_contract=False, decline_binding=False)

    try:
        session()
        for target in TARGETS:
            try:
                first, second = sample(target), sample(target)
                require(first == second, "SAMPLES_CHANGED")
                report["results"].append(dict(complete=True, stable_samples=2, final_checks=2, **second))
            except Refused as error:
                report["results"].append(dict(request_serial=target, complete=False, reason=str(error)))
        session()
        require(files() == manifest_hash, "FILES_CHANGED")
        report.update(session_pre_post=True, files_pre_post=True)
    except Refused as error:
        report.update(session_pre_post=False, refusal=str(error))
    finally:
        k.CloseHandle(process)
    report.update(reads=reads, bytes=byte_count, elapsed_ms=round((time.monotonic()-started)*1000))
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")+"-"+uuid.uuid4().hex[:10]
    path = ROOT / "build/reports" / ("rules-confirmation-supply-gap-v2-"+stamp+".json")
    with path.open("x", encoding="utf-8") as stream:
        json.dump(report, stream, indent=2)
    print("CONFIRMATION_SUPPLY_GAP_REPORT="+str(path))
    for result in report["results"]:
        print(json.dumps(result, separators=(",", ":")))
    return 0 if report.get("session_pre_post") and all(r["complete"] for r in report["results"]) else 2


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (Refused, OSError, KeyError, ValueError):
        print("CONFIRMATION_SUPPLY_GAP_REFUSED preflight_or_os=1 memory_writes=0 input=0 native_game_calls=0")
        raise SystemExit(2)
